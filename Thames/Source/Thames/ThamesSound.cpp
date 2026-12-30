#include "ThamesSound.h"
#include "ThamesCivic104.h"
#include "ThamesMetro.h"
#include <atomic>
#include "Sound/SoundGenerator.h"
#include "ThamesLife.h"
#include "ThamesData.h"
#include "ThamesWalker.h"
#include "ThamesEvents96.h"
#include "ThamesCall100.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/ScopeLock.h"

namespace ThamesAudio
{
constexpr int LoopCount=11,Count=25;
struct FTrack
{
    const int16* PCM=nullptr;
    int32 Frames=0;
};
struct FGain
{
    float Left=0,Right=0,Pitch=1,Cut=1;
};
#include "ThamesMetroAudio.inl"
#include "ThamesTide100.inl"
struct FListening
{
    FRailCue Rail;
    FWater100 Env;
    FGain Loops[LoopCount];
    int Steps=0,Calls=0;
    float RideSpeed=0,RideChain=0,RideRain=0,RideBrake=0,RideAir=0,RideJet=0,RidePing=0;
    float FootStrength=0,CallPan=0,CallStrength=0,Gain=0;
};
struct FVoice
{
    int Id=-1;
    double Position=0;
    float Rate=1,L=0,R=0,Colour=1,MemL=0,MemR=0;
};
}
// The audio callback has no UObject references. Only scalar mix targets cross the thread boundary.
class FThamesGenerator final: public ISoundGenerator
{
    TArray<uint8> Storage;
    ThamesAudio::FTrack Clips[ThamesAudio::Count];
    ThamesAudio::FGain Current[ThamesAudio::LoopCount];
    double Heads[ThamesAudio::LoopCount]={};
    ThamesAudio::FVoice OneShots[12];
    ThamesAudio::FTide100 Tide;
    float Pole100[ThamesAudio::LoopCount][2]={};
    int32 LastFoot100=0;
    FCriticalSection Lock;
    ThamesAudio::FListening Target;
    ThamesAudio::FRailMix Rail;

    uint32 RideNoise=114715u;
    float Freewheel=0,TickPop=0,WindMemory=0,RideGain=0,LastSample=0;
    float TyreMute=0,RideWind=0,PickupPop=0,TokenAge99=1,ClickFilter99=0,LandingPop=0,LowRoad=0,LastAir=0,LastPing=0;
    int LastStep=0,LastBird=0;
    float Gain=0;
public:
    float Rate=48000;
    bool bInspect=false,bQuiet=false;
    std::atomic<int64> Rendered{0};
    std::atomic<int32> Peak{0};
    bool Load()
    {
        using namespace ThamesAudio;
        if(!FFileHelper::LoadFileToArray(Storage,*FThamesSurvey::Asset(TEXT("Riverside.bin"))))return false;
        constexpr int32 GeoBytes=256*256*sizeof(FVector2f);
        if(Storage.Num()<=16+GeoBytes||FMemory::Memcmp(Storage.GetData(),"TWA1",4))return false;
        const uint32* H=reinterpret_cast<const uint32*>(Storage.GetData());
        if(H[1]!=Count||H[2]!=24000||H[3]!=65536)return false;
        Tide.PA=FThamesCall100::Start();
        int64 Offset=16+GeoBytes;
        for(auto& C:Clips)
        {
            if(Offset+4>Storage.Num())return false;
            FMemory::Memcpy(&C.Frames,Storage.GetData()+Offset,4);
            if(C.Frames<=2||C.Frames>24000*90)return false;
            Offset+=4;
            C.PCM=reinterpret_cast<const int16*>(Storage.GetData()+Offset);
            Offset+=C.Frames*4;
            if(Offset>Storage.Num())return false;
        }
        return Offset==Storage.Num();
    }
    int32 Speech100()const{return Tide.PA?Tide.PA->Ready.load(std::memory_order_acquire):-1;}
    void Push(const ThamesAudio::FListening& X)
    {
        FScopeLock Scope(&Lock);
        Target=X;
    }
    virtual int32 GetNumChannels() const override{return 2;}
    virtual int32 OnGenerateAudio(float* Out,int32 Samples) override
    {
        using namespace ThamesAudio;
        FMemory::Memzero(Out,sizeof(float)*Samples);
        const int Frames=Samples/2;
        if(!Frames)return Samples;
        FListening Now;
        {
            FScopeLock Scope(&Lock);
            Now=Target;
        }
        Tide.PublicAddress(Now.Env);
        const auto& W=Now.Env;
        for(int32 J=FMath::Max(LastFoot100,W.Serial-4);J<W.Serial;++J){
            const auto& F=W.Gait[J%4];
            OneShots[6+J%6]={13+F.Id,0,F.Pitch,F.L,F.R,F.Colour};
        }
        LastFoot100=W.Serial;
        if(LastStep!=Now.Steps)
        {
            LastStep=Now.Steps;
            float V=Now.FootStrength;
            int Id=(LastStep*7+LastStep/5)%12;
            OneShots[LastStep%4]={13+Id,0,W.FootRate*(.94f+.017f*(Id%8)),V*(LastStep&1?.92f:1.04f),V*(LastStep&1?1.04f:.92f),W.FootTone};
        }
        if(LastBird!=Now.Calls)
        {
            LastBird=Now.Calls;
            float V=Now.CallStrength;
            OneShots[4+(LastBird&1)]={11+((LastBird+1)&1),0,.966f+.017f*(LastBird%5),V*(1-Now.CallPan),V*(1+Now.CallPan)};
        }
        const float Base=24000.f/Rate;
        const float Filter=1-FMath::Exp(-Frames/(Rate*.104f));
        for(int j=0;j<LoopCount;j++)
        {
            FGain& A=Current[j];const auto& B=Now.Loops[j];
            const float DL=(B.Left-A.Left)*Filter/Frames;
            const float DR=(B.Right-A.Right)*Filter/Frames;
            A.Pitch+=Filter*(B.Pitch-A.Pitch);
            const float Speed=A.Pitch*Base;
            A.Cut+=Filter*(B.Cut-A.Cut);auto& Pole=Pole100[j];
            auto& P=Heads[j];
            const auto& Sound=Clips[j];
            if(A.Left+A.Right+B.Left+B.Right<.00008f)
            {
                P+=Frames*Speed;
                if(P>=Sound.Frames)P=FMath::Fmod(P,double(Sound.Frames));
                Pole[0]=0;Pole[1]=0;A.Left=0;A.Right=0;
                continue;
            }
            for(int k=0;k<Frames;++k)
            {
                const int32 I=int32(P);
                const int32 J=(I+1==Sound.Frames)?0:I+1;
                const float A0=float(P-I);
                const int16* X=Sound.PCM+I*2;const int16* Y=Sound.PCM+J*2;
                A.Left+=DL;A.Right+=DR;
                Pole[0]+=A.Cut*(X[0]+A0*(Y[0]-X[0])-Pole[0]);
                Pole[1]+=A.Cut*(X[1]+A0*(Y[1]-X[1])-Pole[1]);
                Out[2*k]+=Pole[0]*A.Left;Out[2*k+1]+=Pole[1]*A.Right;
                P+=Speed;if(P>=Sound.Frames)P-=Sound.Frames;
            }
        }
        for(auto& V:OneShots)
        {
            if(V.Id<0)continue;
            auto& Sound=Clips[V.Id];
            for(int k=0;k<Frames;k++)
            {
                int32 I=int32(V.Position);
                if(I+1>=Sound.Frames){V.Id=-1;break;}
                auto* P=Sound.PCM+2*I;
                const float T=float(V.Position-I);
                V.MemL+=V.Colour*(P[0]+T*(P[2]-P[0])-V.MemL);V.MemR+=V.Colour*(P[1]+T*(P[3]-P[1])-V.MemR);
                Out[2*k]+=V.L*V.MemL;Out[2*k+1]+=V.R*V.MemR;
                V.Position+=Base*V.Rate;
            }
        }
        Rail.Render(Out,Frames,Rate,Now.Rail);
        // Non-tonal chain, pawls, tyre spray and air. Only scalar inputs cross threads.
        if(Now.RideSpeed>.001f||RideGain>.001f)
        {
            const float ToGain=(Now.RideSpeed-RideGain)/Frames;
            const float Cut=FMath::Min(1.f,2600.f/Rate);
            const float Damp=FMath::Exp(-1450.f/Rate);
            const float FloorPop=FMath::Exp(-21.f/Rate),Sweep=FMath::Exp(-31.f/Rate);
            if(Now.RideAir<.5f&&LastAir>.5f&&Now.RideSpeed>.05f)LandingPop=1.f;
            if(Now.RidePing>LastPing+.089f){
            PickupPop=1.f;
            if(Now.RidePing>1.f)TokenAge99=0.f;
        }
            LastPing=Now.RidePing;LastAir=Now.RideAir;
            const float ToAir=(Now.RideAir-TyreMute)/Frames;
            const float ToJet=(Now.RideJet-RideWind)/Frames;
            for(int i=0;i<Frames;++i){
                RideGain+=ToGain;
                RideNoise=1664525u*RideNoise+1013904223u;
                const float Noise=float(RideNoise>>9)*.0000002384185791f-1.f;
                WindMemory+=Cut*(Noise-WindMemory);
                Freewheel+=(Now.RideChain>0.f?Now.RideChain*.62f:RideGain*121.f)/Rate;
                if(Freewheel>=1.f){Freewheel-=1.f;TickPop=Now.RideChain>0.f?245.f:570.f;}
                TickPop*=Damp;
                TyreMute+=ToAir;RideWind+=ToJet;
                LowRoad+=FMath::Min(1.f,1180.f/Rate)*(Noise-LowRoad);
                LandingPop*=FloorPop;PickupPop*=Sweep;
                // Wind remains over jumps, chain and tyre contact do not.
                const float Wheel=Noise*(38.f+107.f*Now.RideRain+156.f*Now.RideBrake)+(Noise-LastSample)*TickPop;
                const float AirNoise=WindMemory*RideGain*(1350.f+RideWind*930.f+TyreMute*350.f);
                const float Contact=LandingPop*5290.f*LowRoad+PickupPop*(Noise-WindMemory)*318.f;
                // Latch, inrush of air, then the smaller mechanical catch.
            // A filtered noise envelope avoids a continuous electronic tone.
            float Clasp99=0.f;
            if(TokenAge99<.238f){
                TokenAge99+=1.f/Rate;
                const float U99=TokenAge99/.238f;
                const float Jet99=4.f*U99*(1.f-U99);
                const float Pin99=FMath::Max(0.f,1.f-81.f*FMath::Abs(TokenAge99-.147f));
                ClickFilter99+=FMath::Min(1.f,(1080.f+18100.f*U99*U99)/Rate)*(Noise-ClickFilter99);
                Clasp99=Jet99*(ClickFilter99-LowRoad)*1860.f+Pin99*(Noise-WindMemory)*1520.f;
            }
            const float Road=RideGain*(AirNoise+Wheel*(1.f-TyreMute)+Contact)+Clasp99;
                LastSample=Noise;
                Out[2*i]+=Road*.93f;Out[2*i+1]+=Road;
            }
        }
        Tide.Render(Out,Frames,Rate,Now.Env,Now.Rail);
        float Fade=(Now.Gain-Gain)*Filter/Frames;
        for(int i=0;i<Frames;i++)
        {
            Gain+=Fade;
            for(int j=i*2;j<i*2+2;j++)
            {
                const float X=Out[j]*Gain*(1.f/32768.f);
                Out[j]=X/(1.f+.366f*X*X);
            }
        }
        if(bInspect)
        {
            float P=0;
            for(int32 i=0;i<Samples;++i)P=FMath::Max(FMath::Abs(Out[i]),P);
            Peak.store(FMath::Max(Peak.load(std::memory_order_relaxed),FMath::RoundToInt(P*1000000.f)),std::memory_order_relaxed);
            Rendered.fetch_add(Frames,std::memory_order_relaxed);
            // Let the real audio device callback exercise the entire mix without
            // interrupting the owner during unattended benchmarking.
            if(bQuiet)FMemory::Memzero(Out,sizeof(float)*Samples);
        }
        return Samples;
    }
};
UThamesSound::UThamesSound(const FObjectInitializer& O):Super(O)
{
    NumChannels=2;bAllowSpatialization=false;bAutoActivate=false;
}
ISoundGeneratorPtr UThamesSound::CreateSoundGenerator(const FSoundGeneratorInitParams& Params)
{
    if(Generator)Generator->Rate=FMath::Max(8000.f,Params.SampleRate);
    UE_LOG(LogTemp,Display,TEXT("THAMES_AUDIO sample rate %.1f channels %d"),Params.SampleRate,Params.NumChannels);
    return Generator;
}
#include "ThamesAcoustic100.inl"
bool UThamesSound::Open(const FThamesLife& Life,bool bOffline)
{
    Generator=MakeShared<FThamesGenerator,ESPMode::ThreadSafe>();
    if(!Generator->Load()){Generator.Reset();return false;}
    Street=MakeShared<FAcoustic100>();
    Street->Start();
    Generator->bInspect=FParse::Param(FCommandLine::Get(),TEXT("SurveyTest"));
    Generator->bQuiet=Generator->bInspect&&!bOffline;
    if(!bOffline)Start();
    UE_LOG(LogTemp,Display,TEXT("THAMES_SOUND ear100 grid %d offline %d"),Street->Mark.Num(),bOffline);
    return true;
}
void UThamesSound::Listen(const FThamesLife& Life,const FVector& P,const FRotator& R,int Weather,float Pace,int Mode,bool bTransition,float Delta,const FThamesMetro* Trip,bool Airborne,float Rush,float Pulse)
{
    if(!Generator)return;
    using namespace ThamesAudio;
    FListening Mix;
    const bool Underground=Trip&&Trip->Active();
    Mix.Gain=bTransition||Mode==2?0.f:.88f;
    Street->Listen(Cast<AThamesWalker>(GetOwner()),Life,P,R,Trip,Delta,Weather,Mode,Generator->Speech100(),Mix);
    if(Underground)
    {
        using ERun=FThamesMetro::ERun;
        using EStep=FThamesMetro::EStep;
        const auto Phase=Trip->Run;
        const auto ModeT=Trip->Step;
        const bool Escalator=ModeT==EStep::Link||ModeT==EStep::Down||ModeT==EStep::Up;
        const bool Car=ModeT==EStep::Car;
        const bool Stay=Trip->IsPaused();
        Mix.Env.bFreeze=Stay;
        auto& Cue=Mix.Rail;
        if(!Stay)
        {
            Cue.Air=Escalator?.881f:.572f;
            Cue.Volume=float(Trip->Volume());
            Cue.Speed=float(Trip->Velocity);
            Cue.Gate=Trip->GateBeep>.02?1.f:0.f;
            Cue.Alert=Trip->Chime>.04&&(Phase==ERun::Closing?FMath::Fmod(Trip->Chime,.291)<.135:Trip->Chime>.447)?Cue.Volume:0.f;
            Cue.Drive=FMath::Clamp(Cue.Speed*.375f,0.f,1.f)*(Cue.Speed>19.56?.37f:1.f);
            Cue.Hiss=Trip->Door>.008&&Trip->Door<.991?Cue.Volume:0.f;
            if(!Car&&!Trip->Seated&&ModeT==EStep::Platform)Pace=float(Trip->Pace);
        }
    }
    const auto& Cycle=Life.Rig.Bike;
    if(Cycle.Active&&!bTransition){
        Mix.RideSpeed=FMath::Clamp(float(Cycle.Speed*.000585),0.f,1.32f);
        Mix.RideChain=float(Cycle.Drive.cadence);
        Mix.RideRain=FMath::Clamp(Life.PooledWater,0.f,1.f);
        Mix.RideBrake=Cycle.bBrake?1.f:0.f;
        Mix.RideAir=Airborne?1.f:0.f;
        Mix.RideJet=FMath::Clamp(Rush*1.5f+float(Cycle.Drive.surge)*.28f,0.f,1.f);
        Mix.RidePing=Pulse;
        if(Airborne)Mix.RideChain=0.f;
    }
    if(Pace>8&&!bTransition&&!Cycle.Active)
    {
        Travel+=Pace*Delta;
        if(Travel>=FMath::Lerp(76.f,106.f,FMath::Clamp((Pace-160.f)/266.f,0.f,1.f)))
        {
            Travel=0;Step++;
        }
    }
    else Travel=49;
    NextBird-=Delta;
    if(!Underground&&NextBird<0&&Street->BirdGain>.04f&&Weather!=5&&!bTransition)
    {
        Bird++;NextBird=24.115f+float((Bird*11)%26);
    }
    Mix.Steps=Step;Mix.Calls=Bird;Mix.FootStrength=FMath::Clamp(Pace/178.f,.4f,1.18f)*Street->FootGain;
    Mix.CallPan=Street->BirdPan*.66f;Mix.CallStrength=.65f*Street->BirdGain;
    Generator->Push(Mix);
}
void UThamesSound::Record(const FString& Folder,int Frame,double FPS)
{
    if(!Generator)return;
    if(!Recording)Recording.Reset(IFileManager::Get().CreateFileWriter(*(Folder/TEXT("sound.f32"))));
    if(!Recording)return;
    const int Samples=2*(FMath::RoundToInt((Frame+1)*48000./FPS)-FMath::RoundToInt(Frame*48000./FPS));
    Wave.SetNumUninitialized(Samples);
    Generator->OnGenerateAudio(Wave.GetData(),Samples);
    Recording->Serialize(Wave.GetData(),sizeof(float)*Samples);
}
void UThamesSound::Release()
{
    if(Recording){Recording->Close();Recording.Reset();}
    Stop();
    if(Generator&&Generator->bInspect)
        UE_LOG(LogTemp,Display,TEXT("THAMES_MIX rendered_frames=%lld peak=%.6f silent_output=%d"),
            Generator->Rendered.load(std::memory_order_relaxed),Generator->Peak.load(std::memory_order_relaxed)*1e-6,int(Generator->bQuiet));
    Generator.Reset();Street.Reset();
}
