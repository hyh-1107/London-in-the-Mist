#include "ThamesStreamPilot.h"
#include "ThamesStreamTrace.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

namespace ThamesHint
{
    struct FTile { int32 X,Y,Reserve;const TCHAR* Path; };
    const FTile List[]={
#include "ThamesStreamTiles.inl"
    };
    constexpr int32 Count=UE_ARRAY_COUNT(List);
    constexpr int32 SlotLimit=9;
    constexpr int32 ByteLimit=56*1024*1024;
    struct FSlot
    {
        TSharedPtr<FStreamableHandle> Handle;
        double Issued=0.,Expiry=0.,Retry=0.;
        bool Done=false;
    };
    // Metres to contact with a 128 m Pedestrian cell at the 181 m WP radius.
    double Edge(const FVector& To)
    {
        const double U=FMath::Max(0.,FMath::Abs(To.X)-64.);
        const double V=FMath::Max(0.,FMath::Abs(To.Y)-64.);
        return FMath::Sqrt(U*U+V*V)-181.;
    }
    FVector Offset(int32 I,const FVector& Horizon)
    {
        return FVector(List[I].X*128.-Horizon.X*.01,List[I].Y*128.-Horizon.Y*.01,0);
    }
    double Blend(double Dt,double Tau){return 1.-FMath::Exp(-FMath::Min(.085,Dt)/Tau);}
}

struct FThamesStreamPilot::FCore
{
    const FThamesMeter& Meter;
    bool Enabled;
    TUniquePtr<FThamesStreamTrace> Trace;
    TArray<ThamesHint::FSlot> Slots;
    int32 Pending=INDEX_NONE, Mode=-1;
    FVector LastGoal=FVector::ZeroVector;
    double NextScan=0.,Gate=0.,QuietUntil=0.,NextSample=0.,LastMotion=-10.,SlowMs=0.,TurnUntil=0.,LastTick=0.;
    double LastTurn=-20.,SinceMotion=0.;
    bool bSaved=false;
    double Now() const{return FPlatformTime::Seconds()-Meter.Start;}
    FCore(UWorld* World,bool Active,const FThamesMeter& InMeter,bool Observe):Meter(InMeter),Enabled(Active)
    {
        using namespace ThamesHint;
        if(Enabled)Slots.SetNum(Count);
        if(Observe)
        {
            Trace=MakeUnique<FThamesStreamTrace>(World,Meter);
            Trace->Note(TEXT("mask"),Enabled?4:0,SlotLimit,ByteLimit,Count);
            for(int I=0;I<Count;++I)
            {
                const TCHAR* S=FCString::Strrchr(List[I].Path,TCHAR('.'));
                if(S)Trace->Watched.Add(FName(S+1),I);
            }
        }
    }
    ~FCore(){Clear(TEXT("end"));}
    void Drop(int32 I,double T,const TCHAR* Why)
    {
        auto& S=Slots[I];
        if(!S.Handle)return;
        if(Pending==I)Pending=INDEX_NONE;
        const bool Completed=S.Handle->HasLoadCompleted();
        if(Completed&&!S.Done&&S.Handle->GetLoadedAsset<UStaticMesh>())
        {
            S.Done=true;
            if(Trace)Trace->Note(TEXT("ready"),I,(T-S.Issued)*1000.);
        }
        // This token is ours. Never unload a package, cancel a global IO request,
        // or release resources owned by WP, another player, or a game system.
        if(Completed)S.Handle->ReleaseHandle();else S.Handle->CancelHandle();
        if(Trace)
        {
            Trace->Note(Completed?TEXT("release"):TEXT("cancel"),I,T-S.Issued);
            Trace->Note(Why,I);
        }
        S.Handle.Reset();S.Done=false;S.Retry=T+1.6;
    }
    void Clear(const TCHAR* Why)
    {
        const double T=Now();
        for(int I=0;I<Slots.Num();++I)if(Slots[I].Handle)Drop(I,T,Why);
        Pending=INDEX_NONE;LastMotion=-10.;
        LastGoal=FVector::ZeroVector;TurnUntil=0.;LastTurn=-20.;SinceMotion=T;
    }
    void Queue(double T,double Ms,const FVector& Horizon,const FVector& Dir,double V,bool Moving,bool Busy,bool Pressure,bool Turn)
    {
        using namespace ThamesHint;
        // One outstanding I/O token. Invalidation runs every tick, even if the scan is deferred.
        if(Pending!=INDEX_NONE)
        {
            const int I=Pending;
            auto& S=Slots[I];
            if(S.Handle->HasLoadCompleted())
            {
                if(!S.Handle->GetLoadedAsset<UStaticMesh>())
                {
                    Drop(I,T,TEXT("failed"));S.Retry=DBL_MAX;
                }
                else
                {
                    Pending=INDEX_NONE;S.Done=true;
                    if(Trace)Trace->Note(TEXT("ready"),I,(T-S.Issued)*1000.);
                }
            }
            else
            {
                const FVector To=Offset(I,Horizon);
                const bool Abandon=Edge(To)>1.25 && (Turn||(Moving && FVector::DotProduct(To,Dir)<-24.)||T-LastMotion>.65);
                if(Abandon||Pressure||T-S.Issued>3.)Drop(I,T,Pressure?TEXT("pressure"):TEXT("redirect"));
            }
        }
        if(T<NextScan&&!Turn&&!Pressure)return;
        NextScan=T+.073;
        // Mode 6 is bicycle travel. The WP activation shape stays identical.
        const bool Bike=Mode==6;
        const bool Straight=Mode==5||(T-SinceMotion>=(Bike?.33:.48)&&T-LastTurn>=(Bike?.94:1.35));
        const bool CanIssue=Straight&&Moving&&!Busy&&!Pressure&&T>=QuietUntil&&T>=Gate&&T>=TurnUntil&&
            Ms<28.&&SlowMs<25.8&&Pending==INDEX_NONE;
        // Scan the asset hints, not the world. The transient shortlist is thrown
        // away after every decision. Nothing waits in an obsolete FIFO.
        // Free roaming reverses much more often than the guided path. Avoid
        // repeatedly pulling whole groups of meshes through an ambiguous turn.
        // Give the single cancellable collision ticket time to clear its gate
        // at 10-13 m/s, while preserving the original admission and memory limits.
        const double Extra=Mode==5?FMath::Clamp(4.65*V,3.,21.):
            Bike?FMath::Clamp(1.58*V,1.25,19.):FMath::Clamp(2.15*V,1.25,9.5);
        const FVector Future=Dir*Extra;
        int Held=0,Bytes=0,Choice=INDEX_NONE;
        double Score=DBL_MAX;
        for(int I=0;I<Count;++I)
        {
            auto& S=Slots[I];
            if(!S.Handle&&(!CanIssue||T<S.Retry))continue;
            const FVector To=Offset(I,Horizon);
            const double Gap=Edge(To);
            const double Dot=FVector::DotProduct(To,Dir);
            const bool OnPath=Moving&&Gap>0.&&Gap<=Extra&&Dot>0.&&Edge(To-Future)<=0.;
            if(S.Handle)
            {
                if(OnPath)S.Expiry=T+(Bike?1.46:1.18);
                const bool Away=Moving&&Gap>1.25&&(Dot< -24.||Gap>Extra+8.);
                if(Pressure||T>=S.Expiry||T-S.Issued>=8.8||Away)
                {
                    Drop(I,T,Pressure?TEXT("pressure"):Away?TEXT("redirect"):TEXT("expiry"));continue;
                }
                ++Held;Bytes+=List[I].Reserve;continue;
            }
            if(!OnPath||Gap<.22)continue;
            // At similar arrival times, take the more expensive mesh first.
            const double Rank=Gap-.045*(List[I].Reserve/1048576.);
            if(Rank<Score){Score=Rank;Choice=I;}
        }
        if(!CanIssue||Choice==INDEX_NONE||Pending!=INDEX_NONE||Held>=SlotLimit||Bytes>ByteLimit-List[Choice].Reserve)return;
        auto& S=Slots[Choice];
        FSoftObjectPath Target{FString(List[Choice].Path)};
        auto& Manager=UAssetManager::GetStreamableManager();
        if(Target.ResolveObject()||!Manager.IsAsyncLoadComplete(Target))
        {
            S.Retry=T+1.25;
            if(Trace)Trace->Note(TEXT("already"),Choice);
            return;
        }
        const double GapTime=FMath::Clamp(.205+(FMath::Max(SlowMs,Ms)-14.)*.024,.20,.52);
        Gate=T+GapTime;
        S.Handle=Manager.RequestAsyncLoad(Target,FStreamableDelegate(),FStreamableManager::DefaultAsyncLoadPriority);
        if(!S.Handle){S.Retry=DBL_MAX;if(Trace)Trace->Note(TEXT("failed"),Choice);return;}
        S.Done=false;S.Issued=T;S.Expiry=T+(Bike?1.46:1.18);Pending=Choice;
        if(Trace)Trace->Note(TEXT("issue"),Choice,Held+1,Bytes+List[Choice].Reserve,GapTime);
    }
    void Step(const FVector& Cam,const FVector& Lead,const FVector& Direction,const FVector& Bend,
              double Speed,double Dt,bool Supported,bool Paused,bool Busy,int32 CurrentMode)
    {
        using namespace ThamesHint;
        const double T=Now();
        const double Ms=LastTick>0?FMath::Max(Dt,T-LastTick)*1000.:Dt*1000.;
        LastTick=T;
        if(CurrentMode!=Mode)
        {
            Mode=CurrentMode;
            if(Trace)Trace->Note(TEXT("mode"),Mode,Cam.X,Cam.Y,Cam.Z);
        }
        if(Trace&&T>=NextSample)
        {
            Trace->Note(TEXT("pose"),Mode,Cam.X,Cam.Y,Speed);
            Trace->Note(TEXT("horizon"),0,Lead.X,Lead.Y,0.);
            NextSample=T+.10;
        }
        if(!Enabled)return;
        if(!Supported)
        {
            if(LastMotion>=0.||Pending!=INDEX_NONE)Clear(TEXT("mode_exit"));
            return;
        }
        TRACE_CPUPROFILER_EVENT_SCOPE(Thames_Prediction);
        const double V=Speed*.01;
        const bool Moving=!Paused&&V>.46&&!Direction.IsNearlyZero();
        const bool WasMoving=T-LastMotion<.28;
        const FVector Tangent=Direction.GetSafeNormal2D();
        const FVector Dir=Bend.IsNearlyZero()?Tangent:Bend.GetSafeNormal2D();
        const bool Turn=Moving&&WasMoving&&!LastGoal.IsNearlyZero()&&FVector::DotProduct(LastGoal,Tangent)<-.25;
        if(Turn)
        {
            TurnUntil=T+(T-LastTurn<2.7?.78:.36);
            LastTurn=T;
            if(Trace)Trace->Note(TEXT("turn"),Mode,Cam.X,Cam.Y);
        }
        SlowMs=SlowMs>0.?FMath::Lerp(SlowMs,FMath::Min(45.,Ms),Blend(Dt,.34)):FMath::Min(24.,Ms);
        if(Ms>=28.||Ms>=1.55*FMath::Max(12.,SlowMs))QuietUntil=FMath::Max(QuietUntil,T+.24);
        const bool Pressure=Meter.Over>.01||(Meter.Budget>0.&&Meter.Local>.82*Meter.Budget)||
            (Meter.FreeRAM>0.&&Meter.FreeRAM<4352.)||(Meter.FreeCommit>0.&&Meter.FreeCommit<4096.);
        if(Moving)
        {
            if(!WasMoving||Turn)SinceMotion=T;
            LastMotion=T;LastGoal=Tangent;
        }
        if(LastMotion>=0.)
        {
            const bool Aligned=FVector::DotProduct(Lead-Cam,Tangent)>1200.;
            Queue(T,Ms,Lead,Dir,V,Moving&&Aligned,Busy,Pressure,Turn);
        }
    }
};

FThamesStreamPilot::FThamesStreamPilot(UWorld* W,bool Enabled,const FThamesMeter& M,bool Trace)
    :Core(MakeUnique<FCore>(W,Enabled,M,Trace)){}
FThamesStreamPilot::~FThamesStreamPilot()=default;
void FThamesStreamPilot::Reset(const FVector& P)
{
    Core->Clear(TEXT("teleport"));Core->QuietUntil=Core->Now()+.40;
    if(Core->Trace)Core->Trace->Note(TEXT("arrival"),0,P.X,P.Y,P.Z);
}
void FThamesStreamPilot::Ready(const FVector& P,bool Failed)
{
    if(Core->Trace)Core->Trace->Note(TEXT("ready_zone"),Failed,P.X,P.Y,P.Z);
}
void FThamesStreamPilot::Verify(bool DLSS,bool Sound,bool Hud,bool Map)
{
    if(Core->Trace)Core->Trace->Note(TEXT("player"),DLSS,Sound,Hud,Map);
}
void FThamesStreamPilot::Step(const FVector& Camera,const FVector& Lead,const FVector& Travel,const FVector& Bend,
                             double Speed,double Dt,bool Supported,bool Paused,bool Busy,int32 Mode)
{
    Core->Step(Camera,Lead,Travel,Bend,Speed,Dt,Supported,Paused,Busy,Mode);
}
void FThamesStreamPilot::Close(const FString& Folder)
{
    if(Core->bSaved)return;
    Core->bSaved=true;
    Core->Clear(TEXT("end"));
    if(Core->Trace)Core->Trace->Save(Folder);
}

