#include "ThamesLife.h"
#include "ThamesKensington.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Math/RotationMatrix.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"

bool FThamesLife::OpenWestStreets()
{
    const FString File=FPaths::ProjectContentDir()/TEXT("KensingtonData/streets.bin");
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.Num()<8||
       FMemory::Memcmp(Bytes.GetData(),"KST1",4)!=0)return false;
    FMemoryReader Reader(Bytes);
    Reader.Seek(4);
    int32 Count=0;
    Reader<<Count;
    if(Count<1||Count>5000)return false;
    // Validate the entire optional catalogue before touching the river's live grid.
    TArray<FWalkLane> Lanes;
    TArray<FVector3f> Points;
    Lanes.Reserve(Count);
    Points.Reserve(Bytes.Num()/12);
    int32 Cars=0,People=0;
    for(int32 I=0;I<Count;++I)
    {
        int32 Motor=0;
        FWalkLane L{};
        Reader<<Motor<<L.Steps<<L.Count<<L.Hz;
        if(Reader.IsError()||Motor<0||Motor>1||L.Steps<8||L.Steps>8192||L.Count<=0||L.Count>64||
           !(L.Hz>0&&L.Hz<.4f)||Reader.TotalSize()-Reader.Tell()<12LL*L.Steps)return false;
        L.Member=Motor?-1:0;
        L.First=Points.Num();
        FVector Centre=FVector::ZeroVector;
        for(int32 J=0;J<L.Steps;++J)
        {
            auto& P=Points.AddDefaulted_GetRef();
            Reader<<P.X<<P.Y<<P.Z;
            if(P.ContainsNaN()||!FThamesKensington::West(FVector(P))||P.Y< -540000||
               FMath::Abs(P.X)>160000||FMath::Abs(P.Z)>6000)return false;
            Centre+=FVector(P);
        }
        Centre/=L.Steps;
        L.X=Centre.X;L.Y=Centre.Y;
        for(int32 J=0;J<L.Steps;++J)
        {
            const FVector P(Points[L.First+J]);
            if(FVector::Dist(P,FVector(Points[L.First+(J+1)%L.Steps]))>130.)return false;
            L.Radius=FMath::Max(L.Radius,float(FVector::Dist2D(P,Centre)));
        }
        if(!Motor&&L.Radius>=4800)return false;
        if(Motor)Cars+=L.Count;else People+=L.Count;
        Lanes.Add(L);
    }
    if(Reader.IsError()||!Reader.AtEnd()||Cars>256||People>25000)return false;
    const int32 Original=Walkers.Num();
    Walkers.Reserve(Original+People);
    WalkLanes.Reserve(WalkLanes.Num()+Count);
    Footfalls.Reserve(Footfalls.Num()+Points.Num());
    WestFirstLane=WalkLanes.Num();
    WestFirstCompany=Companies.Num();
    for(int32 I=0;I<2;++I)
    {
        auto& C=Companies.AddDefaulted_GetRef();
        C.Id=FString::Printf(TEXT("Motor%d"),I);
        C.Model=TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(FString::Printf(TEXT("/Game/Kensington/Mesh/Motor%d.Motor%d"),I,I)));
        C.bVehicle=true;
    }
    for(auto L:Lanes)
    {
        const int32 Offset=L.First;
        if(L.Member<0)
        {
            auto& Road=WestRoads.AddDefaulted_GetRef();
            Road.Path.Append(Points.GetData()+Offset,L.Steps);
            Road.Cars=L.Count;Road.Hz=L.Hz;
            continue;
        }
        if(!Original)continue;
        L.First=Footfalls.Num();L.Member=Walkers.Num();
        Footfalls.Append(Points.GetData()+Offset,L.Steps);
        for(int32 J=0;J<L.Count;++J)
        {
            const int32 Seed=int32((uint32(Walkers.Num())*2654435761u)%uint32(Original));
            FWalker Person=Walkers[Seed];
            Person.Start=(J+Person.Start*.75f)/L.Count;
            Walkers.Add(Person);
        }
        WalkGrid.FindOrAdd(FIntPoint(FMath::FloorToInt(L.X/6400.f),FMath::FloorToInt(L.Y/6400.f))).Add(WalkLanes.Add(L));
    }
    UE_LOG(LogTemp,Display,TEXT("THAMES_WEST_LIFE circuits=%d cars=%d people=%d"),WestRoads.Num(),Cars,Walkers.Num()-Original);
    return true;
}

void FThamesLife::StepWestCars(const FVector& Camera,float Delta)
{
    WestCars.Reset();
    if(Settings->bIsolateCars||!FThamesKensington::West(Camera))return;
    int32 Id=0;
    for(auto& Road:WestRoads)
    {
        // Keep the convoy's spacing when a pedestrian stops in front of a car.
        bool Yield=false;
        const int32 N=Road.Path.Num();
        for(int32 J=0;J<Road.Cars;++J,++Id)
        {
            const double T=Road.Phase+double(J)/Road.Cars;
            const double F=(T-FMath::FloorToDouble(T))*N;
            const int32 I=FMath::Min(N-1,FMath::FloorToInt(F));
            const FVector A(Road.Path[I]),B(Road.Path[(I+1)%N]);
            const FVector P=FMath::Lerp(A,B,F-I);
            const double D=FVector::DistSquared(Camera,P);
            if(D>17500.*17500.)continue;
            auto& Company=Companies[WestFirstCompany+Id%2];
            Company.bPavement=true;
            Company.PavementNearest=FMath::Min(Company.PavementNearest,D);
            if(D>14500.*14500.)continue;
            const FVector Along=(B-A).GetSafeNormal();
            const FTransform Car(FRotationMatrix::MakeFromYZ(Along,FVector::UpVector).ToQuat(),P);
            const FVector Local=Car.InverseTransformPositionNoScale(Visitor);
            Yield|=bVisitor&&FMath::Abs(Local.Z)<175.&&FMath::Abs(Local.X)<155.&&Local.Y>0.&&Local.Y<535.;
            Company.Selection.Add(3000000+Id);
            Company.Current.Add(Car);
            if(D<1300.*1300.&&Company.Group.IsValid())WestCars.Add(Car);
        }
        if(!Yield)Road.Phase=FMath::Fmod(Road.Phase+Delta*Road.Hz,1.);
    }
}
