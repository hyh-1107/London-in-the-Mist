#include "ThamesLife.h"
#include "ThamesData.h"
#include "Misc/FileHelper.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

namespace ThamesPavements
{
    static FIntPoint Cell(double X,double Y)
    {
        return FIntPoint(FMath::FloorToInt(X/6400.),FMath::FloorToInt(Y/6400.));
    }
}
bool FThamesLife::OpenPavements(int32 Expected)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_OpenPavements);
    static_assert(sizeof(FWalkLane)==32 && sizeof(FVector3f)==12);
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*FThamesSurvey::Asset(TEXT("Pavement.bin")))||
       Bytes.Num()<16||FMemory::Memcmp(Bytes.GetData(),"PW02",4)!=0)return false;
    const uint8* P=Bytes.GetData()+4;
    int32 Counts[3];FMemory::Memcpy(Counts,P,12);P+=12;
    const int32 Paths=Counts[0],Total=Counts[1],Samples=Counts[2];
    if(Paths<1 || Total!=Expected || Total<1 || Samples<8 || Paths>Total ||
        Bytes.Num()!=16ll+32ll*Paths+12ll*Total+12ll*Samples)return false;
    WalkLanes.SetNumUninitialized(Paths);
    FMemory::Memcpy(WalkLanes.GetData(),P,32ll*Paths);P+=32ll*Paths;
    int32 Waypoint=0,People=0;
    WalkGrid.Reset();NearbyLanes.Reset();WalkerCell=FIntPoint(MAX_int32,MAX_int32);
    for(int32 J=0;J<Paths;++J)
    {
        const FWalkLane& Lane=WalkLanes[J];
        if(Lane.First!=Waypoint || Lane.Member!=People ||
            Lane.Steps<8 || Lane.Steps>Samples-Waypoint || Lane.Count<1 || Lane.Count>Total-People ||
            !(Lane.Hz>0 && Lane.Hz<.4f && Lane.Radius>0 && Lane.Radius<4800.f &&
                FMath::Abs(Lane.X)<1000000.f && FMath::Abs(Lane.Y)<1000000.f))return false;
        Waypoint+=Lane.Steps;People+=Lane.Count;
        WalkGrid.FindOrAdd(ThamesPavements::Cell(Lane.X,Lane.Y)).Add(J);
    }
    if(Waypoint!=Samples||People!=Total)return false;
    TMap<int32,int32> Lookup;
    for(int32 J=0;J<Companies.Num();++J)
        if(Companies[J].bCrowd)for(const auto& I:Companies[J].Members)if(I.Track>=0)Lookup.Add(I.Track,J);
    TArray<int32> Covers;
    for(int32 Id:{674,678,687,689,690})if(const int32* Which=Lookup.Find(Id))Covers.Add(*Which);
    for(int32 Id:{535,536,553,554})
    {
        const int32* Hand=Lookup.Find(Id);
        const int32* Regular=Lookup.Find(Id<540?534:546);
        if(Hand && Regular)
        {
            Companies[*Hand].Dry=*Regular;
            Companies[*Hand].Hand=Grips.FindRef(Id);
        }
    }
    Walkers.Reset(Total);
    for(int32 J=0;J<Total;++J)
    {
        int32 Source;FMemory::Memcpy(&Source,P,4);P+=4;
        const int32* Id=Lookup.Find(Source);
        if(!Id)return false;
        auto& Person=Walkers.AddDefaulted_GetRef();
        Person.Company=*Id;
        const uint32 Pick=uint32(J+43)*2654435761u;
        if(Grips.Contains(Source)&&!Covers.IsEmpty())Person.Umbrella=Covers[(Pick>>13)%Covers.Num()];
        FMemory::Memcpy(&Person.Start,P,4);P+=4;
        FMemory::Memcpy(&Person.Scale,P,4);P+=4;
        if(!(Person.Start>=0 && Person.Start<=1 && Person.Scale>.68f && Person.Scale<1.31f))return false;
    }
    Footfalls.SetNumUninitialized(Samples);
    FMemory::Memcpy(Footfalls.GetData(),P,12ll*Samples);
    UE_LOG(LogTemp,Display,TEXT("THAMES_PAVEMENTS people=%d paths=%d points=%d sectors=%d"),Total,Paths,Samples,WalkGrid.Num());
    return true;
}

void FThamesLife::StepPavements(const FVector& Camera,float Delta)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_Pavements);
    OnPavement=0;
    if(WalkLanes.IsEmpty())return;
    const auto Cell=ThamesPavements::Cell(Camera.X,Camera.Y);
    if(Cell!=WalkerCell)
    {
        NearbyLanes.Reset();
        WalkerCell=Cell;
        for(int32 X=-4;X<=4;++X)
            for(int32 Y=-4;Y<=4;++Y)
                if(const auto* Ids=WalkGrid.Find(Cell+FIntPoint(X,Y)))NearbyLanes.Append(*Ids);
        // Preserve instance order and motion history across cell boundaries.
        NearbyLanes.Sort();
    }
    const double Sight=Settings->Quality ? 14400. : 11900.;
    for(int32 Index:NearbyLanes)
    {
        const FWalkLane& Lane=WalkLanes[Index];
        const double CentreDistance=FMath::Square(Camera.X-Lane.X)+FMath::Square(Camera.Y-Lane.Y);
        if(CentreDistance>FMath::Square(Sight+Lane.Radius+5350.))continue;
        const double Turn=Seconds*Lane.Hz;
        const double Cycle=Turn-FMath::FloorToDouble(Turn);
        const FVector3f* Path=Footfalls.GetData()+Lane.First;
        for(int32 Id=Lane.Member;Id<Lane.Member+Lane.Count;++Id)
        {
            // Leave some late-night paths quiet; this only varies on changing weather.
            if(Settings->Weather==5&&((Id*3571u+71)%97u)<37u)continue;
            FWalker& Person=Walkers[Id];
            const FCompany& Look=Companies[Person.Company];
            const bool Rain=Person.Umbrella>=0 && (Settings->Weather==5 ||
                (Settings->Weather==1 && ((Id*1789u+81u)%100u)<19u));
            FCompany& Group=Companies[Rain||Look.Dry<0?Person.Company:Look.Dry];
            if(Rain)Companies[Person.Umbrella].bPavement=true;
            Group.bPavement=true;
            if(CentreDistance>FMath::Square(Sight+Lane.Radius+2060.))continue;
            const double Raw=(Cycle+Person.Start)*Lane.Steps;
            const double Distance=Raw>=Lane.Steps?Raw-Lane.Steps:Raw;
            const int32 I=FMath::Min(FMath::FloorToInt(Distance),Lane.Steps-1);
            const int32 J=I==Lane.Steps-1?0:I+1;
            const double Mix=Distance-I;
            FVector P=FMath::Lerp(FVector(Path[I]),FVector(Path[J]),Mix);
            const double D=FVector::DistSquared(Camera,P);
            if(D>FMath::Square(Sight+(Person.bShowing?2030.:0.)))
            {
                Person.bShowing=false;Person.Offset=FVector::ZeroVector;continue;
            }
            const int32 H=I?I-1:Lane.Steps-1;
            const int32 K=J==Lane.Steps-1?0:J+1;
            const FVector Towards=FMath::Lerp(FVector(Path[J]-Path[H]),FVector(Path[K]-Path[I]),Mix).GetSafeNormal2D();
            if(bVisitor&&D<900.*900.)
            {
                MakeRoom(P,Towards,Person.Offset,Delta);
                P+=Person.Offset;
                if(FVector::DistSquared2D(Camera,P)<36.*36.&&Camera.Z>P.Z-10.&&Camera.Z<P.Z+206.)continue;
            }
            else Person.Offset=FVector::ZeroVector;
            if(Index<WestFirstLane&&!WithinGreen(P)){Person.bShowing=false;Person.Offset=FVector::ZeroVector;continue;}
            const FRotator Facing(0.,FMath::RadiansToDegrees(FMath::Atan2(Towards.Y,Towards.X))-90.,0.);
            Group.Selection.Add(1000000+Id);
            // The root speed still matches the forward scale and VAT stride.
            const float Body=.936f+float((uint32(Id)*2179u+41u)%159u)*.001f;
            const float Height=.977f+float((uint32(Id)*1231u+14u)%46u)*.001f;
            const FTransform BodyPose(Facing,P,FVector(Body,1.f,Height)*Person.Scale);
            Group.Current.Add(BodyPose);
            if(Rain)
            {
                auto& Cover=Companies[Person.Umbrella];
                Cover.Selection.Add(2000000+Id);
                Cover.Current.Emplace(Facing,BodyPose.TransformPosition(Look.Hand),FVector(Person.Scale));
                Cover.PavementNearest=FMath::Min(Cover.PavementNearest,D);
            }
            Group.PavementNearest=FMath::Min(Group.PavementNearest,D);
            Person.bShowing=true;
            ++OnPavement;
        }
    }
}
