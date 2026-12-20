#include "ThamesWalker.h"

// An in-process test driver. The first point requests a normal streamed
// arrival. From that point onward use the normal player Walk and Step path.
// Only speed and heading are driven. There is no ground snapping to a spline.
bool AThamesWalker::BeginOnFootTest(const FString& Targets)
{
    if(!bBatch||!Frames.IsEmpty()||bKeyTest||bAutoWalk)return false;
    FParse::Value(FCommandLine::Get(),TEXT("THWait="),TestWait);
    TArray<FString> Points;
    Targets.ParseIntoArray(Points,TEXT("+"),true);
    if(Points.Num()<2||Points.Num()>160)return false;
    for(const auto& P:Points)
    {
        TArray<FString> V;P.ParseIntoArray(V,TEXT(":"),false);
        if(V.Num()!=3)return false;
        FVector U;
        for(int j=0;j<3;++j)
        {
            if(!LexTryParseString(U[j],*V[j])||!FMath::IsFinite(U[j])||FMath::Abs(U[j])>(Kensington&&j==1&&U[j]<0?5300.:2500.))return false;
        }
        FootTargets.Add(U*100.);
    }
    bFlying=bTour=bCamera=bStop=false;
    Look=(FootTargets[1]-FootTargets[0]).GetSafeNormal2D().Rotation();
    Look.Pitch=-3.1;GoalFov=Fov=76.f;LensShift=FVector2D::ZeroVector;
    FootTarget=1;Preload(FootTargets[0],true);
    return true;
}
void AThamesWalker::InspectStep(const FVector& Old)
{
    const double Z=Feet.Z-Old.Z;
    FootRise+=FMath::Max(0.,Z);FootDrop+=FMath::Max(0.,-Z);
    if(Z>7.7)StepsUp++;
    if(Z<-7.7)StepsDown++;
    if(Travelled>=NextFootSample)
    {
        NextFootSample=Travelled+128.;
        double Near=DBL_MAX;
        for(const auto& Path:Survey.Routes)
        {
            double Distance;Path.Nearest(Feet,&Distance);
            Near=FMath::Min(Distance,Near);
        }
        FurthestOffRoute=FMath::Max(FurthestOffRoute,Near);
        FVector Below;
        if(!Floor(Feet,Below)||FMath::Abs(Feet.Z-Below.Z)>28.04||!CanStand(Feet))
        {
            UE_LOG(LogTemp,Error,TEXT("THAMES_FOOT lost safe contact at %s"),*Feet.ToString());
            GroundMiss++;
        }
    }
}
void AThamesWalker::SteerOnFootTest(float Delta)
{
    if(bTour||bFlying||GroundMiss||!FootTargets.IsValidIndex(FootTarget)){FinishTest(false);return;}
    if(TestAge<TestResume){Speed=FVector::ZeroVector;return;}
    FVector Target=FootTargets[FootTarget];
    double Range=FVector::Dist2D(Feet,Target);
    if(Range<8.9)
    {
        const bool HeightMatches=FMath::Abs(Feet.Z-Target.Z)<31.;
        UE_LOG(LogTemp,Display,TEXT("THAMES_FOOT point %d of %d, %s diff_z=%.1f"),FootTarget+1,FootTargets.Num(),*Feet.ToString(),Feet.Z-Target.Z);
        if(!HeightMatches){FinishTest(false);return;}
        if(++FootTarget>=FootTargets.Num())
        {
            bFootArrived=!bCheckEnd;
            Speed=FVector::ZeroVector;FinishTest(!bCheckEnd);return;
        }
        Target=FootTargets[FootTarget];
        Range=FVector::Dist2D(Feet,Target);FootStall=0;
        if(TestWait>0&&FootTarget==2)
        {
            TestResume=TestAge+TestWait;Speed=FVector::ZeroVector;
            UE_LOG(LogTemp,Display,TEXT("THAMES_FOOT waiting for %.1fs at %s"),TestWait,*Feet.ToString());
            return;
        }
    }
    const FVector Direction=(Target-Feet).GetSafeNormal2D();
    Look.Yaw=FMath::FixedTurn(Look.Yaw,Direction.Rotation().Yaw,Delta*168.);
    Look.Pitch=FMath::FInterpTo(float(Look.Pitch),-2.4f,Delta,5.8f);
    Speed=Direction*FMath::Min(PathSpeed,Range/FMath::Max(double(Delta),.002));
    if(LatchedSpeed<6.5)FootStall+=Delta;
    else FootStall=0;
    if(FootStall>(bCheckEnd?1.2:5.))
    {
        bFootArrived=bCheckEnd&&FootTarget==FootTargets.Num()-1&&Blocked>10&&Travelled>65&&Range>34.;
        UE_LOG(LogTemp,Display,TEXT("THAMES_FOOT obstruction reached=%d remaining=%.2f cm hits=%d"),FootTarget,Range,Blocked);
        Speed=FVector::ZeroVector;FinishTest(bFootArrived);
    }
}
