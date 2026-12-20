#include "ThamesLife.h"
#include "ThamesData.h"
#include "HAL/FileManager.h"
#include "Misc/Parse.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

// Each lane is a periodic survey curve. Delay only a vehicle's clock, including
// its wheels and lights. This preserves the photographed shape of the road,
// the distance from the kerb and the designed minimum turning radius.
bool FThamesLife::OpenDrivers()
{
    if(!IFileManager::Get().FileExists(*FThamesSurvey::Asset(TEXT("Headways.json"))))return true;
    bTrafficDebug=FParse::Param(FCommandLine::Get(),TEXT("THTrafficQA"));
    if(FParse::Param(FCommandLine::Get(),TEXT("THNoYield")))return true;
    const auto Data=FThamesSurvey::Read(TEXT("Headways.json"));
    if(!Data||Data->GetIntegerField(TEXT("version"))!=1)return false;
    DriverByRoot.Init(-1,Clips.Num());
    for(const auto& Row:Data->GetArrayField(TEXT("drivers")))
    {
        const auto& L=Row->AsObject();
        FDriver D;
        D.Root=L->GetIntegerField(TEXT("root"));
        D.Leader=L->GetIntegerField(TEXT("leader"));
        if(!Clips.IsValidIndex(D.Root)||!Clips.IsValidIndex(D.Leader)||Clips[D.Root].Kind!=4||D.Root!=Clips[D.Root].Parent)return false;
        D.Gap=L->GetNumberField(TEXT("clear"));
        D.Nominal=L->GetNumberField(TEXT("nominal"));
        D.Left=L->GetNumberField(TEXT("width"));
        D.Front=L->GetNumberField(TEXT("front"));
        D.Rear=L->GetNumberField(TEXT("rear"));
        D.Top=L->GetNumberField(TEXT("height"));
        D.Next=D.Velocity=D.Nominal;
        if(D.Nominal<=0||D.Left<=0||DriverByRoot[D.Root]>=0)return false;
        DriverByRoot[D.Root]=Drivers.Add(D);
    }
    // Evenly stagger partial service on the upstream and downstream loops.
    int32 TaxiIndex=0,SaloonIndex=0,CycleIndex=0;
    for(auto& D:Drivers)
    {
        int32& Seq=D.Left<60.?CycleIndex:(D.Top>=185.?TaxiIndex:SaloonIndex);
        if(D.Top<300.)
        {
            const uint32 Slot=uint32(Seq++);
            // Bit reversed rank. Every consecutive pair retains a vehicle at 50%.
            uint32 Bits=0;
            for(uint32 K=0;K<8u;K++)Bits=(Bits<<1u)|((Slot>>K)&1u);
            D.Service=(float(Bits)+.5f)/256.f;
        }
        else D.Service=-1.f; // Retain both directions of the local bus service.
        D.Leader=DriverByRoot[D.Leader];
        if(!Drivers.IsValidIndex(D.Leader))return false;
        const auto& A=Drivers[D.Leader];
        D.Gap-=D.Front+A.Rear;
        if(D.Gap<=60||FMath::Abs(D.Nominal-A.Nominal)>.25)return false;
    }
    for(int i=0;i<Clips.Num();i++)if(Clips[i].Kind==2&&Clips[i].Parent==i)Crossers.Add(i);
    UE_LOG(LogTemp,Display,TEXT("THAMES_TRAFFIC drivers=%d pedestrian_roots=%d"),Drivers.Num(),Crossers.Num());
    return true;
}
bool FThamesLife::VehicleOverlap(const FVector& Q,const FVector& From,double Shoulder) const
{
    for(const FTransform& T:WestCars)
    {
        auto Clearance=[&](const FVector& Point)
        {
            const FVector P=T.InverseTransformPositionNoScale(Point);
            if(P.Z< -150.||P.Z>170.)return 10000.;
            return FMath::Max(FMath::Abs(P.X)-96.,FMath::Abs(P.Y)-236.);
        };
        if(Clearance(Q)<Shoulder&&Clearance(Q)<=Clearance(From))return true;
    }
    for(const FDriver& D:Drivers)
    {
        if(D.bSilent||!WithinGreen(Tracks[D.Root].GetLocation()))continue;
        const auto& T=Tracks[D.Root];
        if(FVector::DistSquared2D(T.GetLocation(),Q)>880.*880.)continue;
        auto Margin=[&D,&T](const FVector& P)
        {
            const FVector Local=T.InverseTransformPositionNoScale(P);
            if(Local.Z< -132.||Local.Z>D.Top-26.)return 10000.;
            return FMath::Max3(FMath::Abs(Local.X)-D.Left,Local.Y-D.Front,-D.Rear-Local.Y);
        };
        const double Now=Margin(Q);
        if(Now<Shoulder&&(Q==From||Now<=Margin(From)+.0001))return true;
    }
    return false;
}
bool FThamesLife::TrafficAhead(const FVector& From,const FVector& Into)
{
    if(VehicleOverlap(Into,From,26.)){VehicleBlocks++;return true;}
    return false;
}
void FThamesLife::Drive(double Delta,const FVector& Camera)
{
    if(Drivers.IsEmpty()||Delta<=0)return;
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_LanePriority);
    const FVector FrameVelocity=(Visitor-LastVisitor)/Delta;
    if(bVisitor&&bHadVisitor&&FrameVelocity.SizeSquared2D()<910.*910.)
        VisitorVelocity=FMath::VInterpTo(VisitorVelocity,FrameVelocity,Delta,11.f);
    else VisitorVelocity=FVector::ZeroVector;
    bHadVisitor=bVisitor;LastVisitor=Visitor;
    if(bVisitor&&bTrafficDebug&&VehicleOverlap(Visitor,Visitor,0))InsideVehicle++;
    // A leader's velocity is read from the previous step for every follower.
    // Integrate all clocks together, avoiding order-dependent oscillation.
    for(auto& D:Drivers)
    {
        const auto& Lead=Drivers[D.Leader];
        const double Space=D.Gap+(D.Lag-Lead.Lag)*D.Nominal;
        MinimumSpacing=FMath::Min(MinimumSpacing,Space);
        double Want=D.Nominal;
        const bool bCycle=D.Left<60.;
        const double Comfort=bCycle?193.:D.Front>380?259.:334.;
        const double Queue=bCycle?108.:239.;
        const double Free=FMath::Max(0.,Space-Queue);
        const double Efficient=FMath::Sqrt(Lead.Velocity*Lead.Velocity+2.*Comfort*Free);
        Want=FMath::Min3(Want,Efficient,FMath::Max(0.,Lead.Velocity+(Free-.94*D.Velocity)*1.18));
        if(Want<D.Nominal*.88)FollowingEvents++;
        const auto& T=Tracks[D.Root];
        const auto& C=T.GetLocation();
        const FVector Horizon=T.GetUnitAxis(EAxis::Y).GetSafeNormal2D();
        const FVector Cross(-Horizon.Y,Horizon.X,0);
        bool bYield=false;
        double SafeStep=FMath::Max(0.,Space-69.);
        auto YieldTo=[&](const FVector& P,const FVector& Velocity,bool bPlayer)
        {
            const FVector To=P-C;
            if(FMath::Abs(To.Z)>171.||To.SizeSquared2D()>2870.*2870.)return;
            const double Front=FVector::DotProduct(To,Horizon)-D.Front;
            const double Lateral=FVector::DotProduct(To,Cross);
            const double Along=FVector::DotProduct(Velocity,Horizon);
            const double Side=FVector::DotProduct(Velocity,Cross);
            const double Separation=FMath::Abs(Lateral)-D.Left;
            if(bPlayer)NearestCar=FMath::Min(NearestCar,FMath::Max3(Separation,Front,-Front-D.Front-D.Rear));
            if(Front<-12.||Front>2140.)return;
            const double Closing=FMath::Max(D.Velocity-Along,120.);
            const double TTC=FMath::Clamp(Front/Closing,0.,1.7);
            const double Future=FMath::Abs(Lateral+Side*TTC)-D.Left;
            const double Gap=Front-((bCycle?97.:157.)+(bPlayer?25.:0.));
            if(Separation>(bPlayer?63.:43.)&&Future>(bPlayer?64.:51.))return;
            if(Future>96.&&Separation>39.&&Gap>91.)return;
            if(Separation<40.)SafeStep=FMath::Min(SafeStep,FMath::Max(0.,Front-39.));
            const double StopSpeed=FMath::Sqrt(2.*Comfort*FMath::Max(0.,Gap));
            const double Goal=FMath::Min(StopSpeed,FMath::Max(0.,Gap*1.64));
            if(Goal<Want){bYield=true;Want=Goal;}
        };
        if(!D.bSilent&&bVisitor)YieldTo(Visitor,VisitorVelocity,true);
        if(!D.bSilent&&FVector::DistSquared2D(Camera,C)<8050.*8050.)
        {
            for(int Index:Crossers)
            {
                const auto& Walker=Tracks[Index];
                if(FVector::DistSquared2D(C,Walker.GetLocation())>2500.*2500.)continue;
                if(!WithinGreen(Walker.GetLocation()))continue;
                YieldTo(Walker.GetLocation(),Walker.GetUnitAxis(EAxis::Y)*129.,false);
            }
        }
        if(bYield&&!D.bYielding)YieldCount++;
        D.bYielding=bYield;
        const double Accel=bCycle?97.:D.Front>380?151.:215.;
        D.Next=FMath::Clamp(Want,D.Velocity-Delta*Comfort*1.82,D.Velocity+Delta*Accel);
        D.Next=FMath::Max(0.,FMath::Min(D.Next,SafeStep/Delta));
        if(D.Next<2.)StoppedTime+=Delta;
    }
    for(auto& D:Drivers)
    {
        D.Velocity=D.Next;
        D.Lag+=Delta*(1.-D.Velocity/D.Nominal);
    }
}
