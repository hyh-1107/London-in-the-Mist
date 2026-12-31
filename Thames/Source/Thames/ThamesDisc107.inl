// The mixer only reads a 5.46 s stereo ring. File access and Vorbis
// decompression stay on a bounded background job, never on a game/audio tick.
#include "ThamesRadio107.h"
#include "Decoders/VorbisAudioInfo.h"
#include "Interfaces/IAudioFormat.h"
#include "Async/Async.h"

namespace ThamesRadio107
{
    constexpr int32 Rate=48000,Capacity=1<<18,Mask=Capacity-1;
    constexpr int32 Chunk=Rate,Blend=Rate*6/5;
    struct FBuffer {
        std::atomic<int64> Head{0},Tail{0};
        std::atomic<int32> Audible{-1},Starved{0},Unusable{0},Position{0};
        TArray<int16> Audio;
        TArray<uint8> Cues;
        FBuffer(){
            Audio.SetNumUninitialized(2*Capacity);Cues.SetNumUninitialized(Capacity);
        }
    };
    using FDeck=TSharedPtr<FBuffer,ESPMode::ThreadSafe>;
    struct FSignal {
        FDeck Ring;
        float Gain=0.f;
        bool bDampen=false;
    };
    struct FDecoder {
        TArray<uint8> Raw;
        TUniquePtr<FVorbisAudioInfo> Vorbis;
        int32 Left=0;
        bool Open(int32 Number,const FString& Directory){
            Vorbis.Reset();Left=0;
            const auto File=Directory/FString::Printf(TEXT("Ride107_%02d.ogg"),Number+1);
            TUniquePtr<IFileHandle> In(FPlatformFileManager::Get().GetPlatformPhysical().OpenRead(*File));
            if(!In||In->Size()<128||In->Size()>16*1024*1024)return false;
            Raw.SetNumUninitialized(int32(In->Size()));
            if(!In->Read(Raw.GetData(),Raw.Num())||FMemory::Memcmp(Raw.GetData(),"OggS",4))return false;
            FSoundQualityInfo Format{};
            Vorbis=MakeUnique<FVorbisAudioInfo>();
            if(!Vorbis->ReadCompressedInfo(Raw.GetData(),Raw.Num(),&Format)||
               Format.NumChannels!=2||Format.SampleRate!=Rate||Format.SampleDataSize<24*Rate||
               Format.SampleDataSize>4*Rate*300)return false;
            Left=int32(Format.SampleDataSize/4);
            return true;
        }
        void Pull(int16* Target,int32 N){
            Vorbis->ReadCompressedData(reinterpret_cast<uint8*>(Target),false,4*N);
            Left-=N;
        }
    };
    struct FSpool: TSharedFromThis<FSpool,ESPMode::ThreadSafe> {
        FDeck Ring=MakeShared<FBuffer,ESPMode::ThreadSafe>();
        FDecoder Current;
        FString Dir;
        TArray<int16> Work,Intro;
        const FOrder Order;
        int32 Song=0;
        std::atomic<bool> Busy{false},Cancel{false};
        FSpool(int32 Index,const FOrder& List):Order(List),Song(Index){
            Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Atlas100"));
            FPaths::NormalizeFilename(Dir);
        }
        bool StartNext(){
            for(int32 N=0;N<Count;++N){
                if(Cancel.load())return false;
                if(Current.Open(Song,Dir))return true;
                Song=Order.Step(Song,1);
            }
            Ring->Unusable.store(1);
            return false;
        }
        void Fill(){
            if(!Current.Vorbis&&!StartNext())return;
            for(int Block=0;Block<2&&!Cancel.load();++Block){
                const int64 Tail=Ring->Tail.load(std::memory_order_relaxed);
                if(Tail-Ring->Head.load(std::memory_order_acquire)>Capacity-Blend-2)break;
                const bool Join=Current.Left<=Blend;
                const int32 N=Join?Current.Left:FMath::Min(Chunk,Current.Left-Blend);
                if(N<=0)break;
                const int32 Old=Song;
                Work.SetNumUninitialized(N*2,EAllowShrinking::No);
                Current.Pull(Work.GetData(),N);
                if(Join){
                    Song=Order.Step(Song,1);
                    if(!StartNext())return;
                    Intro.SetNumUninitialized(N*2,EAllowShrinking::No);
                    Current.Pull(Intro.GetData(),N);
                }
                const int32 Mid=Join?N/2:N;
                for(int32 J=0;J<N;++J){
                    const int32 At=int32((J+Tail)&Mask);
                    Ring->Cues[At]=uint8(J<Mid?Old:Song);
                    if(Join){
                        const float U=float(J)/float(N);
                        const float A=1.f-FMath::SmoothStep(.37f,1.f,U);
                        const float B=FMath::SmoothStep(0.f,.61f,U);
                        for(int32 Side=0;Side<2;++Side){
                            const float Sum=Work[2*J+Side]*A+Intro[2*J+Side]*B;
                            Ring->Audio[At*2+Side]=int16(FMath::Clamp(Sum,-32767.f,32767.f));
                        }
                    }else{
                        Ring->Audio[2*At]=Work[2*J];Ring->Audio[2*At+1]=Work[2*J+1];
                    }
                }
                Ring->Tail.store(Tail+N,std::memory_order_release);
            }
        }
        void Refill(){
            if(Ring->Unusable.load()||Busy.load()||Ring->Tail.load()-Ring->Head.load()>Rate*3)return;
            if(Busy.exchange(true))return;
            AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask,[Self=AsShared()]{
                Self->Fill();
                Self->Busy.store(false,std::memory_order_release);
            });
        }
    };
    // Game thread owns the spool. Only the data already decoded into Ring
    // crosses to the sound generator. No engine object is captured by a job.
    struct FProgram {
        TSharedPtr<FSpool,ESPMode::ThreadSafe> Feed;
        int32 Last=-1;
        void Close(){
            if(Feed){
                Feed->Cancel.store(true);
                THAMES_EVENT96(Display,TEXT("R107 radio end song=%d underruns=%d error=%d"),
                    Feed->Ring->Audible.load()+1,Feed->Ring->Starved.load(),Feed->Ring->Unusable.load());
                Feed.Reset();
            }
            Last=-1;
        }
        ~FProgram(){Close();}
        int32 Update(const FOrder& Order,int32 Song,int32 Revision,float Level,bool Pause,FSignal& Signal){
            if(Song<0){Close();return -1;}
            if(Last!=Revision){Close();Last=Revision;}
            if(!Feed&&Level>0.f){
                Feed=MakeShared<FSpool,ESPMode::ThreadSafe>(Song,Order);
                THAMES_EVENT96(Display,TEXT("R107 radio cue=%d rev=%d"),Song+1,Revision);
            }
            if(!Feed)return -1;
            Feed->Refill();
            Signal.Ring=Feed->Ring;
            Signal.Gain=Pause?0.f:Level;
            return Signal.Ring->Audible.load();
        }
    };
    struct FMixer {
        FDeck Active;
        float Level=0.f;
        double Fraction=0.;
        std::atomic<int32> RMS{0};
        float StreetGain=1.f;
        std::atomic<int32> StreetMeter{1000};
        // The whole street bus (including running, bystanders and chain) ducks
        // before UI and start signals. Never touch the user's saved volume.
        void Duck(float* Out,int32 Frames,float DeviceRate,const FSignal& In,bool Inspect){
            const bool Ramp=In.bDampen&&In.Gain>0.f&&In.Ring&&In.Ring->Unusable.load()==0&&
                In.Ring->Tail.load(std::memory_order_acquire)>In.Ring->Head.load(std::memory_order_relaxed)+8;
            const float Target=Ramp?.5f:1.f;
            if(!Ramp&&StreetGain==1.f)return;
            const float Step=(Ramp?3.5f:1.72f)/DeviceRate;
            for(int32 J=0;J<Frames;++J){
                StreetGain+=FMath::Clamp(Target-StreetGain,-Step,Step);
                Out[2*J]*=StreetGain;Out[2*J+1]*=StreetGain;
            }
            if(Inspect)StreetMeter.store(FMath::RoundToInt(1000.f*StreetGain),std::memory_order_relaxed);
        }
        void Render(float* Out,int32 Frames,float DeviceRate,const FSignal& In,bool Inspect){
            if(!Active&&!In.Ring){if(Inspect)RMS.store(0);return;}
            double Energy=0.;
            const double Step=double(Rate)/DeviceRate;
            const float Decay=4.f/DeviceRate,Attack=2.6f/DeviceRate;
            int64 Base=Active?Active->Head.load(std::memory_order_relaxed):0;
            int64 Stop=Active?Active->Tail.load(std::memory_order_acquire):0;
            int32 Cue=Active?Active->Audible.load():-1;
        int32 Cursor=Active?Active->Position.load():0;
            for(int32 I=0;I<Frames;++I){
                if(Active!=In.Ring&&Level<=0.f){
                    if(Active)Active->Head.store(Base,std::memory_order_release);
                    Active=In.Ring;Fraction=0.;
                Cue=Active?Active->Audible.load():-1;
                Cursor=Active?Active->Position.load():0;
                    if(!Active)break;
                    Base=Active->Head.load(std::memory_order_relaxed);
                    Stop=Active->Tail.load(std::memory_order_acquire);
                }
                if(!Active)break;
                const float Target=Active==In.Ring?In.Gain:0.f;
                if(Level<=0.f&&Target<=0.f)break;
                if(Stop-Base<=8){
                    if(Stop&&Target>0.f)++Active->Starved;
                    if(Active!=In.Ring)Level=0.f;
                    break;
                }
                Level+=FMath::Clamp(Target-Level,-Decay,Attack);
                const int32 A=int32(Base&Mask),B=int32((Base+1)&Mask);
                if(Cue>=0&&Cue!=int32(Active->Cues[A]))Cursor=Blend/2;
            Cue=Active->Cues[A];
                for(int32 S=0;S<2;++S){
                    const float V=FMath::Lerp(float(Active->Audio[2*A+S]),float(Active->Audio[2*B+S]),float(Fraction))*Level;
                    Out[2*I+S]+=V;
                    if(Inspect)Energy+=V*V;
                }
                Fraction+=Step;
                const int32 Advance=int32(Fraction);
                Base+=Advance;Cursor+=Advance;Fraction-=Advance;
            }
            if(Active){
                Active->Position.store(Cursor);
            if(Cue>=0)Active->Audible.store(Cue);
                Active->Head.store(Base,std::memory_order_release);
            }
            if(Inspect)RMS.store(FMath::RoundToInt(1.e6f*FMath::Sqrt(Energy/(2.*Frames))/32768.));
        }
    };
}
