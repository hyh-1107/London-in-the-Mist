#include "ThamesSound.h"
#include "ThamesRideSound105.h"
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
#include "ThamesDisc107.inl"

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
#include "ThamesSole107.inl"
constexpr int32 ShoeCount107=23;
struct FListening
{
    FRailCue Rail;
    FWater100 Env;
    FGain Loops[LoopCount];
    int Steps=0,Calls=0,Shoe=0,Side=0;
    float FootPitch=1.f,FootColour=1.f;
    int Grid106=0,Sheet106=0;
    bool Back106=false;
    bool Go106=false;
    ThamesSound105::Input Riding;
    ThamesRadio107::FSignal Radio;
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
    TArray<uint8> Storage,Shoes107;
    ThamesAudio::FTrack Clips[ThamesAudio::Count+ThamesAudio::ShoeCount107];
    bool bShoesReady=false;
    bool LoadShoe107(){
        using namespace ThamesAudio;
        const auto File=FPaths::ProjectContentDir()/TEXT("Atlas100/Soles107.bin");
        TUniquePtr<IFileHandle> In(FPlatformFileManager::Get().GetPlatformPhysical().OpenRead(*FPaths::ConvertRelativePathToFull(File)));
        if(!In||In->Size()<12||In->Size()>2048*1024)return false;
        Shoes107.SetNumUninitialized(int32(In->Size()));
        if(!In->Read(Shoes107.GetData(),Shoes107.Num())||FMemory::Memcmp(Shoes107.GetData(),"S107",4))return false;
        int32 Pos=4;
        auto Next=[&](){uint32 N=0;if(Pos+4<=Shoes107.Num()){FMemory::Memcpy(&N,Shoes107.GetData()+Pos,4);Pos+=4;}return N;};
        if(Next()!=24000||Next()!=ShoeCount107)return false;
        for(int j=0;j<ShoeCount107;++j){
            const uint32 N=Next();
            if(N<2000||N>18000||Pos+4*int32(N)>Shoes107.Num())return false;
            Clips[Count+j]={reinterpret_cast<const int16*>(Shoes107.GetData()+Pos),int32(N)};
            Pos+=4*int32(N);
        }
        return Pos==Shoes107.Num();
    }
    ThamesAudio::FGain Current[ThamesAudio::LoopCount];
    double Heads[ThamesAudio::LoopCount]={};
    ThamesAudio::FVoice OneShots[12];
    ThamesAudio::FTide100 Tide;
    float Pole100[ThamesAudio::LoopCount][2]={};
    int32 LastFoot100=0;
    FCriticalSection Lock;
    ThamesAudio::FListening Target;
    int LastGrid106=0,LastSheet106=0;
    float SheetTime106=1.f,FilmSlow106=0.f,FilmFast106=0.f;
    uint32 Ratchet106=0x605DB316u;
    bool Rewind106=false;
    float SignalTime106=1.f;
    bool Go106=false;
    ThamesAudio::FRailMix Rail;

    ThamesSound105::Bike Rolling;
    int LastStep=0,LastBird=0;
    float Gain=0;
public:
    ThamesAudio::FBoots107 Boots;
    ThamesRadio107::FProgram Program107,Station107;
    ThamesRadio107::FMixer Receiver107;
    float Rate=48000;
    bool bInspect=false,bQuiet=false;
    std::atomic<int64> Rendered{0};
    std::atomic<int32> Peak{0};
    std::atomic<int32> Stem105{0},Level105{0};
    double NextMeter105=0;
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
        for(int i=0;i<Count;++i)
        {
            auto& C=Clips[i];
            if(Offset+4>Storage.Num())return false;
            FMemory::Memcpy(&C.Frames,Storage.GetData()+Offset,4);
            if(C.Frames<=2||C.Frames>24000*90)return false;
            Offset+=4;
            C.PCM=reinterpret_cast<const int16*>(Storage.GetData()+Offset);
            Offset+=C.Frames*4;
            if(Offset>Storage.Num())return false;
        }
        bShoesReady=LoadShoe107();
        Boots.Inspect=FParse::Param(FCommandLine::Get(),TEXT("THFootAudit"));
        THAMES_EVENT96(Display,TEXT("R107 foley samples=%d"),bShoesReady?ShoeCount107:0);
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
            const int Id=bShoesReady?Count+FMath::Clamp(Now.Shoe,0,ShoeCount107-1):13+LastStep%12;
            OneShots[LastStep%4]={Id,0,Now.FootPitch,V*(Now.Side?.94f:1.04f),V*(Now.Side?1.04f:.94f),Now.FootColour};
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
        const float StemPower=Rolling.Mix(Out,Frames,Rate,Now.Riding,bInspect);
        Tide.Render(Out,Frames,Rate,Now.Env,Now.Rail);
        Receiver107.Duck(Out,Frames,Rate,Now.Radio,bInspect);
        // Short dry timing transponder and relay click. State stays on the
        // mixer thread, under the normal user volume, fade and mute controls.
        if(LastGrid106!=Now.Grid106){
            LastGrid106=Now.Grid106;Go106=Now.Go106;SignalTime106=0.f;
        }
        const float Tail106=Go106?.243f:.108f;
        for(int i=0;i<Frames&&SignalTime106<Tail106;++i)
        {
            const float T=SignalTime106;
            const float Env=FMath::Min(1.f,T*620.f)*FMath::Min(1.f,(Tail106-T)*50.f);
            const float F=Go106?1178.f:748.f;
            const float Face=FMath::Sin(2.f*PI*F*T)+.14f*FMath::Sin(2.f*PI*F*T*2.06f);
            const float Cue=Env*(Face*2360.f*FMath::Exp(-T*5.f)+1770.f*FMath::Sin(2.f*PI*2107.f*T)*FMath::Exp(-T*229.f));
            Out[2*i]+=Cue;Out[2*i+1]+=Cue;
            SignalTime106+=1.f/Rate;
        }
        // Short gear-selector latch and air displacement, following the direction
        // of the graphic. Stereo, non-tonal, routed through the same user gain.
        if(LastSheet106!=Now.Sheet106){
            LastSheet106=Now.Sheet106;Rewind106=Now.Back106;SheetTime106=0.f;
            FilmFast106=FilmSlow106=0.f;
        }
        for(int i=0;i<Frames&&SheetTime106<.284f;++i){
            const float T=SheetTime106,U=T/.284f;
            Ratchet106=1664525u*Ratchet106+1013904223u;
            const float N=float(Ratchet106>>9)*(1.f/4194304.f)-1.f;
            const float Pan=(U-.5f)*(Rewind106?-1.f:1.f);
            const float Air=FMath::Square(4.f*U*(1.f-U));
            FilmSlow106+=.012f*(N-FilmSlow106);
            FilmFast106+=(.193f-.157f*U)*(N-FilmFast106);
            const float Tick=FMath::Max(0.f,1.f-T*66.f);
            const float Latch=FMath::Max(0.f,1.f-FMath::Abs(T-.154f)*111.f);
            const float Value=(FilmFast106-FilmSlow106)*Air*3670.f+N*(Tick*1230.f+Latch*615.f);
            Out[2*i]+=Value*(.87f-Pan);Out[2*i+1]+=Value*(.87f+Pan);
            SheetTime106+=1.f/Rate;
        }
        Receiver107.Render(Out,Frames,Rate,Now.Radio,bInspect);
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
            Stem105.store(FMath::RoundToInt(1.e6f*FMath::Sqrt(StemPower)*Gain),std::memory_order_relaxed);
            Level105.store(FMath::RoundToInt(1.e6f*P),std::memory_order_relaxed);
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
    Generator->bQuiet=Generator->bInspect&&!bOffline&&!FParse::Param(FCommandLine::Get(),TEXT("THAudible105"));
    if(!bOffline)Start();
    UE_LOG(LogTemp,Display,TEXT("THAMES_SOUND ear100 grid %d offline %d"),Street->Mark.Num(),bOffline);
    return true;
}
void UThamesSound::Listen(const FThamesLife& Life,const FVector& P,const FRotator& R,int Weather,float Pace,int Mode,bool bTransition,float Delta,const FThamesMetro* Trip,bool Airborne,float Rush,float Pulse)
{
    if(!Generator)return;
    using namespace ThamesAudio;
    FListening Mix;
    Mix.Grid106=GridCount106;Mix.Go106=Go106;
    Mix.Sheet106=SheetCount106;Mix.Back106=Reverse106;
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
        auto& Tyre=Mix.Riding;
        Tyre.metres=FMath::Clamp(float(FMath::Max(Cycle.Speed,Cycle.Reverse99)*.01),0.f,40.f);
        Tyre.rpm=Airborne||!Cycle.bPedal?0.f:float(Cycle.Drive.cadence);
        Tyre.gear=Cycle.Drive.gear;
        Tyre.rain=FMath::Clamp(Life.PooledWater,0.f,1.f);
        Tyre.brake=Cycle.bBrake?1.f:0.f;
        Tyre.air=Airborne?1.f:0.f;
        Tyre.jet=FMath::Clamp(Rush*1.5f+float(Cycle.Drive.surge)*.28f,0.f,1.f);
        Tyre.ping=Pulse;
        Tyre.hits=Cycle.Impulse105;
        Tyre.hit=float(Cycle.Knock105);
        Tyre.rough=FMath::Clamp(float(Cycle.Rattle100),0.f,1.f);
        Tyre.race=Life.ClosedRoad96!=0;
    }
    auto& Shoes107=Generator->Boots;
    Shoes107.Sense(Life.Rig,Pace,Delta,Airborne,bTransition||Cycle.Active||Mode==2||Life.Rig.bFlying100||
        Life.Rig.Seat>.001f||Life.Rig.Transfer>.001f,Underground,Mix.Env,Street->FootGain,Street->Tone);
    NextBird-=Delta;
    if(!Underground&&NextBird<0&&Street->BirdGain>.04f&&Weather!=5&&!bTransition)
    {
        Bird++;NextBird=24.115f+float((Bird*11)%26);
    }
    if(auto* Owner107=Cast<AThamesWalker>(GetOwner())){
        auto& Circuit107=Owner107->Ride96;
        const bool Running107=Circuit107.InMotion();
        const bool Audible107=Running107&&Mode!=2&&!bTransition&&!Owner107->Stay96.Open()&&Circuit107.bMusic107;
        const float Gain107=Owner107->Options.RadioVolume107*.0052f;
        const float Level107=Circuit107.Phase==ThamesCircuit96::EPhase::Line?.27f:1.f;
        const int32 Heard107=Generator->Program107.Update(Circuit107.Order107,Running107?Circuit107.Track107:-1,
              Circuit107.RadioRev107,Mode==2||!Circuit107.bMusic107?0.f:Gain107*Level107,!Audible107,Mix.Radio);
        if(Heard107>=0&&Heard107!=Circuit107.Heard107){
            Circuit107.Heard107=Circuit107.Track107=Heard107;
            Circuit107.Caption107=4.9;
            THAMES_EVENT96(Display,TEXT("R107 radio playing=%d at=%.3f"),Heard107+1,Circuit107.Time);
        }
        auto& Handset107=Owner107->Pocket100.Music;
        // Separate spool retains the phone's precise playback position through a
        // race. Only one ring can be audible, even during a rapid abort/restart.
        if(!Circuit107.Active()&&Handset107.bOpen){
            const bool Play=Handset107.bPlay&&Mode!=2&&!bTransition&&!Owner107->UI.bTitle&&Gain107>0.f;
            const int Playing=Generator->Station107.Update(Handset107.Order,Handset107.Chosen,
                Handset107.Revision,Play?Gain107:0.f,!Play,Mix.Radio);
            if(Mix.Radio.Ring){
                Handset107.Position=Mix.Radio.Ring->Position.load()/float(ThamesRadio107::Rate);
                Handset107.bFailed=Mix.Radio.Ring->Unusable.load()!=0;
                if(Handset107.bFailed)Handset107.bPlay=false;
            }
            Mix.Radio.bDampen=Play&&!Handset107.bFailed;
            if(Playing>=0&&Playing!=Handset107.Heard){
                Handset107.Heard=Handset107.Chosen=Playing;
                THAMES_EVENT96(Display,TEXT("R107 handset song=%d progress=%.3f"),Playing+1,Handset107.Position);
            }
        }
    }
    Mix.Steps=Shoes107.Index;Mix.Calls=Bird;Mix.FootStrength=Shoes107.Strength;
    Mix.Shoe=Shoes107.Clip;Mix.Side=Shoes107.Side;
    Mix.FootPitch=Shoes107.Rate;Mix.FootColour=Shoes107.Colour;
    Mix.CallPan=Street->BirdPan*.66f;Mix.CallStrength=.65f*Street->BirdGain;
    Mix.Riding.hits=Cycle.Impulse105;
    Generator->Push(Mix);
    if(Generator->bInspect&&(Cycle.Active||Mix.Radio.Ring||Shoes107.Inspect)&&ThamesEvents96::Active()&&(Generator->NextMeter105-=Delta)<=0.){
        Generator->NextMeter105=.31;
        if(Mix.Radio.Ring||Shoes107.Inspect)THAMES_EVENT96(Display,TEXT("R107 monitor t=%.3f phone=%d on=%d ride=%d duck=%d progress=%.3f envelope=%.6f"),
            Shoes107.Clock,int(Mix.Radio.bDampen),int(Mix.Radio.Gain>0),int(Cycle.Active),Generator->Receiver107.StreetMeter.load(),
            Mix.Radio.Ring?Mix.Radio.Ring->Position.load()/48000.:0.,Generator->Receiver107.RMS.load()*.000001);
        if(Mix.Radio.Ring)THAMES_EVENT96(Display,TEXT("R107 level track=%d gain=%.3f rms=%.6f buffer=%d"),
            Mix.Radio.Ring->Audible.load()+1,Mix.Radio.Gain,Generator->Receiver107.RMS.load()*1.e-6,
            int32(Mix.Radio.Ring->Tail.load()-Mix.Radio.Ring->Head.load()));
        THAMES_EVENT96(Display,TEXT("WHEEL105 race=%d mps=%.2f rpm=%.1f stem=%.6f peak=%.6f frames=%lld mix=%d muted=%d bicycle=%.2f"),
            int(Mix.Riding.race),Mix.Riding.metres,Mix.Riding.rpm,
            Generator->Stem105.load(std::memory_order_relaxed)*1.e-6,Generator->Level105.load(std::memory_order_relaxed)*1.e-6,
            Generator->Rendered.load(std::memory_order_relaxed),Mode,int(Generator->bQuiet),Mix.Riding.volume);
    }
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
    if(Generator){Generator->Program107.Close();Generator->Station107.Close();}
    Generator.Reset();Street.Reset();
}
