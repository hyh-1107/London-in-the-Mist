#include "ThamesSound.h"
#include <atomic>
#include "Sound/SoundGenerator.h"
#include "ThamesLife.h"
#include "ThamesData.h"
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
    float Left=0,Right=0,Pitch=1;
};
struct FListening
{
    FGain Loops[LoopCount];
    int Steps=0,Calls=0;
    float FootStrength=0,CallPan=0,CallStrength=0,Gain=0;
};
struct FVoice
{
    int Id=-1;
    double Position=0;
    float Rate=1,L=0,R=0;
};
}
// The audio callback has no UObject references. Only scalar mix targets cross the thread boundary.
class FThamesGenerator final: public ISoundGenerator
{
    TArray<uint8> Storage;
    ThamesAudio::FTrack Clips[ThamesAudio::Count];
    ThamesAudio::FGain Current[ThamesAudio::LoopCount];
    double Heads[ThamesAudio::LoopCount]={};
    ThamesAudio::FVoice OneShots[6];
    FCriticalSection Lock;
    ThamesAudio::FListening Target;
    const FVector2f* Coast=nullptr;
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
        Coast=reinterpret_cast<const FVector2f*>(Storage.GetData()+16);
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
    FVector Surface(const FVector& Position) const
    {
        int North=FMath::Clamp(128+FMath::RoundToInt(Position.X/800.),0,255);
        int East=FMath::Clamp(128+FMath::RoundToInt(Position.Y/800.),0,255);
        const FVector2f Q=Coast[North*256+East];
        return FVector(Q.X*100.,Q.Y*100.,122);
    }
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
        if(LastStep!=Now.Steps)
        {
            LastStep=Now.Steps;
            float V=Now.FootStrength;
            int Id=(LastStep*7+LastStep/5)%12;
            OneShots[LastStep%4]={13+Id,0,.94f+.017f*(Id%8),V*(LastStep&1?.92f:1.04f),V*(LastStep&1?1.04f:.92f)};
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
            auto& P=Heads[j];
            const auto& Sound=Clips[j];
            if(A.Left+A.Right+B.Left+B.Right<.00008f)
            {
                P+=Frames*Speed;
                if(P>=Sound.Frames)P=FMath::Fmod(P,double(Sound.Frames));
                A.Left=0;A.Right=0;
                continue;
            }
            for(int k=0;k<Frames;++k)
            {
                const int32 I=int32(P);
                const int32 J=(I+1==Sound.Frames)?0:I+1;
                const float A0=float(P-I);
                const int16* X=Sound.PCM+I*2;const int16* Y=Sound.PCM+J*2;
                A.Left+=DL;A.Right+=DR;
                Out[2*k]+=(X[0]+A0*(Y[0]-X[0]))*A.Left;
                Out[2*k+1]+=(X[1]+A0*(Y[1]-X[1]))*A.Right;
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
                Out[2*k]+=V.L*(P[0]+T*(P[2]-P[0]));
                Out[2*k+1]+=V.R*(P[1]+T*(P[3]-P[1]));
                V.Position+=Base*V.Rate;
            }
        }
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
bool UThamesSound::Open(const FThamesLife& Life,bool bOffline)
{
    Generator=MakeShared<FThamesGenerator,ESPMode::ThreadSafe>();
    if(!Generator->Load()){Generator.Reset();return false;}
    TSet<int> Used;
    for(const auto& G:Life.Companies)
    {
        int Source=G.bRail?8:G.bVehicle?6:G.bWater?7:G.bGull?11:-1;
        if(Source<0)continue;
        for(const auto& M:G.Members)
        {
            if(M.Track<0||Used.Contains(M.Track))continue;
            Sources.Emplace(M.Track,Source);Used.Add(M.Track);
        }
    }
    for(const auto& L:Life.Lamps)if(L.bShop&&L.Track<0)Cafes.Add(L.Base.GetLocation());
    Generator->bInspect=FParse::Param(FCommandLine::Get(),TEXT("SurveyTest"));
    Generator->bQuiet=Generator->bInspect&&!bOffline;
    if(!bOffline)Start();
    UE_LOG(LogTemp,Display,TEXT("THAMES_SOUND moving %d interiors %d offline %d"),Sources.Num(),Cafes.Num(),bOffline);
    return true;
}
void UThamesSound::Listen(const FThamesLife& Life,const FVector& P,const FRotator& R,int Weather,float Pace,int Mode,bool bTransition,float Delta)
{
    if(!Generator)return;
    using namespace ThamesAudio;
    FListening Mix;
    const FVector Side=FRotationMatrix(R).GetUnitAxis(EAxis::Y);
    auto Pan=[&](const FVector& Q){return float(FVector::DotProduct(Side,(Q-P).GetSafeNormal()));};
    auto Level=[&](int Id,float V,float X=0,float Pitch=1.f)
    {
        X=FMath::Clamp(X,-.91f,.91f);
        Mix.Loops[Id]={V*FMath::Sqrt(1.f-X),V*FMath::Sqrt(1.f+X),Pitch};
    };
    Mix.Gain=bTransition||Mode==2?0.f:.88f;
    const FVector Water=Generator->Surface(P);
    const float Depth=float(FVector::Distance(P,Water)*.01);
    const float Bank=1-FMath::SmoothStep(6.f,86.f,Depth);
    const float Air=1-FMath::SmoothStep(24.f,195.f,float(P.Z*.01));
    const float Urban=Air*(1-.56f*Bank)*(Weather==5?.71f:1.f);
    Level(0,.76f*Urban);Level(1,.38f+.34f*Urban);
    Level(2,Bank*.828f,Pan(Water)*.43f);Level(3,Bank*.689f,Pan(Water)*.21f,.944f);
    Level(4,Weather==5?1.395f:Weather==1?.145f:Weather==4?.116f:.003f);
    float Best=1.e8;float CafePan=0;
    for(const auto& C:Cafes)
    {
        float D=float(FVector::DistSquared(C,P));
        if(D<Best){Best=D;CafePan=Pan(C);}
    }
    Level(5,.96f*(1-FMath::SmoothStep(371.f,1883.f,FMath::Sqrt(Best))),CafePan*.677f);
    float Dist[12];float LR[12]={};for(float& D:Dist)D=1.e9;
    for(const auto& Entry:Sources)
    {
        if(Life.Tracks[Entry.X].GetScale3D().GetAbsMax()<.004)continue;
        const FVector& Q=Life.Tracks[Entry.X].GetLocation();
        float D=float(FVector::DistSquared(Q,P));
        if(D<Dist[Entry.Y]){Dist[Entry.Y]=D;LR[Entry.Y]=Pan(Q);}
    }
    for(float& D:Dist)D=.01f*FMath::Sqrt(D);
    const float Road=1-FMath::SmoothStep(2.8f,35.f,Dist[6]);
    Level(6,Road*.851f,LR[6]*.81f,.83f+.192f*Road);
    Level(7,(1-FMath::SmoothStep(13.f,129.f,Dist[7]))*.845f,LR[7]*.736f);
    Level(8,(1-FMath::SmoothStep(11.f,117.f,Dist[8]))*.823f,LR[8]*.727f);
    Level(9,Road*(Weather==6?.36f:.86f),LR[6]*.83f,1.07f);
    Level(10,Mode==1?.86f:0.f);
    if(Life.PlayerGait.First||Life.PlayerGait.Run>0.f)
    {
        // The two contact poses are half a cycle apart. Do not run an
        // independent distance clock against the visible feet.
        Travel=0;
        if(Life.PlayerGait.Contact&&Pace>8&&!bTransition)++Step;
    }
    else if(Pace>8&&!bTransition)
    {
        Travel+=Pace*Delta;
        if(Travel>=FMath::Lerp(76.f,106.f,FMath::Clamp((Pace-160.f)/266.f,0.f,1.f)))
        {
            Travel=0;Step++;
        }
    }
    else Travel=49;
    NextBird-=Delta;
    if(NextBird<0&&Bank>.39f&&Weather!=5&&!bTransition)
    {
        Bird++;NextBird=24.115f+float((Bird*11)%26);
    }
    Mix.Steps=Step;Mix.Calls=Bird;Mix.FootStrength=FMath::Clamp(Pace/168.f,.502f,1.22f);
    Mix.CallPan=LR[11]*.53f;Mix.CallStrength=.84f*Bank;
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
    Generator.Reset();
}
