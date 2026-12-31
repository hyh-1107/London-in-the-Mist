#include "ThamesWalker.h"
#include "ThamesEvents96.h"
#include "ThamesBanks.h"
#include "Engine/World.h"
#include "CollisionShape.h"
#include "Components/PrimitiveComponent.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

void AThamesWalker::LeaveLedge(const FVector& Delta)
{
    ReleaseCarrier100();
    LaunchPoint=LastGood=Feet;LastGoodView=Look;
    Feet+=Delta;
    AirAge=Lift=ArcTop=LandingDip=0.;
    bInAir=true;
    ++Hops;
}

void AThamesWalker::StopJump(bool Resolved)
{
    // F, map travel and other deliberate exits cancel an unfinished jump.
    if(bInAir&&!Resolved&&Hops>0)--Hops;
    auto& Bike=Life.Rig.Bike;
    if(Ride96.Fx.Soaring){
        THAMES_EVENT96(Display,TEXT("R99 glide_end route=%d valid=%d dt=%.3f max=%.2f arc=%.1f grounded=%.2f"),Ride96.Course+1,int(Resolved&&Bike.Speed>0.),double(AirAge),double(ArcTop)*.01,(Ride96.Arc-Ride96.Fx.LaunchSpan)*.01,Feet.Z);
        Ride96.Fx.Soaring=false;Bike.FoilTime99=0.;
        if(Resolved&&Bike.Speed>0.&&Ride96.InMotion()){
            Ride96.Fx.Push=FMath::Max(.82,Ride96.Fx.Push);
            Ride96.Fx.Pulse=.6;
        }
    }
    if(Resolved&&Bike.Complete&&Bike.Speed>305.&&Bike.Trick99&&AirAge>.68){
        ++Bike.TricksLanded102;
        Bike.Chain99=FMath::Min(3,Bike.Chain99>0&&Bike.LastTrick99!=Bike.Trick99?Bike.Chain99+1:1);
        Bike.LastTrick99=Bike.Trick99;Bike.ChainTime99=6.;
        if(Ride96.InMotion())++Ride96.Fx.Tricks99;
        Bike.Flash=Bike.Reward99=(1.04+Bike.Chain99*.42)*(Ride96.InMotion()&&Ride96.Fx.Combo99>0.?2.:1.);
        if(Ride96.InMotion())Ride96.Fx.Pulse=.68;
        Notify(FString::Printf(TEXT("%s   ×%d    /    落地加速 %.1f 秒"),Bike.TrickName99(),Bike.Chain99,Bike.Reward99),1.26f);
        THAMES_EVENT96(Display,TEXT("R99 trick=%d chain=%d reward=%.2f"),Bike.LastTrick99,Bike.Chain99,Bike.Reward99);
    }
    Bike.Trick99=0;Bike.Stunt99=0.;
    Bike.AirTrim102=Bike.TrickStart99=0.;Bike.Complete=false;
    bInAir=false;
    AirAge=Lift=LandingDip=0;
}

void AThamesWalker::RequestHop()
{
    if(bInAir||bWaiting||bFlying||bTour||bCamera||bHelp||bAtlas||LensDial>=0||Ride96.Holding106())return;
    if(Ride96.InMotion()&&(Ride96.Fx.OnDeck||Ride96.Fx.OnPier))return;
    FVector Ground;
    Ground=Feet;
    const bool Launched106=Cycling()&&ContactDeck106(Feet,Ground.Z);
    if(!Launched106&&(!Floor(Feet,Ground)||FMath::Abs(Feet.Z-Ground.Z)>5.||!CanStand(Ground))){
        if(!Cycling())return;
        // At the join between a tread and a riser, a tall step-up trace can
        // select the next tread. Recover the local tyre contact instead.
        FHitResult Support;
        if(!Ray(Feet+FVector(0,0,4.5),Feet-FVector(0,0,7.),Support)
           ||FMath::Abs(Support.ImpactNormal.Z)<.59||!CanStand(Support.ImpactPoint))return;
        Ground=Support.ImpactPoint;
    }
    // All in centimetres. A 56 cm standing jump takes 0.676 s on level ground.
    ReleaseCarrier100();
    Feet=LaunchPoint=LastGood=Ground;
    LastGoodView=Look;
    AirAge=ArcTop=LandingDip=0;
    bInAir=true;
    Lift=Cycling()?435.:331.5;
    if(Launched106){
        const auto H=Ride96.Contact106(Life,Feet,Ride96.Arc,Ride96.Fx.Ways);
        Lift+=FMath::Clamp(H.Grade*(Speed|H.Tangent)+H.Bank*(Speed|H.Side),-295.,675.);
    }
    if(Cycling()){auto& B=Life.Rig.Bike;B.Flash=B.Wheelie99=B.Reverse99=B.StopHold99=0.;}
    ++Hops;
}

void AThamesWalker::JumpMotion(float Delta)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_Jump);
    const bool Wing99=Cycling()&&Ride96.InMotion()&&Ride96.Fx.Soaring;
    const double G=Wing99?438.:981.;
    const int Steps=FMath::Clamp(FMath::CeilToInt(Delta*120.f),1,32);
    const double Dt=double(Delta)/Steps;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(Thames_Arc),true,this);
    const FCollisionShape Shape=FCollisionShape::MakeCapsule(15.3f,90.3f);
    auto Sweep=[&](const FVector& D,FHitResult& H)->bool
    {
        const FVector O=Feet+FVector(0,0,91.05);
        if(!GetWorld()->SweepSingleByChannel(H,O,O+D,FQuat::Identity,ECC_Visibility,Shape,Params))return false;
        return !H.bStartPenetrating||FVector::DotProduct(H.Normal,D)<-.0001;
    };
    auto Recover=[&]()
    {
        // A streamed-out landing or a jump into the river must never become a save point.
        if(Cycling()&&Ride96.InMotion()){
            THAMES_EVENT96(Display,TEXT("R99 return_jump route=%d at=%.2f dt=%.3f drop=%.2f"),Ride96.Course+1,Ride96.Arc*.01,double(AirAge),LaunchPoint.Z-Feet.Z);
        }
        Feet=LaunchPoint;
        Speed=FVector::ZeroVector;
        CurrentEye=Feet.Z+EyeHeight;
        if(Cycling()){Life.Rig.Bike.Complete=false;Life.Rig.Bike.Speed=0.;}
        StopJump(true);
        ++Recoveries;
    };
    // A tyre may already overlap the rounded edge of the next walkable tread when
    // lift begins. Carry the whole horizontal interval for ONE vertical step, then
    // sweep it together with the next interval. No teleport, snap-up or discarded wall.
    FVector AwaitingClearance102=FVector::ZeroVector;
    for(int i=0;i<Steps && bInAir;++i)
    {
        const double Dz=(Lift-.5*G*Dt)*Dt;
        Lift=FMath::Max(-4300.,Lift-G*Dt);
        AirAge+=Dt;
        FHitResult H;
        if(Dz>0)
        {
            // Crown and shoulders. An early hit consumes the remaining upward speed.
            double Rise=Dz;
            FHitResult Roof;
            const FVector Head=Feet+FVector(0,0,EyeHeight+16.3);
            if(Ray(Head,Head+FVector(0,0,Dz+2.3),Roof))Rise=FMath::Clamp(double(Roof.Distance)-2.35,0.,Dz);
            if(Sweep(FVector(0,0,Dz),H))Rise=FMath::Min(Rise,FMath::Max(0.,double(H.Distance)-.08));
            if(Rise<Dz){Lift=0;++Bonks;}
            Feet.Z+=Rise;
            ArcTop=FMath::Max(ArcTop,Feet.Z-LaunchPoint.Z);
        }
        const bool SecondSweep102=!AwaitingClearance102.IsNearlyZero();
        FVector D=Speed.GetSafeNormal2D()*Speed.Size2D()*Dt+AwaitingClearance102;
        if(Cycling()&&Ride96.InMotion())D=RailMove106(D,Dt);
        AwaitingClearance102=FVector::ZeroVector;
        if(D.SizeSquared()>.000001)
        {
            if(Sweep(D,H))
            {
                if(!SecondSweep102&&Cycling()&&i+1<Steps&&Dz>0.&&Lift>0.&&AirAge<.045&&H.ImpactNormal.Z>=.86&&
                   !H.bStartPenetrating&&H.ImpactPoint.Z>=Feet.Z-.1&&H.ImpactPoint.Z<=Feet.Z+4.0)
                {
                    const double NextRise=double(Lift-.5*G*Dt)*Dt;
                    FHitResult Ceiling102;
                    if(NextRise>.2&&!Sweep(FVector(0,0,NextRise),Ceiling102)){
                        AwaitingClearance102=D;
                        if(bBatch&&FParse::Param(FCommandLine::Get(),TEXT("THWheelAudit")))
                            THAMES_EVENT96(Display,TEXT("SILL102 wait frame=%llu t=%.4f cm=%.4f dz=%.4f"),static_cast<unsigned long long>(GFrameCounter),double(CueAge),D.Size2D(),H.ImpactPoint.Z-Feet.Z);
                        continue;
                    }
                }
                if(bBatch&&FParse::Param(FCommandLine::Get(),TEXT("THWheelAudit"))){
                    THAMES_EVENT96(Display,TEXT("IMPACT102 jump t=%.5f frame=%llu part=%d/%d xyz=%.3f,%.3f,%.3f dest=%.3f,%.3f hit=%.3f,%.3f,%.3f nh=%.5f,%.5f,%.5f start=%d actor=%s component=%s"),double(CueAge),static_cast<unsigned long long>(GFrameCounter),i,Steps,Feet.X,Feet.Y,Feet.Z,D.X,D.Y,H.ImpactPoint.X,H.ImpactPoint.Y,H.ImpactPoint.Z,H.ImpactNormal.X,H.ImpactNormal.Y,H.ImpactNormal.Z,int(H.bStartPenetrating),*GetNameSafe(H.GetActor()),*GetNameSafe(H.GetComponent()));
                }
                D=FVector::VectorPlaneProject(D,H.Normal.GetSafeNormal2D());
                if(Sweep(D,H))D=FVector::ZeroVector;
                ++Blocked;
            }
            else if(SecondSweep102&&bBatch&&FParse::Param(FCommandLine::Get(),TEXT("THWheelAudit")))
                THAMES_EVENT96(Display,TEXT("SILL102 clear frame=%llu cm=%.4f"),static_cast<unsigned long long>(GFrameCounter),D.Size2D());
            if(UI.bReach)D=ThamesBanks::Slide(Feet,D);
            if(Cycling()&&Life.Rig.Bike.Stuck100>0.&&!Ride96.Fx.Soaring&&!D.IsNearlyZero()){
                // At a standstill the front tyre reaches a step before the
                // rider's capsule. Keep rising vertically until it clears.
                const auto& B=Life.Rig.Bike;
                const FVector Dir=FRotator(0,B.Heading,0).Vector();
                const double Theta=FMath::DegreesToRadians(B.Grade+B.Nose);
                const FVector Centre=Feet+FVector(0,0,34.4);
                const FVector Hub=Centre+Dir*(60.*FMath::Cos(Theta))+FVector(0,0,60.*FMath::Sin(Theta));
                FHitResult Hoop;
                if(GetWorld()->SweepSingleByChannel(Hoop,Hub,Hub+D,FQuat::Identity,ECC_Visibility,
                    FCollisionShape::MakeSphere(31.8f),Params)&&FVector::DotProduct(D,Hoop.Normal)<-.001)
                    D=FVector::ZeroVector;
            }
            if(Cycling()&&!D.IsNearlyZero()){
                auto& Bike104=Life.Rig.Bike;
                const FVector Facing104=FRotator(0.,Bike104.Heading,0.).Vector();
                double ContactTime104=1.;
                FVector Wall105=FVector::ZeroVector;
                const int32 Type105=LaneContact104(Feet,Facing104,D,0.,false,ContactTime104,&Wall105);
                if(Type105){
                    const FVector Inbound105=D;
                    D*=ContactTime104;
                    // Vertical motion continues even if the nose touches an obstacle.
                    // Free to rise past a stair edge, never warp to the takeoff point.
                    if((Dz<=0.||AirAge>.12)&&!Deflect105(Inbound105,Wall105,4+Type105,false,true)){
                        Speed.X=Speed.Y=0.;Bike104.Speed=Bike104.Reverse99=0.;Bike104.Stuck100=.42;
                    }
                    ++Blocked;
                }
            }
            if(!Life.TrafficAhead(Feet,Feet+D)&&!Life.DoorBlocks(Feet,Feet+D))Feet+=D;
        }
        // Evaluate relative descent even while rising in world Z. An uphill deck can
        // meet a wheel before the apex. Never fall through it to a street underneath.
        double RoadZ106=0.;
        const bool Has106=Cycling()&&ContactDeck106(Feet,RoadZ106);
        if(Has106&&Feet.Z+FMath::Min(0.,Dz)<=RoadZ106+.45&&
            (Dz<=0.||Feet.Z<RoadZ106-.18||AirAge>.06)){
            Feet.Z=RoadZ106;LastGood=Feet;LastGoodView=Look;
            StopJump(true);LandingDip=1; ++Landings;
            bFreeDrop=bRoofWalk=false;
            break;
        }
        if(Dz<=0)
        {
            // Sweep the soles through the actual descending interval. Never use
            // the walking step-up distance to snap to a platform above the player.
            ++GroundChecks;
            const FVector O=Feet+FVector(0,0,1.22);
            const FVector E=Feet+FVector(0,0,Dz-.52);
            FVector Q=Feet;
            const bool Open=bFreeDrop||bRoofWalk;
            const bool HasFloor=Open?(RacePier98(O.Z,E.Z,Q.Z)||RoofPoint(Feet,O.Z,E.Z,Q.Z)):(Ray(O,E,H)&&FMath::Abs(H.ImpactNormal.Z)>.591);
            if(HasFloor)
            {
                if(!Open)Q=H.ImpactPoint;
                if(!CanStand(Q)||Life.TrafficAhead(Feet,Q))
                {
                    if(Open){Feet.Z+=Dz;continue;}
                    Recover();break;
                }
                if(Open)
                {
                    bRoofWalk=Q.Z>798.;
                    if(Ride96.InMotion()&&!bRoofWalk)bFreeDrop=false;
                }
                if(Cycling()&&Ride96.InMotion()&&!Open&&(LaunchPoint.Z-Q.Z>90.||AirAge>1.26)){
                    THAMES_EVENT96(Display,TEXT("R99 low_landing route=%d at=%.2f dt=%.3f drop=%.2f"),Ride96.Course+1,Ride96.Arc*.01,double(AirAge),LaunchPoint.Z-Q.Z);
                }
                Feet=LastGood=Q;
                LastGoodView=Look;
                StopJump(true);LandingDip=1;
                ++Landings;
                break;
            }
            Feet.Z+=Dz;
        }
        // A bike crossing a flight can lose several metres of elevation before
        // the first landing. The old 1.42 m cutoff could restore the launch
        // position while the lower pavement was still 1.5 m below the tyres.
        // Continue normal ballistic integration only over a verified surface.
        // This longer *look down* does not affect the swept landing interval.
        if(Has106&&Feet.Z>=RoadZ106-2.&&AirAge<6.5)continue;
        if(bFreeDrop||bRoofWalk){
            if(Feet.Z< -2600.||AirAge>65.)Recover();
        }else if(AirAge>(Wing99?3.3:1.32)||Feet.Z<LaunchPoint.Z-(Wing99?460.:142.)){
            bool Supported102=false;
            if(!Wing99&&Cycling()&&Lift<0.&&AirAge<2.06&&Feet.Z>LaunchPoint.Z-860.){
                FHitResult Surface;
                const double Reach=FMath::Min(725.,Feet.Z-LaunchPoint.Z+866.);
                const FVector From=Feet+FVector(0,0,.45),To=Feet-FVector(0,0,Reach);
                const auto Bearing=[&](const FVector& Offset,double& Z){
                    if(!Ray(From+Offset,To+Offset,Surface)||FMath::Abs(Surface.ImpactNormal.Z)<.62)return false;
                    Z=Surface.ImpactPoint.Z;
                    return CanStand(Surface.ImpactPoint)&&!Life.TrafficAhead(Feet,Surface.ImpactPoint);
                };
                double A=0.,B=0.;
                Supported102=Bearing(FVector::ZeroVector,A);
                if(!Supported102){
                    // Some stair sections have a 3 mm inset on each side.
                    // Both edges must carry the tyre, within one real riser.
                    const FVector Along=Speed.GetSafeNormal2D()*.67;
                    Supported102=!Along.IsNearlyZero()&&Bearing(-Along,A)&&Bearing(Along,B)&&FMath::Abs(A-B)<=22.65;
                }
            }
            if(!Supported102)Recover();
        }
    }
}
