// City 87. Local player only. Anchors have no actors, collision, timers or streaming handles.
#include "ThamesWalker.h"
#include "Engine/World.h"
#include "ThamesMetro.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

namespace ThamesTraveller
{
    struct FSeat
    {
        double X,Y,Z,Yaw,Height;
        FVector At() const {return FVector(X,Y,Z);}
        FVector Forward() const {return FRotator(0,Yaw,0).Vector();}
    };
    constexpr FSeat Benches[]={
        #include "ThamesTravellerSeats.inl"
        #include "ThamesWharf96.inl"
        #include "ThamesPlaces97.inl"
        #include "ThamesPlaces98.inl"
        #include "ThamesPlaces99.inl"
        #include "ThamesPlaces101.inl"
        #include "ThamesPlaces103.inl"
    };
    constexpr int32 StreetSeatCount99=THAMES_EXTRA_PLACES99;
    #undef THAMES_EXTRA_PLACES99
    constexpr int32 StreetSeatCount101=THAMES_EXTRA_PLACES101;
    #undef THAMES_EXTRA_PLACES101
    constexpr int32 StreetSeatCount103=THAMES_EXTRA_PLACES103;
    #undef THAMES_EXTRA_PLACES103
}

int32 AThamesWalker::FindBench() const
{
    if(bFlying||bInAir||bTour||bCamera||bWaiting||bAtlas||bHelp||UI.bTitle||
       Riding()||RidingMetro()||Resting()||!Life.TravellerReady())return INDEX_NONE;
    // Cheap squared-distance reject. Only evaluate orientation at the current bench.
    int32 Choice=INDEX_NONE;
    double Best=181.*181.;
    const FVector View=FRotator(0,Look.Yaw,0).Vector();
    const int32 Total=int32(UE_ARRAY_COUNT(ThamesTraveller::Benches))-(bStreetSeats99?0:ThamesTraveller::StreetSeatCount99)
        -(bStreetSeats101?0:ThamesTraveller::StreetSeatCount101)
        -(bStreetSeats103?0:ThamesTraveller::StreetSeatCount103);
    for(int32 i=0;i<Total;++i)
    {
        const auto& B=ThamesTraveller::Benches[i];
        const FVector Relative=Feet-B.At();
        const double Sq=Relative.SizeSquared2D();
        if(Sq>=Best||FMath::Abs(Relative.Z)>32.)continue;
        const FVector Front=B.Forward();
        const double Depth=Relative|Front;
        if(Depth<26.||Depth>162.||FMath::Abs(Relative.X*Front.Y-Relative.Y*Front.X)>101.)continue;
        if((View|Relative.GetSafeNormal2D())>-.24&&Depth>78.)continue;
        Best=Sq;Choice=i;
    }
    return Choice;
}

bool AThamesWalker::SeatApproach(int32 At,const FVector& From) const
{
    const auto& B=ThamesTraveller::Benches[At];
    const FVector Front=B.Forward();
    const FVector Pos=B.At()+Front*13.5;
    FVector Ground;
    FHitResult Hit;
    if(!Floor(From,Ground)||FMath::Abs(Ground.Z-From.Z)>16.||!CanStand(Ground))return false;
    // Existing park collision is deliberately a solid block to a height of 81.15 cm.
    // Trace the low approach up to its leading edge, then check over it at chest and head height.
    const FVector Rim=B.At()+Front*43.;
    return !Ray(From+FVector(0,0,63),Rim+FVector(0,0,63),Hit)&&
           !Ray(From+FVector(0,0,114),Pos+FVector(0,0,114),Hit)&&
           !Ray(Pos+FVector(0,0,106),Pos+FVector(0,0,161),Hit);
}

bool AThamesWalker::SitOnBench()
{
    const int32 At=FindBench();
    if(At==INDEX_NONE)return false;
    const auto& B=ThamesTraveller::Benches[At];
    const FVector Front=B.Forward();
    const FVector Pos=B.At()+Front*13.5;
    // Physical feet stay at their already validated standing point.
    if(!SeatApproach(At,Feet))
    {
        Notify(TEXT("请从长椅正面靠近"),1.4f);return true;
    }
    BenchIndex=At;
    SeatBase=Pos+FVector(0,0,B.Height-45.);
    SeatYaw=float(B.Yaw);
    Speed=TravelDirection=FVector::ZeroVector;LatchedSpeed=0.;
    LandingDip=0.;ApproachYaw=AvatarYaw;SeatLookStart=Look;
    AvatarYaw=SeatYaw;
    GoalFov=WalkLens();LensShift=FVector2D::ZeroVector;
    IntroTime=HintTime=0;
    bUmbrellaOpen=false;
    return true;
}
void AThamesWalker::LeaveBench(bool bCut)
{
    if(Resting())
    {
        BenchIndex=INDEX_NONE;
        Speed=FVector::ZeroVector;LatchedSpeed=0;
        AvatarYaw=Options.bThird?SeatYaw:float(Look.Yaw);GoalFov=WalkLens();ShelterIn=0.f;
    }
    if(bCut)RestWeight=0.f;
}

// Isolated local QA. Exercise exactly the same geometry test, never force a live player into a seat.
void AThamesWalker::AuditBench(int32 At,bool bStream)
{
    if(!bRehearsal||!bBatch||At<0||At>=int32(UE_ARRAY_COUNT(ThamesTraveller::Benches)))return;
    const auto& B=ThamesTraveller::Benches[At];
    const FVector F=B.Forward(),Side(-F.Y,F.X,0);
    if(bStream)
    {
        bFlying=true;bCamera=bTour=false;
        Look=FRotator(-12.,B.Yaw+180.,0);
        Preload(B.At()+F*150.,false);
        return;
    }
    FVector Good=FVector::ZeroVector;
    int32 Count=0;
    for(const double Shift:{0.,-43.,43.})for(const double Depth:{115.,82.,61.,144.})
    {
        FVector P;
        if(Floor(B.At()+F*Depth+Side*Shift+FVector(0,0,3),P)&&FMath::Abs(P.Z-B.Z)<32.&&SeatApproach(At,P))
        {
            if(!Count)Good=P;
            ++Count;
        }
    }
    const FString Sample=FString::Printf(TEXT("%d,%d,%.2f,%.2f,%.2f,%.3f\n"),At,Count,Good.X,Good.Y,Good.Z,B.Yaw+180.);
    if(!FFileHelper::SaveStringToFile(Sample,*(RecordPath/TEXT("benchcheck.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
        &IFileManager::Get(),FILEWRITE_Append))FinishTest(false);
}

bool AThamesWalker::WantsUmbrella() const
{
    return UmbrellaWeather==Options.Weather?bUmbrellaWanted:Options.Weather==5;
}
void AThamesWalker::ToggleUmbrella()
{
    if(Cycling()){Notify(TEXT("请先按 B 下车"));return;}
    if(Resting()){Notify(TEXT("先起身，再撑伞"),1.f);return;}
    if(bWaiting||bFlying||bTour||Riding()||RidingMetro())return;
    bUmbrellaWanted=!WantsUmbrella();UmbrellaWeather=Options.Weather;
    ShelterIn=0.f;
    UpdateUmbrella(0.f);
    Notify(!bUmbrellaWanted?TEXT("已收伞"):bShelter?TEXT("走到开阔处自动撑伞"):TEXT("已撑伞    ·    Y  收伞"),1.45f);
}

void AThamesWalker::UpdateUmbrella(float Delta)
{
    if(UmbrellaWeather!=Options.Weather)UmbrellaWeather=INDEX_NONE;
    if((bInAir&&bDeck100)||Interior96()||Cycling()||!WantsUmbrella()||!Life.TravellerReady()||bWaiting||bTour||bCamera||bFlying||Riding()||
       RidingMetro()||Resting()||RestWeight>.05f||UI.bTitle)
    {
        bUmbrellaOpen=false;ShelterIn=0;return;
    }
    // 8 Hz moving, 3 Hz stationary. No ray or shop scans at all with the umbrella stowed.
    if((ShelterIn-=Delta)<=0.f)
    {
        ShelterIn=LatchedSpeed>5?.12f:.31f;
        const FVector Probe=Feet+Speed.GetClampedToMaxSize(540.)*.085;
        const FVector Overhead=Probe+FVector(0,0,209);
        FHitResult Hit;
        bShelter=Ray(Probe+FVector(0,0,152),Overhead+FVector(0,0,344),Hit);
        if(!bShelter)
        {
            bShelter=GetWorld()->SweepSingleByChannel(Hit,Overhead,Overhead+FVector(0,0,2),
                FQuat::Identity,ECC_Visibility,FCollisionShape::MakeBox(FVector(61,61,15)),
                FCollisionQueryParams(SCENE_QUERY_STAT(Thames_RainClearance),true,this));
        }
        if(!bShelter)
        {
            for(const auto& Shop:Life.Shops)
            {
                if(FVector::DistSquared(Shop.Threshold.GetLocation(),Probe)>FMath::Square(Shop.Depth+560.))continue;
                const FVector Local=Shop.Threshold.InverseTransformPosition(Probe);
                if(Local.X>=-48.&&Local.X<Shop.Depth+32.&&FMath::Abs(Local.Y)<Shop.Width*.5+158.&&
                   FMath::Abs(Local.Z)<95.){bShelter=true;break;}
            }
        }
    }
    bUmbrellaOpen=!bShelter;
}

void AThamesWalker::TravellerView(float Delta,bool bThird,float Arm)
{
    using EPose=FThamesLife::ETravellerLook;
    if(Cycling()&&(bFlying||bTour||bCamera||Riding()||RidingMetro()||Resting()))ParkCycle();
    UpdateUmbrella(Delta);
    const bool Hand=bUmbrellaOpen&&!bThird;
    Life.TravellerLook=Hand?EPose::FirstPerson:Resting()?EPose::Rest:bUmbrellaOpen?EPose::Umbrella:EPose::Walk;
    FVector Origin=FMath::Lerp(Feet,SeatBase,double(SeatApproachBlend));
    float Facing=AvatarYaw;
    if(RestWeight>0.f)
    {
        const float From=Resting()?ApproachYaw:AvatarYaw;
        const float Turn=FMath::SmoothStep(0.f,.52f,RestWeight);
        Facing=From+FMath::FindDeltaAngleDegrees(From,SeatYaw)*Turn;
    }
    Life.bMirror96=Stay96.Mirror();
    if(Stay96.Mirror())
    {
        Origin=ThamesStay96::Room(1.741,3.213);
        Facing=float(ThamesStay96::Studio.Yaw+89.+Stay96.Orbit);
    }
    Life.bHands102=!bThird;
    Life.Rain102=bUmbrellaOpen;
    Life.Rig.Supporter=this;
    Life.Rig.SoleSource107=0;
    Life.Rig.bMeasureFeet=!bInAir&&!bFlying&&!Riding()&&!RidingMetro()&&!bTour&&!bCamera&&!bWaiting&&!Resting()&&!UI.bTitle;
    Life.Rig.LookAngle=FMath::FindDeltaAngleDegrees(Facing,float(Look.Yaw));
    Life.Rig.TiltHead=FMath::Clamp(float(Look.Pitch)*.39f,-18.f,21.f);
    // Camera yaw reaches the neck; never reorient the full body for the owner view.
    const bool bVisible=!UI.bTitle&&!bWaiting&&(!bCamera&&!bTour&&!RidingMetro()&&(!bThird||Arm>(bUmbrellaOpen?90.f:46.f)));
    const float PoseSpeed=bFlying||(bInAir&&bDeck100)||bAtlas||bHelp||bStop||Resting()||UI.bTitle?0.f:LatchedSpeed;
    if(Transit198Pose(Delta,bThird,bVisible,Origin,Facing,PoseSpeed))return;
    if(Cycling())Life.Rig.Bike.Draw(this,Feet,bThird,!bWaiting&&!UI.bTitle&&(!bThird||bVisible));
    Life.AnimateAvatar(Origin,Facing,PoseSpeed,Delta,bVisible);
}
