#include "ThamesCycle.h"
#include "ThamesBrace102.h"
#include "ThamesWalker.h"
#include "ThamesPace99.h"
#include "ThamesEvents96.h"
#include "ThamesBanks.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "CollisionShape.h"
#include "Misc/PackageName.h"

namespace Cycle89
{
    static const FVector Axis(0,42,87);
    static const FVector Hub(0,5,30.5);
    static FQuat Rotate(double Angle){return FQuat(FVector::XAxisVector,Angle);}
    static FQuat Steering(double Angle){return FQuat(FVector::ZAxisVector,FMath::DegreesToRadians(Angle));}
}
void FThamesCycle::Request(TArray<FSoftObjectPath>& Paths)
{
    static constexpr const TCHAR* Names[]={
        #include "ThamesCycleModels.inl"
    };
    static_assert(UE_ARRAY_COUNT(Names)==UE_ARRAY_COUNT(Assets));
    for(int32 I=0;I<6;++I)
    {
        FSoftObjectPath Path{FString(Names[I])};Assets[I]=TSoftObjectPtr<UStaticMesh>(Path);Paths.Add(Path);
    }
    // The private input fixture can also run against the previous art-only
    // package. The integrated edition cooks the ribbon surface with the city.
    if(FPackageName::DoesPackageExist(TEXT("/Game/Thames/Surfaces/M_Ribbon98")))
        Paths.Add(FSoftObjectPath(TEXT("/Game/Thames/Surfaces/M_Ribbon98.M_Ribbon98")));
    if(FPackageName::DoesPackageExist(TEXT("/Game/Thames/Traveller88/M_Pacer98")))
        Paths.Add(FSoftObjectPath(TEXT("/Game/Thames/Traveller88/M_Pacer98.M_Pacer98")));
}
bool FThamesCycle::Ready()const
{
    for(const auto& Asset:Assets)if(!Asset.IsValid())return false;
    return true;
}
FVector FThamesCycle::Platform(int S)const
{
    return Crank102()+Cycle89::Rotate(-CrankAngle).RotateVector(FVector(14.8*S,0,16.6*S));
}
FTransform FThamesCycle::Cockpit102(const FVector& Ground,bool Eye)const
{
    // One reference frame for both the front assembly and the rider.
    if(!Eye)return FTransform(Attitude(),OriginAt(Ground));
    const double Cant=Drive.model99==4?0.:FMath::Clamp(.079*Roll,-2.25,2.25);
    const auto Q=FRotator(0,Heading-90.+Handling.lag*.86,0).Quaternion()
        *FQuat(FVector::YAxisVector,-FMath::DegreesToRadians(Cant))
        *Cycle89::Rotate(FMath::DegreesToRadians(FMath::Clamp(Grade*.42+Nose*.61,-10.,18.)));
    return FTransform(Q,Ground+FVector(0.,0.,Rise99+FMath::Clamp(Offset100,-8.,8.)));
}
FTransform FThamesCycle::Bar102(int S,bool Female,bool Eye)const
{
    // Endpoints from cycle89.py, Machines99 and Specials102 respectively.
    // The three grip tubes differ in both rake and rise. Work in the
    // rendered fork basis, including its off-centre pivot and nonuniform scale.
    const auto Model=Drive.model99;
    const double H=Size102().SeatRise;
    const FVector A=Model==0?FVector(S*19.,38.,105.3):Model<4?FVector(S*19.,39.,105.):FVector(S*19.,34.,105.8+H);
    const FVector B=Model==0?FVector(S*29.7,31.7,105.):Model<4?FVector(S*30.,31.,105.8):FVector(S*30.,34.,105.8+H);
    const FQuat Turn=Cycle89::Steering(Yoke102(Eye));
    const FVector Pivot=Axis102()-Turn.RotateVector(Axis102());
    const FVector Mid=Scale102()*Pivot+Turn.RotateVector(Scale102()*((A+B)*.5));
    const FVector Rail=Turn.RotateVector(Scale102()*((B-A)*double(S))).GetSafeNormal();
    const FQuat FrameQ=FRotationMatrix::MakeFromXZ(Rail,FVector::UpVector).ToQuat();
    const auto* P=ThamesBrace102::Palm[Female?1:0];
    const FQuat Hand=FrameQ*Cycle89::Steering(S*P[3])*Cycle89::Rotate(FMath::DegreesToRadians(double(P[4])))*Cycle89::Steering(S*89.);
    return FTransform(Hand,Mid+FrameQ.RotateVector(FVector(S*P[0],P[1],P[2])));
}
FRotator FThamesCycle::Attitude()const
{
    return (FRotator(0,Heading-90,0).Quaternion()*FQuat(FVector::YAxisVector,-FMath::DegreesToRadians((Drive.model99==4&&Trick99!=2?0.:Roll*.68)+(Trick99==2?59.*Stunt99:0.)))
        *Cycle89::Rotate(FMath::DegreesToRadians(Grade+Nose))).Rotator();
}
FVector FThamesCycle::OriginAt(const FVector& Ground)const
{
    const FVector Contact99=Ground+FVector(0.,0.,Rise99+Offset100);
    if(FMath::Abs(Nose)<.001)return Contact99;
    // Lift the front about the rear axle. Rider and cycle share the pivot.
    const FVector Hub(0,Size102().Back*.965,Size102().BackR);
    return Contact99+Attitude().RotateVector(Cycle89::Rotate(-FMath::DegreesToRadians(Nose)).RotateVector(Hub)-Hub);
}
void FThamesCycle::Hide(bool Destroy)
{
    HideDetail99(Destroy);
    for(auto& Ptr:Parts)if(auto* Part=Ptr.Get())
    {
        if(Destroy){Part->DestroyComponent();Ptr.Reset();}
        else if(Part->IsVisible())Part->SetVisibility(false);
    }
}
void FThamesCycle::Reset()
{
    Drive={};Handling={};Livery102=0;Response102=Damping102=1;
    Active=bPedal=bBrake=bBoost=Manual=Complete=false;
    Support=1.;Nose=AirTrim102=TrickStart99=Flash=0.;
    TricksLanded102=Trick99=LastTrick99=Chain99=0;
    Flow99=FoilTime99=Rise99=StopHold99=Reverse99=Stunt99=Reward99=ChainTime99=Wheelie99=0.;
    Offset100=Tap100=PitchTime100=Rattle100=Stuck100=Front100=Rear100=0.;
    Slip105=FVector::ZeroVector;Skid105=YawKick105=Knock105=RunoutBrake106=0.;
    Speed=Steer=Roll=Grade=Wheel=CrankAngle=OrbitAge=Effort=0.;
    Hide();
}
void FThamesCycle::Draw(AActor* Owner,const FVector& Ground,bool Third,bool Show)
{
    if(!Active||!Owner||!Show||!Ready()){Hide();return;}
    using namespace Cycle89;
    const FTransform Pose=Cockpit102(Ground,!Third);
    const FQuat Yaw=Pose.GetRotation(),Turn=Steering(Yoke102(!Third));
    const FTransform Base(Yaw,Pose.GetLocation(),Scale102());
    auto Part=[&](int Index,int Asset,FVector Point,FQuat Local)
    {
        UStaticMeshComponent* Mesh=Parts[Index].Get();
        if(!Mesh)
        {
            Mesh=NewObject<UStaticMeshComponent>(Owner,NAME_None,RF_Transient);
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCanEverAffectNavigation(false);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetGenerateOverlapEvents(false);Mesh->SetStaticMesh(Assets[Asset].Get());
            Mesh->SetCastShadow(Index!=Sleeves);Mesh->SetEvaluateWorldPositionOffset(false);
            Mesh->SetupAttachment(Owner->GetRootComponent());Mesh->RegisterComponent();
            Parts[Index]=Mesh;
        }
        Mesh->SetWorldTransform(FTransform(Yaw*Local,Base.TransformPosition(Point),Base.GetScale3D()));
        if(!Mesh->IsVisible())Mesh->SetVisibility(true);
    };
    if(Drive.model99==0)Part(Frame,Frame,FVector::ZeroVector,FQuat::Identity);
    const FVector Pivot=Axis102()-Turn.RotateVector(Axis102());
    if(Drive.model99==0)Part(Fork,Fork,Pivot,Turn);
    else for(int I:{int(Frame),int(Fork)})if(Parts[I].IsValid()&&Parts[I]->IsVisible())Parts[I]->SetVisibility(false);
    Detail99(Owner,Base,Turn,Pivot);
    if(Drive.model99<4){
        Part(Rear,Rear,Center102(false),Rotate(-Wheel));
        Part(Front,Rear,Pivot+Turn.RotateVector(Center102(true)),Turn*Rotate(-Wheel));
    }else for(int I:{int(Rear),int(Front)})if(Parts[I].IsValid()&&Parts[I]->IsVisible())Parts[I]->SetVisibility(false);
    Part(Crank,Crank,Crank102(),Rotate(-CrankAngle));
    Part(Left,Left,Platform(1),FQuat::Identity);Part(Right,Left,Platform(-1),FQuat::Identity);
    // Cuffs and individual hands now come from the same wrist pose as the player.
    if(Parts[Sleeves].IsValid()&&Parts[Sleeves]->IsVisible())Parts[Sleeves]->SetVisibility(false);
}

void AThamesWalker::ParkCycle()
{
    if(!Cycling())return;
    if(Ride96.Active())StopCircuit96(true);
    auto& B=Life.Rig.Bike;
    AvatarYaw=float(B.Heading);B.Reset();
    Life.Rig.bWasVisible=false;
    Speed=TravelDirection=FVector::ZeroVector;LatchedSpeed=0.;Look.Roll=0;ShelterIn=0;
}
bool AThamesWalker::CycleClear(const FVector& Origin,const FVector& Forward,double& Grade,bool Both,FTread100* Wheels)const
{
    if(UI.bReach&&ThamesBanks::Crosses(Origin,Origin+Forward*95.))return false;
    const FVector Nose=Origin+Forward*60.,Tail=Origin-Forward*45.;
    FVector Front,Rear;
    // If the front wheel has cleared a roof edge, leave the decision to
    // the rider capsule. An absent surface cannot cancel an otherwise free drop.
    const bool AtFront=Floor(Nose,Front),AtRear=Floor(Tail,Rear);
    const bool Falling=bRoofWalk&&!Both&&(!AtFront||!AtRear);
    FTread100 WheelsHere;
    if(!Falling)
    {
        const bool OldFit=AtFront&&AtRear&&FMath::Abs(Front.Z-Rear.Z)<=25.&&
            FMath::Abs(Front.Z-Origin.Z)<=17.5&&FMath::Abs(Rear.Z-Origin.Z)<=17.5;
        const bool Change=!OldFit||FMath::Abs(Front.Z-Rear.Z)>12.||
            FMath::Max(FMath::Abs(Front.Z-Origin.Z),FMath::Abs(Rear.Z-Origin.Z))>10.;
        if(Change&&Treads100(Origin,Forward,WheelsHere,Both)){
            Grade=WheelsHere.Grade;
            if(Wheels)*Wheels=WheelsHere;
            return true;
        }
        if(!OldFit)return false;
        Grade=FMath::RadiansToDegrees(FMath::Atan2(Front.Z-Rear.Z,105.));
    }
    else Grade=0.;
    const FVector Up(0,0,69.);
    FHitResult Hit;
    const FVector Begin=(Both?Tail-Forward*22.:Origin)+Up;
    const FVector End=Nose+Forward*21.+Up;
    if(GetWorld()->SweepSingleByChannel(Hit,Begin,End,FQuat::Identity,ECC_Visibility,
        FCollisionShape::MakeCapsule(13.f,48.f),FCollisionQueryParams(SCENE_QUERY_STAT(Thames_CycleBody),true,this))){
        // The hoop can reach the first riser while both axle centres still
        // sample flat pavement. Recheck the tyre's forward edge before braking.
        if(!Treads100(Origin,Forward,WheelsHere,Both))return false;
        Grade=WheelsHere.Grade;
        if(Wheels)*Wheels=WheelsHere;
        return true;
    }
    return !Life.DoorBlocks(Origin,End-Up);
}
void AThamesWalker::ToggleCycle()
{
    if(bInAir)return;
    if(Cycling()){ParkCycle();Notify(TEXT("已下车    ·    B  骑车"),1.36f);return;}
    if(bFlying||bWaiting||bTour||bInAir||bCamera||Resting()||RestWeight>0||Riding()||RidingMetro())return;
    // F landing may mount here only after both wheel contact tests pass.
    auto& B=Life.Rig.Bike;
    if(!B.Ready()||!Life.TravellerReady()){Notify(TEXT("自行车正在准备中"));return;}
    for(const auto& Shop:Life.Shops)
    {
        if(FVector::DistSquared(Feet,Shop.Threshold.GetLocation())>FMath::Square(Shop.Depth+460.))continue;
        const FVector Rel=Shop.Threshold.InverseTransformPosition(Feet);
        if(Rel.X>=-30.&&Rel.X<Shop.Depth+34.&&FMath::Abs(Rel.Y)<Shop.Width*.5+40.&&FMath::Abs(Rel.Z)<88.)
        {Notify(TEXT("请到店外空地骑车"));return;}
    }
    FVector Contact;
    const FVector Forward=FRotator(0,Look.Yaw,0).Vector();
    double Slope=0.;
    Chart100();
    FTread100 Wheels;
    double Room104=1.;
    const bool OnGrid106=Ride96.Phase==ThamesCircuit96::EPhase::Arrive&&Ride96.Time>0.&&ThamesCircuit96::Deck106(Ride96.Course,Ride96.Arc,Ride96.Fx.Ways);
    if(OnGrid106){
        Contact=Feet;
        Slope=Ride96.Contact106(Life,Feet,Ride96.Arc,Ride96.Fx.Ways).Grade;
        Slope=FMath::RadiansToDegrees(FMath::Atan(Slope));
    }
    if((!OnGrid106&&(!Floor(Feet,Contact)||!CanStand(Contact)||!CycleClear(Contact,Forward,Slope,true,&Wheels)))||
        LaneContact104(Contact,Forward,FVector::ZeroVector,Slope,true,Room104))
    {Notify(TEXT("空间不足    ·    请换个朝向或到开阔处骑车"));return;}
    B.Reset();B.Drive.model99=Options.Bike99;
    FThamesTune102 Fit102;Fit102.Read(Options.Tune102[Options.Bike99]);Fit102.Apply(B);B.Active=true;B.Heading=Look.Yaw;
    THAMES_EVENT96(Display,TEXT("R99 mount=%d"),B.Drive.model99);B.Grade=Slope;B.CrankAngle=.92;
    B.Offset100=Wheels.Rise;B.PitchTime100=Wheels.bSteps?.14:0.;
    Speed=TravelDirection=FVector::ZeroVector;LatchedSpeed=0;AvatarYaw=Look.Yaw;
    bUmbrellaOpen=false;ShelterIn=0;IntroTime=0;
    Life.Rig.Opening=0;Life.Rig.bWasVisible=false;
    Look.Pitch=Options.bThird?-8.8:-9.;Look.Roll=0;
    Notify(TEXT("Shift  冲刺    Q / E  换挡    S  制动    Tab  视角    C  车库    N  比赛    B  下车"),3.9f);
}
void AThamesWalker::PedalInput(float Dt,bool Push,bool Brake,double Side,bool Fast,bool Slow,bool Pan)
{
    auto& B=Life.Rig.Bike;
    const bool Finish106=Ride96.Phase==ThamesCircuit96::EPhase::Finish;
    if(B.RunoutBrake106>0.&&!Finish106&&(Ride96.Active()||Push||Brake||FMath::Abs(Side)>.04))
        B.RunoutBrake106=0.;
    if(Ride96.Holding106()){
        B.Speed=B.Reverse99=B.Roll=B.Steer=B.Nose=0.;B.bPedal=B.bBrake=B.bBoost=false;B.Support=1.;
        B.Manual=false;Speed=FVector::ZeroVector;return;
    }
    B.Flow99=FMath::Fmod(B.Flow99+B.Speed*Dt*.00114,1000.);
    B.Flash=FMath::Max(0.,B.Flash-Dt);
    B.Stuck100=FMath::Max(0.,B.Stuck100-Dt);
    B.Skid105=FMath::Max(0.,B.Skid105-double(Dt));
    if(Brake||B.Skid105<=0.)B.YawKick105=0.;
    B.Reward99=Brake?0.:FMath::Max(0.,B.Reward99-Dt);
    B.ChainTime99=FMath::Max(0.,B.ChainTime99-Dt);
    if(B.ChainTime99<=0.)B.Chain99=0;
    if(bInAir)
    {
        if(Ride96.InMotion()&&Ride96.Fx.Soaring)
        {
            B.FoilTime99=AirAge+Dt;
            B.bPedal=B.bBoost=false;B.bBrake=Brake;
            if(Brake){Lift=FMath::Min(Lift,-235.);B.Speed=FMath::Max(420.,B.Speed-1180.*Dt);}
            double Turn=Side*76.;
            if(FMath::Abs(Side)<.01&&Ride96.bAssist){
                const auto& C=Ride96;
                const FVector Target=C.At(Life,C.Ahead98(C.Arc,1000.,C.Fx.WantCut,C.Fx.Ways));
                Turn=FMath::Clamp(5.2*FMath::FindDeltaAngleDegrees(B.Heading,(Target-Feet).Rotation().Yaw),-62.,62.);
            }
            B.Heading=FRotator::NormalizeAxis(B.Heading+Turn*Dt);
            Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+Turn*Dt);
            B.Roll+=(Turn*.29-B.Roll)*(1.-FMath::Exp(-9.*Dt));
            B.Nose+=(FMath::Clamp(Lift*.016,-11.,9.)-B.Nose)*(1.-FMath::Exp(-8.*Dt));
            B.Wheel=FMath::Fmod(B.Wheel+B.Speed*Dt/34.,1485.*2.*UE_DOUBLE_PI);
            Speed=FRotator(0.,B.Heading,0.).Vector()*B.Speed;
            return;
        }
        // A/D trims the actual landing line. The bound is for the entire
        // jump, not per frame. It cannot trigger a stunt or a reward.
        if(FMath::Abs(Side)>.001&&B.Speed>95.){
            const double Trim=FMath::Clamp(B.AirTrim102+Side*16.*Dt,-9.,9.);
            const double Change=Trim-B.AirTrim102;
            B.AirTrim102=Trim;
            B.Heading=FRotator::NormalizeAxis(B.Heading+Change);
            Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+Change);
            Speed=FRotator(0.,B.Heading,0.).Vector()*B.Speed;
        }
        else if(Ride96.InMotion()&&Ride96.bAssist&&B.Speed>140.&&!(Ride96.Fx.WantCut&&Ride96.Meta().InFork(Ride96.Arc))){
            const double Lead99=FMath::Clamp(B.Speed*.42,400.,820.);
            const FVector Aim99=Ride96.At(Life,Ride96.Ahead98(Ride96.Arc,Lead99,Ride96.Fx.WantCut,Ride96.Fx.Ways));
            const double Swing99=FMath::Clamp(4.6*FMath::FindDeltaAngleDegrees(B.Heading,(Aim99-Feet).Rotation().Yaw),-33.,33.)*Dt;
            B.Heading=FRotator::NormalizeAxis(B.Heading+Swing99);Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+Swing99);
            Speed=FRotator(0.,B.Heading,0.).Vector()*B.Speed;
        }
        // A stationary rider pushing off a lip keeps the airborne sweeps.
        const bool Dab=B.Stuck100>0.;
        if(Push&&!Brake&&AirAge<.37&&B.Speed<(Dab?339.:255.)&&(!Ride96.InMotion()||!Ride96.bAssist)){
            B.Speed=FMath::Min(Dab?339.:255.,B.Speed+Dt*(AirAge<.11?(Dab?1870.:1320.):(Dab?652.:495.)));
            Speed=FRotator(0.,B.Heading,0.).Vector()*B.Speed;
        }
        B.Offset100*=FMath::Exp(-16.*Dt);B.PitchTime100=B.Rattle100=B.Tap100=0.;
        B.Grade*=FMath::Exp(-9.*Dt);
        // Stunt lean stays on the bicycle. The camera remains level.
        B.bPedal=B.bBrake=B.bBoost=false;
        B.Steer*=FMath::Exp(-9.*Dt);B.Roll*=FMath::Exp(-7.*Dt);
        B.Support*=FMath::Exp(-18.*Dt);
        B.Wheel=FMath::Fmod(B.Wheel+B.Speed*Dt/34.,1485.*2.*UE_DOUBLE_PI);
        const double Target=FMath::Clamp(.031*Lift,-8.,12.);
        B.Nose+=(Target-B.Nose)*(1.-FMath::Exp(-12.*Dt));
        if(!B.Trick99&&AirAge<.315&&Lift>0.&&B.Speed>305.&&(B.Manual||Slow)){
            B.TrickStart99=AirAge;
            B.Trick99=Slow?3:2;
        }
        if(B.Trick99){
            const double U=FMath::Clamp((AirAge-B.TrickStart99)/(.76-B.TrickStart99),0.,1.);
            B.Stunt99=FMath::Square(FMath::Sin(UE_DOUBLE_PI*U));
            B.Complete=U>=1.;
        }
        return;
    }
    const bool Runout106=Finish106||B.RunoutBrake106>0.;
    if(Runout106)
    {
        // An early Esc must not release a rolling machine into a parked car.
        // Keep wheel motion, grade and normal street collision all the way to rest.
        Push=Fast=false;Brake=B.Speed>3.;Side=0.;
        if(!Brake)B.Speed=0.;
        B.Reverse99=0.;
    }
    const bool Rocket99=Ride96.InMotion()&&Ride96.Fx.Nitro>0.;
    const double Top=LondonRide::SpeedRequest99(Push||Rocket99,Fast,Brake,Slow,Options.SpeedScale)*(Slow&&!Fast?1.:B.Drive.SpeedScale99());
    B.bPedal=Top>0.;B.bBrake=Brake;B.bBoost=B.bPedal&&Fast;
    const double Old=B.Speed;
    LondonRide::Input In;
    In.gradeDegrees=B.Grade;
    In.target=Top;In.wet=FMath::Clamp((double(Life.PooledWater)-.35)/.65,0.,1.);
    if(Ride96.InMotion()&&Ride96.Fx.Grip>0.)In.wet*=.095;
    In.pedal=B.bPedal;In.brake=Brake;In.sprint=B.bBoost;
    In.peloton107=Ride96.InMotion();
    if(In.peloton107){
        if(!Fast&&Push&&!Brake&&!Slow)In.target*=1.156;
        In.break107=Ride96.Kick107;
    }
    In.draft=Ride96.InMotion()?(Ride96.Fx.Tunnel99>0.?1.:Ride96.Shelter):0.;In.mode=Ride96.Style;
    // During assisted corner braking the rider is freewheeling, even if
    // the sprint button is held. Do not spend sprint energy against a brake.
    if(Ride96.Phase==ThamesCircuit96::EPhase::Run&&Ride96.bAssist&&!Brake&&
       B.Speed>=Ride96.Cap-4.&&Ride96.Cap<2700.&&Ride96.Cap>125.)
    {
        In.trailingBrake107=Fast;In.pedal=In.sprint=false;B.bPedal=B.bBoost=false;
    }
    B.Speed=100.*B.Drive.Advance(Old*.01,Dt,In);
    if(Runout106){
        B.Speed=FMath::Min(B.Speed,FMath::Max(0.,Old-B.RunoutBrake106*Dt));
        if(B.Speed<3.){
            if(B.RunoutBrake106>0.&&bBatch)
                THAMES_EVENT96(Display,TEXT("R106 rested course=%d t=%.4f score=%d at=%s"),Ride96.Course+1,double(CueAge),int(Finish106),*Feet.ToString());
            B.Speed=B.RunoutBrake106=0.;
        }
    }
    if(Ride96.InMotion()&&Ride96.Fx.Infinite99>0.){B.Drive.reserve=1.;B.Drive.spent=false;}
    B.bBoost=B.bBoost&&B.Drive.surge>.12;
    if(Ride96.InMotion()&&Ride96.Fx.Rebound99>0.&&!Brake){
        B.bPedal=B.bBoost=false;B.Speed=0.;B.Reverse99=223.;
    }else if(!Brake){B.StopHold99=0.;B.Reverse99=0.;}
    else if(B.Speed<1.){
        B.Speed=0.;B.StopHold99+=Dt;
        if(B.StopHold99>.31&&(!Ride96.InMotion()||(!Ride96.Fx.OnPier&&!Ride96.Fx.OnDeck))){
            if(B.Reverse99==0.)THAMES_EVENT96(Display,TEXT("R99 reverse at=%s"),*Feet.ToString());
            B.Reverse99=FMath::Min(217.,B.Reverse99+Dt*335.);
        }
    }else B.StopHold99=0.;
    if(B.Manual&&!Brake&&B.Speed>560.)B.Wheelie99+=Dt;
    else{
        if(!B.Manual&&!Brake&&B.Wheelie99>=1.1&&B.Wheelie99<=3.8&&B.Speed>540.&&B.Reward99<=0.){
            B.LastTrick99=4;B.Flash=B.Reward99=.93;
            THAMES_EVENT96(Display,TEXT("R99 manual landed=%.2f"),B.Wheelie99);
        }
        B.Wheelie99=0.;
    }
    if(B.Reward99>0.&&B.bPedal)
        B.Speed=FMath::Max(B.Speed,FMath::Min(2475.+94.*B.Chain99,Old+1080.*Dt));
    B.Support+=((B.Speed<9.?1.:0.)-B.Support)*(1.-FMath::Exp(-14.*Dt));
    if(Ride96.InMotion())
    {
        if(Brake)Ride96.Fx.Echo99=Ride96.Fx.Nitro=Ride96.Fx.Push=0.;
        B.Speed=SpeedKit98(B.Speed,Old,Dt,Brake,B.bPedal);
        B.Speed=SafetyPace96(B.Speed,Old,Dt);
    }
    if(B.PitchTime100>0.&&FMath::Abs(B.Grade)>6.&&B.Speed>0.){
        const double Limit=B.Grade>0.? (Fast?636.:465.) : (Fast?871.:671.);
        B.Speed-=FMath::Max(0.,B.Speed-Limit)*(1.-FMath::Exp(-7.2*Dt));
    }
    const double Manual=B.Manual&&!Brake?32.*FMath::Clamp((B.Speed-75.)/185.,0.,1.):0.;
    B.Nose+=(Manual-B.Nose)*(1.-FMath::Exp(-8.*Dt));
    B.Effort+=((B.bPedal?1.:0.)-B.Effort)*(1.-FMath::Exp(-12.*Dt));
    const double SteeringLimit=FMath::Lerp(30.,5.5,FMath::Clamp(B.Speed/1160.,0.,1.));
    const bool AssistOnly102=Ride96.InMotion()&&Ride96.bAssist&&B.Handling.last==0.;
    B.Steer=LondonRide::Handling102::Slew(B.Steer,Side*SteeringLimit,Dt,AssistOnly102);
    const double MaxYaw=FMath::Lerp(102.,60.,FMath::Clamp(B.Speed/970.,0.,1.));
    const double GripBoost=B.Drive.Corner99()*(Ride96.InMotion()&&Ride96.Fx.Grip>0.?1.48:1.);
    const double GripYaw=FMath::Min(MaxYaw*GripBoost,FMath::RadiansToDegrees((990.-230.*In.wet+FMath::Clamp((B.Speed-920.)*.86,0.,680.))*GripBoost/FMath::Max(B.Speed,10.)));
    const double Rate=FMath::Clamp(FMath::RadiansToDegrees((B.Speed-B.Reverse99)/105.*FMath::Tan(FMath::DegreesToRadians(B.Steer))),-GripYaw,GripYaw);
    double Swing=Rate*Dt;
    // Do not wrench the camera around when the front tyre hits a post.
    // Rate-limited steering can always counteract the short aligning torque.
    if(B.Skid105>0.&&B.Skid105<.247&&B.Reverse99==0.){
        const double Turn=B.YawKick105*(1.-FMath::Exp(-13.*Dt));
        B.YawKick105-=Turn;
        const FVector Test=FRotator(0.,B.Heading+Swing+Turn,0.).Vector();
        double Gap=1.;
        if(!LaneContact104(Feet,Test,FVector::ZeroVector,B.Grade,true,Gap))Swing+=Turn;
    }
    if(FMath::Abs(Side)>.11&&(B.Stuck100>0.||(!Push&&B.Speed<27.))&&B.Reverse99<13.&&(!Ride96.InMotion()||!Ride96.bAssist)){
        // Foot down, pivot about the rider. Sweep the outer tyre and bar.
        const double Turn=Side*69.*Dt;
        const FVector A=FRotator(0,B.Heading,0).Vector(),C=FRotator(0,B.Heading+Turn,0).Vector();
        bool Ok=true;
        for(const double Arm:{-50.,62.}){
            FHitResult H;const FVector At=Feet+FVector(0,0,75.);
            if(Ray(At+A*Arm,At+C*Arm,H)||Life.DoorBlocks(At+A*Arm,At+C*Arm)){Ok=false;break;}
        }
        double Free104=1.;
        if(Ok&&(!LaneContact104(Feet,C,FVector::ZeroVector,B.Grade,true,Free104)||
            LaneContact104(Feet,A,FVector::ZeroVector,B.Grade,true,Free104)))Swing=Turn;
        else Swing=0.;
    }
    B.Heading=FRotator::NormalizeAxis(B.Heading+Swing);
    B.Roll+=(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan(FMath::DegreesToRadians(Rate)*B.Speed/981.))*.66,-30.,30.)-B.Roll)*(1.-FMath::Exp(-7.7*Dt));
    Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+Swing);
    B.OrbitAge=Pan?0.:B.OrbitAge+Dt;
    if(B.OrbitAge>1.5&&B.Speed>95&&!LensDistance)
        Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+FMath::FindDeltaAngleDegrees(Look.Yaw,B.Heading)*(1.-FMath::Exp(-2.85*Dt)));
    const FVector Dir=FRotator(0,B.Heading,0).Vector();
    Speed=Dir*(B.Speed-B.Reverse99);
    AvatarYaw=B.Heading;
}
#include "ThamesRebound105.inl"
void AThamesWalker::CycleMotion(float Dt)
{
    auto& B=Life.Rig.Bike;
    const FVector Dir=FRotator(0,B.Heading,0).Vector();
    const bool Backward99=B.Reverse99>0.;
    const double Total=Dt*(Backward99?B.Reverse99:B.Speed);
    if(Total<.01){Speed=FVector::ZeroVector;B.Tap100*=FMath::Exp(-20.*Dt);B.Rattle100*=FMath::Exp(-16.*Dt);return;}
    const int N=FMath::Clamp(FMath::CeilToInt(Total/10.),1,20);
    FVector TravelDir99=Backward99?-Dir:Dir;
    if(B.Skid105>0.&&!Backward99){
        const double Grip=FMath::SmoothStep(.013,.244,B.Skid105);
        TravelDir99=(Dir*(1.-Grip)+B.Slip105*Grip).GetSafeNormal2D();
        if(TravelDir99.IsNearlyZero())TravelDir99=B.Slip105;
        Speed=TravelDir99*B.Speed;
    }
    const FVector Travel106=Ride96.InMotion()?RailMove106(TravelDir99*Total,Dt):TravelDir99*Total;
    const FVector Move=Travel106/double(N);
    double Fraction104=1.;
    FVector Outward105=FVector::ZeroVector;
    const int32 Obstacle104=LaneContact104(Feet,Dir,Travel106,B.Grade,false,Fraction104,&Outward105);
    double Done=0.;
    for(int I=0;I<N;++I)
    {
        FVector Next=Feet;double Slope=0.;++GroundChecks;
        bool Drop=false;
        const bool Contact104=Obstacle104&&I+1>Fraction104*N;
        bool Kit=false;
        if(!Contact104&&Ride96.InMotion()){
            FVector On106=Feet+Move;
            if(ContactDeck106(On106,On106.Z,&Slope)){
                Kit=FMath::Abs(On106.Z-Feet.Z)<32.;
                if(Kit)Next=On106;
            }
        }
        if(Kit&&bInAir){Done+=Total/N;break;}
        FTread100 Wheels;
        const int32 Stop101=Contact104?4+Obstacle104:Kit?0:!Step(Feet,Move,Next,&Drop)?1:
           FMath::Abs(Next.Z-Feet.Z)>22.65?2:!CycleClear(Next,Backward99?-Dir:Dir,Slope,false,&Wheels)?3:
           Life.TrafficAhead(Feet,Next)?4:0;
        if(Stop101)
        {
            if(Drop&&!Backward99){LeaveLedge(Move);Done+=Total/N;break;}
            const bool Shield105=!Backward99&&Ride96.InMotion()&&Ride96.Fx.Shield99>0.;
            if(Shield105){
                auto& Fx99=Ride96.Fx;Fx99.Shield99=0.;Fx99.Rebound99=0.;Fx99.Push=2.4;Fx99.Pulse=.84;
                Notify(TEXT("护盾回弹    /    调整方向后冲刺"),1.6f);
                THAMES_EVENT96(Display,TEXT("R99 shield deflect=1"));
            }
            if(bBatch){
                static const bool bDebug=FParse::Param(FCommandLine::Get(),TEXT("THWheelAudit"));
                if(bDebug)THAMES_EVENT96(Display,TEXT("N101 cycle stop=%d p=%.3f,%.3f,%.3f move=%.4f,%.4f dz=%.3f rev=%d t=%.4f"),Stop101,Feet.X,Feet.Y,Feet.Z,Move.X,Move.Y,Next.Z-Feet.Z,int(Backward99),double(CueAge));
            }
            ++Blocked;
            if(!Backward99&&Deflect105(Move,Contact104?Outward105:FVector::ZeroVector,Stop101,Shield105,false))break;
            if(Shield105)Ride96.Fx.Rebound99=.32;
            B.Stuck100=.87;B.Skid105=B.YawKick105=B.Speed=B.Reverse99=0.;Speed=FVector::ZeroVector;break;
        }
        Tilt100(Wheels,Next,Slope,Dt/N,Backward99);
        Feet=Next;Done+=Move.Size2D();
    }
    B.Wheel=FMath::Fmod(B.Wheel+(Backward99?-Done:Done)/34.,1485.*2.*UE_DOUBLE_PI);
    // Chain freewheel. Coasting spins only the wheels.
    if(Done>0.&&B.bPedal)
        B.CrankAngle=FMath::Fmod(B.CrankAngle+Done*.01*2.*UE_DOUBLE_PI/B.Drive.Development(),2.*UE_DOUBLE_PI);
    LastGood=Feet;LastGoodView=Look;
    BikeTap100(Dt);
}
