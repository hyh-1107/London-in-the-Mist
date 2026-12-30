#include "Optic198.h"
#include "Gait183.h"
#include "Resident199.h"
#include "Travel198.h"
#include "Camera/CameraTypes.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace Sightline198
{
static double Ease(double X,double A,double B)
{
    const double T=FMath::Clamp((X-A)/(B-A),0.,1.);
    return T*T*T*(10.+T*(6.*T-15.));
}
static void Configure(UPrimitiveComponent* C,USceneComponent* Shelf)
{
    C->SetupAttachment(Shelf);
    C->SetMobility(EComponentMobility::Movable);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetGenerateOverlapEvents(false);
    C->SetCanEverAffectNavigation(false);
    C->SetCastShadow(false);
    C->SetOnlyOwnerSee(true);
    C->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    C->SetVisibility(false);
    C->SetBoundsScale(2.0f);
    C->RegisterComponent();
    C->SetComponentTickEnabled(false);
}
static void CopyMaterials(UMeshComponent* To,UMeshComponent* From)
{
    To->EmptyOverrideMaterials();
    for(int32 Slot=0;Slot<To->GetNumMaterials();++Slot){
        const int Key=From->GetMaterialIndex(To->GetMaterialSlotNames().IsValidIndex(Slot)?To->GetMaterialSlotNames()[Slot]:NAME_None);
        if(auto* M=From->GetMaterial(Key>=0?Key:Slot))To->SetMaterial(Slot,M);
    }
}
}
UOptic198::UOptic198()
{
    PrimaryComponentTick.bCanEverTick=false;
}
void UOptic198::Refit()
{
    ExternalView();
    Model.Empty();
}
bool UOptic198::Prepare()
{
    using namespace Sightline198;
    auto* A=Cast<AWalkStudy183>(GetOwner());
    if(!A||!A->Ready()||!A->GetWorld())return false;
    if(NearRoot&&Model==A->CastId())return true;
    ExternalView();
    const FString Name=TEXT("SK_Palms")+A->CastId();
    USkeletalMesh* Hands=LoadObject<USkeletalMesh>(nullptr,*((A->CastNumber==4?TEXT("/Game/Residents199/"):TEXT("/Game/Motion198/"))+Name+TEXT(".")+Name));
    if(!Hands||Hands->GetSkeleton()!=A->Jacket->GetSkeletalMeshAsset()->GetSkeleton())return false;
    if(!NearRoot){
        NearRoot=NewObject<USceneComponent>(A,NAME_None,RF_Transient);
        NearRoot->SetupAttachment(A->GetRootComponent());
        NearRoot->SetMobility(EComponentMobility::Movable);
        NearRoot->SetCanEverAffectNavigation(false);NearRoot->RegisterComponent();
        Body.SetNum(A->Ensemble.Num());Bike.SetNum(A->Bicycle.Num());
    }
    for(int i=0;i<Body.Num();++i){
        if(i==2||i==3)continue;
        auto* Source=A->Ensemble[i].Get();
        USkeletalMesh* Mesh=i==1?Hands:Source->GetSkeletalMeshAsset();
        if(!Mesh){
            if(Body[i]){Body[i]->SetVisibility(false);Body[i]->SetSkeletalMesh(nullptr);}
            continue;
        }
        if(!Body[i]){
            Body[i]=NewObject<USkeletalMeshComponent>(A,NAME_None,RF_Transient);
            Configure(Body[i],NearRoot);
        }
        auto* C=Body[i].Get();
        C->SetLeaderPoseComponent(nullptr);
        C->SetSkeletalMesh(Mesh); C->ClearMorphTargets();
        C->SetLeaderPoseComponent(A->Jacket,true,false);
        C->SetForcedLOD(1);
        C->SetComponentTickEnabled(false);
        CopyMaterials(C,Source);
    }
    for(int i=0;i<Bike.Num();++i){
        auto* Source=A->Bicycle[i].Get();
        if(!Source->GetStaticMesh())continue;
        if(!Bike[i]){
            Bike[i]=NewObject<UStaticMeshComponent>(A,NAME_None,RF_Transient);
            Configure(Bike[i],NearRoot);
        }
        Bike[i]->SetStaticMesh(Source->GetStaticMesh());
        CopyMaterials(Bike[i],Source);
    }
    Model=A->CastId();bWarm=false;
    return Body[0]&&Body[1]&&Body[5]&&Body[6];
}
void UOptic198::ChangeVisibility(bool Near)
{
    if(bFirst==Near)return;
    auto* A=CastChecked<AWalkStudy183>(GetOwner());
    auto Mode=Near?EFirstPersonPrimitiveType::WorldSpaceRepresentation:EFirstPersonPrimitiveType::None;
    for(auto& Part:A->Ensemble)Part->SetFirstPersonPrimitiveType(Mode);
    if(!Near){
        for(auto& Part:A->Bicycle)Part->SetFirstPersonPrimitiveType(Mode);
        bLocalBike=false;
    }
    for(int i=0;i<Body.Num();++i)
        if(Body[i])Body[i]->SetVisibility(Near&&A->Ensemble[i]->IsVisible()&&Body[i]->GetSkeletalMeshAsset());
    for(int i=0;i<Bike.Num();++i)
        if(Bike[i])Bike[i]->SetVisibility(false);
    bFirst=Near;
}
void UOptic198::ExternalView()
{
    ChangeVisibility(false);bWarm=false;
}
void UOptic198::UpdateLocalRig(AWalkStudy183& A)
{
    static const FName Fold[]={TEXT("CrookL"),TEXT("CrookR"),TEXT("CuffL"),TEXT("CuffR"),TEXT("WindBack"),TEXT("RibL"),TEXT("RibR"),TEXT("Bias")};
    for(auto Key:Fold)Body[0]->SetMorphTarget(Key,A.Jacket->GetMorphTarget(Key));
    for(int i=0;i<Body.Num();++i)if(auto* Part=Body[i].Get()){
        const bool Visible=A.Ensemble[i]->IsVisible()&&Part->GetSkeletalMeshAsset()!=nullptr;
        if(Visible!=Part->IsVisible())Part->SetVisibility(Visible);
        if(!Visible)continue;
        Part->UpdateBounds();Part->MarkRenderDynamicDataDirty();
    }
    // Handoff a nearby parked bicycle at the *same* screen location. It should
    // remain a world prop during the run, then settle into the hands before contact.
    const bool Held=A.bShowBike&&A.Bicycle[0]->IsVisible()&&(A.Current[21]>=362.f||
        A.Current[19]>.0001f||A.Current[22]>.0001f||A.Current[23]>.0001f);
    if(Held!=bLocalBike){
        for(auto& P:A.Bicycle)P->SetFirstPersonPrimitiveType(Held?EFirstPersonPrimitiveType::WorldSpaceRepresentation:EFirstPersonPrimitiveType::None);
        bLocalBike=Held;
    }
    FTransform LocalBike=FTransform::Identity;
    if(Held&&A.Current[21]<409.f){
        const FTransform& Shelf=NearRoot->GetRelativeTransform();
        FTransform Frame;
        Frame.Blend(FTransform::Identity,Shelf,Sightline198::Ease(A.Current[21],362.,409.));
        LocalBike=Frame.GetRelativeTransform(Shelf);
    }
    for(int i=0;i<Bike.Num();++i)if(auto* Part=Bike[i].Get()){
        const bool Visible=Held&&A.Bicycle[i]->IsVisible();
        if(Visible!=Part->IsVisible())Part->SetVisibility(Visible);
        if(Visible)Part->SetRelativeTransform(A.Bicycle[i]->GetRelativeTransform()*LocalBike);
    }
}
FVector UOptic198::LocalPoint(const FVector& In)const
{
    return (NearRoot?NearRoot.Get():GetOwner()->GetRootComponent())->GetComponentTransform().TransformPosition(In);
}
void FOpticView198::Apply(FMinimalViewInfo& Out) const
{
    Out.Location=Eye;Out.Rotation=Rotation;Out.FOV=Out.DesiredFOV=FOV;
    Out.bUseFirstPersonParameters=true;
    Out.PerspectiveNearClipPlane=ClipCm;
    Out.FirstPersonFOV=LayerFOV;Out.FirstPersonScale=LayerScale;
}

bool UOptic198::FirstPerson(const FOpticInput198& Input,FOpticView198& Out)
{
    return FrameRider104(Input,Out,0.);
}

bool UOptic198::FrameRider104(const FOpticInput198& Input,FOpticView198& Out,double HighFront)
{
    using namespace Sightline198;
    if(!Prepare()||Input.WorldRotation.ContainsNaN()||!FMath::IsFinite(Input.FOV)||!FMath::IsFinite(Input.Dt))return false;
    AWalkStudy183& A=*CastChecked<AWalkStudy183>(GetOwner());
    const FTransform& RootFrame=A.GetActorTransform();
    const double Ride=FMath::Clamp(double(A.Current[19]),0.,1.);
    const double Run=FMath::Clamp(double(A.Current[18]),0.,1.);
    const double Moving=1.-FMath::Clamp(double(A.Current[20]),0.,1.);
    const double Female=A.bFinch?1.:0.;
    const double EyeTrack[2][4]={{166.1,167.29,165.28,166.38},{154.7,156.33,153.65,155.27}};
    const auto& Size199=Body199::People[Body199::Index(A.bFinch,A.CastNumber)];
    const double Ref199=EyeTrack[A.bFinch?1:0][A.CastNumber-1];
    const double H=Ref199+Size199.Standing();
    const double RidingH=FMath::Lerp(156.5,151.5,Female)+.48*(Ref199-(A.bFinch?154.7:166.1))+Size199.InSeat();
    const double Dt=FMath::Clamp(double(Input.Dt),0.,.1);
    const double Bob=FMath::Clamp(double(Input.BobAmount),0.,1.);
    const FVector Skull=A.Jacket->GetSocketTransform(TEXT("Head"),RTS_Component).GetLocation();
    const FVector Thorax=A.Jacket->GetSocketTransform(TEXT("Chest"),RTS_Component).GetLocation();
    const double Down=Ease(-Input.WorldRotation.Pitch,23.,85.);
    const double Gate=Ease(A.Current[21],398.,454.)*(1.-Ease(A.Current[21],1140.,1196.));
    const double Transit=Gate*(1.-Ease(Ride,.58,.98));
    const double Ref=FMath::Lerp(H-1.3*Run,RidingH,Ride);
    // Track the transfer across the tube, rejecting the short-stride higher frequency
    // oscillation. Retain all controller rotation. No recursive lag in world space.
    const double Sway=FMath::Clamp(.67*Skull.X+.33*Thorax.X,-5.,5.);
    const double FloatZ=FMath::Clamp(Skull.Z+8.6-Ref-10.*Ride,-7.,7.);
    FVector Target(Sway*.23*Bob,(Skull.Y-6.)*.135*Bob,FloatZ*.235*Bob);
    Target.X=FMath::Lerp(Target.X,.69*Thorax.X+.31*Skull.X,Transit);
    Target.Y=FMath::Lerp(Target.Y,Skull.Y-10.,Transit);
    Target.Z=FMath::Lerp(Target.Z,Skull.Z+8.-Ref,Transit*.72);
    const bool Reset=!bWarm||Input.bReset||Input.Dt>.135f;
    FloatMove=Reset?Target:FMath::Lerp(FloatMove,Target,1.-FMath::Exp(-Dt*(12.+5.*Transit)));
    bWarm=true;
    const FQuat Q=RootFrame.GetRotation();
    const FVector Heading=FRotator(0.,Q.RotateVector(FVector::RightVector).Rotation().Yaw,0.).Vector();
    const FVector Left=FVector::CrossProduct(Heading,FVector::UpVector);
    const FVector Base=Input.bCustomBase?Input.ViewBase:RootFrame.GetLocation();
    const double Grade=FMath::Clamp(double(Input.Grade),-28.,28.);
    const double Landing=FMath::Clamp(double(Input.LandingCm),-7.,7.);
    Out.Eye=Base+Heading*(FMath::Lerp(10.28,8.34,Ride)+FloatMove.Y-Grade*.74*Ride)+Left*FloatMove.X+
        FVector(0.,0.,Ref+FloatMove.Z+Input.HeightCm+Landing);
    Out.Rotation=Input.WorldRotation;Out.Rotation.Roll=0.;
    Out.FOV=FMath::Clamp(Input.FOV,62.f,115.f);
    const double Ratio=FMath::Clamp(double(Input.Aspect),1.25,3.);
    // The foreground uses UE's near depth range and a consistent vertical framing
    // when the horizontal back buffer changes. Camera displacement never feeds locomotion.
    // The high wheel reaches the skyline when framed by the same bar as a road bike.
    // Reproject hands and cycle together in the owner layer; the world FOV,
    // head movement, reflected mesh, collision and rider IK stay exactly as before.
    // Release the offset for a deliberate look down at the crank or a shoulder check.
    const double ScanAngle104=FMath::Abs(FMath::FindDeltaAngleDegrees(Heading.Rotation().Yaw,Out.Rotation.Yaw));
    const double Sight104=FMath::Clamp(HighFront,0.,1.)*Ease(Ride,.08,.96)
        *(1.-Ease(-Out.Rotation.Pitch,9.,60.))*(1.-Ease(ScanAngle104,25.,89.));
    const double VF=FMath::Lerp(61.8+Run*.84,57.84+4.71*Down,Ride)+.19*(Out.FOV-92.)+22.8*Sight104;
    const double HF=2.*FMath::RadiansToDegrees(FMath::Atan(Ratio*FMath::Tan(.5*FMath::DegreesToRadians(VF))));
    Out.LayerFOV=float(FMath::Clamp(HF,68.,126.));
    const double Swap=Ease(A.Current[21],330.,360.)*(1.-Ease(A.Current[21],362.,404.));
    Out.LayerFOV=FMath::Lerp(Out.LayerFOV,Out.FOV,float(Swap));
    Out.LayerScale=float(FMath::Lerp(.646,.54,Ride)+.112*Down);
    // Position the proxy eye in front of the garment and let it follow the rider's
    // shoulders as they move past the saddle. This has no effect on world movement.
    const double Rise=FMath::Clamp((Thorax.Y-2.)/19.,0.,1.);
    const double NearMount=Ease(A.Current[21],415.,498.)*(1.-Ease(A.Current[21],1080.,1174.));
    const double Over=FMath::Max(Ride,NearMount);
    const double Reach=FMath::Clamp((Thorax.Y+1.)*.918,0.,23.);
    const double Clavicle=FMath::Lerp(12.8,11.7,Female);
    const double ShoeClear=A.bFinch?(A.CastNumber==2?27.:22.):(A.CastNumber==1?33.:26.);
    const double Scan=Ease(FMath::Abs(FMath::FindDeltaAngleDegrees(Heading.Rotation().Yaw,Out.Rotation.Yaw)),21.,59.)*Ride*(1.-.75*Down);
    // Follow the measured outer edge of each high collar at all lean angles.
    // A topcoat, looped scarf and raised storm hood have very different profiles.
    const double Edge[2][4]={{4.22,8.45,6.27,4.37},{4.15,2.31,7.22,3.47}};
    const double Band=Edge[A.bFinch?1:0][A.CastNumber-1]*(1.-Down);
    const double StrollEye=9.4+1.12*Run+ShoeClear*Down+FloatMove.Y+.48*Band;
    const double RacingEye=Clavicle+Reach+3.*Rise+Down*(17.3+2.7*Rise)+Band;
    const double VY=3.4*Scan-3.1*Rise*Ride*(1.-Down)+FMath::Lerp(StrollEye,RacingEye,Over);
    const double VZ=6.5*Scan+.265*Band*Over+FMath::Lerp(H-1.61*Run+FloatMove.Z,151.45-4.02*Female+Rise*4.5+Size199.InSeat(),Ride);
    const double VX=FMath::Lerp(FloatMove.X,.76*Thorax.X+.24*Skull.X,Transit*Over);
    const double Gaze=FMath::Clamp((-Out.Rotation.Pitch-4.)/85.,0.,1.);
    const double Leading=(1.-Ease(Gaze,.0,.32))*(15.65*FMath::Max(0.,Moving-Run)+8.72*Female*Run);
    // The original upward framing was 33–42 degrees during a sprint.
    // Keep a little motion in the lower corners while preserving a full look down.
    const double Compact=FMath::SmoothStep(.04,.98,Run)*(1.-Ease(-Out.Rotation.Pitch,12.,61.))*(1.-Over);
    const double FootLift=(27.8*Moving+5.34*Run+Leading-Compact*(4.74+2.27*Female))*(1.-Gaze)*(1.-.26*Down);
    // Project the same bar clamp instead of estimating rider pitch from cadence.
    // On a level view it sits at 80% of image height even out of the saddle.
    const FVector Grip=A.MotionDriver&&A.MotionDriver->Live()?A.MotionDriver->BarCentre():FVector(0.,42.65,103.1);
    const double StemLine=FMath::RadiansToDegrees(FMath::Atan2(VZ-Grip.Z,Grip.Y-(VY-Down*(17.3+2.7*Rise))));
    const double Framing104=FMath::Tan(.5*FMath::DegreesToRadians(VF));
    const double Canvas104=Sight104>0.?FMath::Min(Framing104,FMath::Tan(FMath::DegreesToRadians(63.))/Ratio):Framing104;
    const double BarDrop=FMath::RadiansToDegrees(FMath::Atan((.605+.225*Sight104)*Canvas104));
    const double Looking=FMath::Clamp(-Out.Rotation.Pitch/88.,0.,1.);
    const double RideLift=FMath::Lerp(StemLine-BarDrop,4.86-Rise*.83,Looking);
    const double ReachUp=Ease(A.Current[21],382.,444.)*(1.-Ease(A.Current[21],1130.,1210.));
    const double WalkingLift=FMath::Lerp(FootLift,16.7*(1.-.92*Gaze),ReachUp);
    Out.PitchLift=float(FMath::Lerp(WalkingLift,RideLift,Ride));
    FVector Centre(VX,VY,VZ+.29*Landing);
    const FQuat Lift(FVector::ForwardVector,FMath::DegreesToRadians(double(Out.PitchLift)));
    const FQuat Flat=FRotator(0.,Heading.Rotation().Yaw-90.,0.).Quaternion();
    const FQuat DampTilt=FQuat::Slerp(Q,Flat,.74*Ride).GetNormalized();
    const FQuat Accented=(Q.Inverse()*DampTilt*Lift).GetNormalized();
    const FVector EyeRel=RootFrame.InverseTransformPosition(Out.Eye);
    NearRoot->SetRelativeTransform(FTransform(Accented,EyeRel-Accented.RotateVector(Centre)));
    ChangeVisibility(true);UpdateLocalRig(A);
    return !(Out.Eye.ContainsNaN()||Accented.ContainsNaN());
}
