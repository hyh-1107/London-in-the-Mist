#include "ThamesWalker.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"

// Traveller coordinates use centimetres in the same moving frame as the rendered hull.
AThamesWalker::EVisit AThamesWalker::NearbyRide() const
{
    if(bFlying||bWaiting||bTour||bCamera||bInAir||Riding())return EVisit::Shore;
    if(Life.Lift.Nearest(Feet,Look.Vector())!=INDEX_NONE)return EVisit::Lift;
    if(Life.bAlongside&&!Life.bSailing)
    {
        const FVector D=Life.LaunchOrigin.InverseTransformPosition(Feet);
        if(D.Y>438.&&D.Y<945.&&FMath::Abs(D.X-860.)<199.&&FMath::Abs(D.Z-266.)<49.)return EVisit::Launch;
    }
    if(!Life.Pods.IsEmpty())
    {
        const FVector D=Feet-Life.EyeCentre;
        const double East=D|Life.EyeAxis;
        const double Across=D|FVector::CrossProduct(Life.EyeAxis,FVector::UpVector);
        if(East>353.&&East<1009.&&FMath::Abs(Across)<938.&&FMath::Abs(Feet.Z-708.4)<42.)return EVisit::Eye;
    }
    return EVisit::Shore;
}
FString AThamesWalker::RidePrompt() const
{
    if(Life.bFrozen)return TEXT("F9    恢复城市时间");
    if(!Riding())
    {
        if(NearbyRide()==EVisit::Lift)return Life.Lift.Nearest(Feet,Look.Vector())>=4 ? TEXT("E    乘升降机    ·    河岸 / 金禧桥") : TEXT("E    乘升降机    ·    河岸 / 音乐厅 / 金禧桥");
        if(NearbyRide()==EVisit::Eye)return TEXT("E    登上伦敦眼");
        return TEXT("E    登上游船     ·     伦敦眼码头");
    }
    if(AboardMode==EVisit::Lift)return Life.Lift.Prompt();
    if(AboardMode==EVisit::Eye)
    {
        const double Height=FMath::Max(0.,(Feet.Z-122.)*.01);
        return FString::Printf(TEXT("伦敦眼   %.0f 米     %d×    空格  调速    E  返回站台"),Height,FMath::RoundToInt(Life.WheelRate));
    }
    if(!Life.bSailing)
        return Life.bArrived?TEXT("游船已靠岸     E  下船"):TEXT("上层甲板    E  短线    Shift + E  七桥巡游    B  下船");
    if(Life.UnderWay<=0.)return TEXT("正在解缆     ·     即将离岸");
    if(Life.UnderWay>=Life.CourseLength)return TEXT("正在靠岸     ·     等候登船板落下");
    return FString::Printf(TEXT("泰晤士河   %.0f%%    %d×    空格  调速    B  返回码头"),
        Life.UnderWay/Life.CourseLength*100.,FMath::RoundToInt(Life.SeaRate));
}

void AThamesWalker::VisitStop(bool bWheel)
{
    Leave(false);
    bTour=bStop=bFlying=bCamera=false;IntroTime=0;
    LensShift=FVector2D::ZeroVector;
    Fov=GoalFov=76.;Speed=FVector::ZeroVector;
    if(bWheel)
    {
        Look=(-Life.EyeAxis).Rotation();Look.Pitch=-4.;
        Preload(FVector(-5749.648,11080.727,708.3),true);
    }
    else
    {
        if(!Life.bAlongside)
        {
            // Keep the public landing accessible even in a build without a launch.
            Look=FRotator(-6.,-84.018,0.);
            Preload(FVector(-5094.69,4850.446,266.),true);
            return;
        }
        if(Life.bSailing)Life.FinishCrossing();
        const FVector Right=Life.LaunchOrigin.GetUnitAxis(EAxis::Y);
        Look=(-Right).Rotation();Look.Pitch=-6.;
        Preload(Life.LaunchOrigin.TransformPosition(FVector(859.9,670.,266.)),true);
    }
}
FVector AThamesWalker::CabinCentre() const
{
    return Cabin+Life.SeatOffset(Cabin);
}
void AThamesWalker::Board(EVisit Choice)
{
    if(Choice==EVisit::Shore||Riding())return;
    if(Choice==EVisit::Launch&&!Life.bAlongside)return;
    if(Choice==EVisit::Eye&&Life.Pods.IsEmpty())return;
    PierReturn=Feet;PierLook=Look;
    AboardMode=Choice;RideRate=0;
    StopJump();
    LatchedSpeed=0;Speed=TravelDirection=FVector::ZeroVector;
    bTour=bStop=bCamera=bFlying=false;
    LensShift=FVector2D::ZeroVector;
    IntroTime=HintTime=0.f;
    if(Choice==EVisit::Launch)
    {
        Life.bArrived=false;Life.SeaRate=1.;
        DeckPoint=FVector(-1237.,-132.,420.20);
        BowYaw=Life.Launch.Rotator().Yaw;
        Feet=Life.Deck.TransformPosition(DeckPoint);
        // Open towards the river and the occupied deck, clear of the aft raft canister.
        Look=FRotator(-5.,BowYaw+17.5,0.);
        Fov=GoalFov=77.f;
    }
    else
    {
        double Best=DBL_MAX;
        for(const FVector& Pivot:Life.Pods)
        {
            const FVector P=Pivot+Life.SeatOffset(Pivot);
            const double Test=FVector::DistSquared(Feet,P+Life.EyeAxis*416.-FVector(0.,0.,105.));
            if(Test<Best){Cabin=Pivot;Best=Test;}
        }
        Revolved=0.;Life.WheelRate=1.;
        // Window end of the car, clear of the full length of the central oak bench.
        DeckPoint=FVector(-262.,-22.,-109.25);
        Feet=CabinCentre()+FQuat(Life.EyeAxis.Rotation()).RotateVector(DeckPoint);
        Look=(-Life.EyeAxis).Rotation();Look.Pitch=-4.;
        Fov=GoalFov=83.f;
    }
    AvatarYaw=Look.Yaw;bFirst=true;FollowArm=140.f;
    FadeTime=.42f;
    SetActorLocation(Feet,false,nullptr,ETeleportType::TeleportPhysics);
    if(auto* PC=Cast<APlayerController>(Controller))if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    UE_LOG(LogTemp,Display,TEXT("THAMES_BOARD %d platform=%s entry=%s"),int32(AboardMode),*PierReturn.ToString(),*Feet.ToString());
}

void AThamesWalker::Leave(bool bBack)
{
    if(!Riding())return;
    if(AboardMode==EVisit::Lift)Life.Lift.Clear();
    if(AboardMode==EVisit::Eye)Life.WheelRate=1.;
    if(AboardMode==EVisit::Launch)
    {
        if(bBack&&Life.bSailing)Life.FinishCrossing();
        Life.SeaRate=1.;
    }
    UE_LOG(LogTemp,Display,TEXT("THAMES_ASHORE %d return=%d on=%s"),int32(AboardMode),bBack,*Feet.ToString());
    AboardMode=EVisit::Shore;
    RideRate=0;LatchedSpeed=0.;Speed=TravelDirection=FVector::ZeroVector;
    if(!bBack)return;
    Look=PierLook;Fov=GoalFov=76.f;
    Preload(PierReturn,true);
    Notify(TEXT("已回到步道"));
}
void AThamesWalker::RideSpeed()
{
    if(AboardMode==EVisit::Lift||Life.bFrozen||(AboardMode==EVisit::Launch&&!Life.bSailing))return;
    const bool Seven=AboardMode==EVisit::Launch&&Life.bSevenSpans103;
    RideRate=(RideRate+1)%(Seven?5:3);
    if(AboardMode==EVisit::Eye)Life.WheelRate=RideRate==0?1.:(RideRate==1?12.:30.);
    else Life.SeaRate=double(1<<RideRate);
}

void AThamesWalker::RideStep(float Delta)
{
    if(AboardMode==EVisit::Lift){LiftStep(Delta);return;}
    const bool OnWater=AboardMode==EVisit::Launch;
    if(bAtlas||bHelp||LensDial>=0)Speed=FVector::ZeroVector;
    if(!OnWater&&!Life.bFrozen)
    {
        Revolved+=double(Delta)*Life.WheelRate;
        if(Revolved>=Life.WheelPeriod){Leave(true);return;}
    }
    const FTransform Platform=OnWater?Life.Deck:FTransform(Life.EyeAxis.Rotation(),CabinCentre());
    if(OnWater)
    {
        const double Heading=Life.Launch.Rotator().Yaw;
        const double Turn=FMath::FindDeltaAngleDegrees(BowYaw,Heading);
        Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+Turn);
        AvatarYaw=FRotator::NormalizeAxis(AvatarYaw+Turn);
        Speed=FQuat(FVector::UpVector,FMath::DegreesToRadians(Turn)).RotateVector(Speed);
        BowYaw=Heading;
        if(!Life.bSailing)RideRate=0;
    }
    const FVector Prev=DeckPoint;
    const FVector Request=Platform.InverseTransformVectorNoScale(Speed*Delta);
    // The vessel has a central aisle and an open stern viewing area. The cockpit,
    // steps, equipment, passenger rows, cabin bench and curved window are solid.
    const auto Inside=[OnWater](const FVector& Q)
    {
        const double AX=FMath::Abs(Q.X),AY=FMath::Abs(Q.Y);
        if(OnWater)
        {
            if(Q.X<-1341.||Q.X>355.)return false;
            if(Q.X<-1146.)return AY<365.;
            return AY<32.;
        }
        if(AX<225.&&AY<68.)return false;
        const double Tip=FMath::Max(0.,AX-135.);
        return AX<315. && AY<132. && FMath::Square(Tip/239.)+FMath::Square(AY/149.)<.98;
    };
    const int32 Count=FMath::Max(1,FMath::CeilToInt(Request.Size2D()/4.));
    for(int32 i=0;i<Count;++i)
    {
        const FVector Dx(Request.X/Count,0.,0.),Dy(0.,Request.Y/Count,0.);
        if(Inside(DeckPoint+Dx))DeckPoint+=Dx;
        if(Inside(DeckPoint+Dy))DeckPoint+=Dy;
    }
    const FVector Step=Platform.TransformVectorNoScale(DeckPoint-Prev);
    LatchedSpeed=Step.Size2D()/FMath::Max(.001f,Delta);
    Travelled+=Step.Size2D();
    if(LatchedSpeed>1.)
    {
        TravelDirection=Step.GetSafeNormal2D();
        AvatarYaw=FMath::FixedTurn(AvatarYaw,TravelDirection.Rotation().Yaw,Delta*680.f);
    }
    else TravelDirection=OnWater?Life.Launch.GetUnitAxis(EAxis::X):Look.Vector().GetSafeNormal2D();
    Feet=Platform.TransformPosition(DeckPoint);
    SetActorLocation(Feet,false);
}
float AThamesWalker::RideArm(const FVector& Target,const FVector& Line,float Reach) const
{
    const bool OnWater=AboardMode==EVisit::Launch;
    const FTransform Platform=OnWater?Life.Deck:FTransform(Life.EyeAxis.Rotation(),CabinCentre());
    const FVector O=Platform.InverseTransformPosition(Target);
    const FVector D=Platform.InverseTransformVectorNoScale(Line);
    float R=FMath::Min(Reach,OnWater?261.f:212.f);
    for(float s=10.f;s<R;s+=4.f)
    {
        const FVector P=O+s*D;
        if(OnWater)
        {
            if(P.Z<538.||(P.X>368.&&FMath::Abs(P.Y)<252.&&P.Z<655.))return FMath::Max(6.f,s-5.f);
        }
        else
        {
            const double End=FMath::Max(0.,FMath::Abs(P.X)-135.);
            if(P.Z<-46.||FMath::Square(End/268.)+FMath::Square(P.Y/171.)+FMath::Square(P.Z/174.)>.993)
                return FMath::Max(6.f,s-5.f);
        }
    }
    return R;
}
