#include "ThamesWalkPacing.h"
#include "ThamesWalkBudget.h"
#include "ThamesMeter.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Misc/FileHelper.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

namespace ThamesWalkBudget
{
    struct FTile { int32 X,Y,Bytes; const TCHAR* Asset; };
    static const FTile Tiles[]={
#include "ThamesWalkIndex.inl"
    };
}

FThamesWalkPacing::~FThamesWalkPacing()
{
    for(auto& Slot:Slots)if(Slot.Handle)Slot.Handle->CancelHandle();
}

void FThamesWalkPacing::Note(double Now,int32 Index,const TCHAR* Action)
{
    if(!bRecord)return;
    if(Events.Num()>=4096){++Dropped;return;}
    Events.Add(FEvent{Now,Index,Action});
}

void FThamesWalkPacing::Release(int32 Index,double Now)
{
    auto& Slot=Slots[Index];
    Note(Now,Index,Slot.Ready?TEXT("release"):TEXT("cancel"));
    if(InFlight==Index)InFlight=INDEX_NONE;
    Slot.Handle->CancelHandle();
    Slot.Handle.Reset();
    Slot.Ready=false;
    Slot.Retry=Now+2.;
}

void FThamesWalkPacing::Update(const FVector& Lead,const FVector& Heading,double Speed,double Delta,
                               bool Walking,const FThamesMeter& Meter)
{
    using namespace ThamesWalkBudget;
    const double Now=FPlatformTime::Seconds()-Meter.Start;
    if(Delta>=.024)NextIssue=FMath::Max(NextIssue,Now+.20);
    // Recheck just the outstanding request every frame, even when scans
    // are throttled. Cancel only our interest, never a WP or shared request.
    if(InFlight!=INDEX_NONE)
    {
        const auto& Tile=Tiles[InFlight];
        const auto& Slot=Slots[InFlight];
        const FVector Travel=Heading.GetSafeNormal2D();
        if(!Slot.Handle->HasLoadCompleted()&&(!Walking||
            OffCourse(Tile.X*128.-Lead.X*.01,Tile.Y*128.-Lead.Y*.01,Travel.X,Travel.Y,Speed*.01)))
            Release(InFlight,Now);
    }
    if(Now<NextScan)return;
    NextScan=Now+.05;
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_WalkPacing);
    if(Slots.IsEmpty())
    {
        if(!Walking||Speed<80.)return;
        Slots.SetNum(UE_ARRAY_COUNT(Tiles));
    }
    const bool Pressure=Meter.Over>0.||(Meter.FreeRAM>0.&&Meter.FreeRAM<3072.)||
        (Meter.Budget>0.&&Meter.Local>.85*Meter.Budget);
    const FVector Direction=Heading.GetSafeNormal2D();
    const bool Predict=Walking&&!Pressure&&Speed>=80.&&!Direction.IsNearlyZero();
    const double IntervalSeconds=Interval(Delta*1000.);
    int32 Held=0,Bytes=0,Pick=INDEX_NONE;
    double Best=DBL_MAX;
    bool Pending=false;
    // Rebuild the queue from current motion. No stale deferred requests survive a scan.
    for(int32 I=0;I<Slots.Num();++I)
    {
        const auto& Tile=Tiles[I];
        auto& Slot=Slots[I];
        const double X=Tile.X*128.-Lead.X*.01,Y=Tile.Y*128.-Lead.Y*.01;
        const double Ahead=Predict?Candidate(X,Y,Direction.X,Direction.Y,Speed*.01):-1.;
        if(Slot.Handle)
        {
            if(!Slot.Ready&&Slot.Handle->HasLoadCompleted())
            {
                if(!Cast<UStaticMesh>(Slot.Handle->GetLoadedAsset()))
                {
                    Note(Now,I,TEXT("failed"));
                    Release(I,Now);
                    Slot.Retry=DBL_MAX;
                    continue;
                }
                InFlight=INDEX_NONE;
                Slot.Ready=true;
                Note(Now,I,TEXT("ready"));
            }
            // Retain across the WP handoff. A stop or a turn ends renewal.
            if(Ahead>=0.)Slot.KeepUntil=Now+1.5;
            if(!Walking||Pressure||Now>=Slot.KeepUntil||Now-Slot.Issued>=10.)
            {
                Release(I,Now);
                continue;
            }
            ++Held;
            Bytes+=Tile.Bytes;
            Pending|=!Slot.Ready;
        }
        else if(Ahead>=0.&&Now>=Slot.Retry&&Ahead<Best)
        {
            Pick=I;
            Best=Ahead;
        }
    }
    if(Pick==INDEX_NONE||Now<NextIssue||IntervalSeconds<=0.||!Admit(Held,Bytes,Tiles[Pick].Bytes,Pending))return;
    auto& Slot=Slots[Pick];
    const FSoftObjectPath Path{FString(Tiles[Pick].Asset)};
    if(Path.ResolveObject()){Slot.Retry=Now+.5;return;}
    NextIssue=Now+IntervalSeconds;
    Slot.Handle=UAssetManager::GetStreamableManager().RequestAsyncLoad(Path,FStreamableDelegate(),
        FStreamableManager::DefaultAsyncLoadPriority);
    if(!Slot.Handle){Slot.Retry=DBL_MAX;Note(Now,Pick,TEXT("failed"));return;}
    InFlight=Pick;
    Slot.Issued=Now;
    Slot.KeepUntil=Now+1.5;
    Note(Now,Pick,TEXT("request"));
}

void FThamesWalkPacing::Save(const FString& Folder) const
{
    if(!bRecord||Folder.IsEmpty())return;
    FString Csv(TEXT("t,mesh,physics_size,action,dropped\n"));
    for(const auto& E:Events)
    {
        const auto& Tile=ThamesWalkBudget::Tiles[E.Index];
        Csv+=FString::Printf(TEXT("%.6f,%s,%d,%s,%d\n"),E.Time,Tile.Asset,Tile.Bytes,E.Action,Dropped);
    }
    FFileHelper::SaveStringToFile(Csv,*(Folder/TEXT("pacing.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
