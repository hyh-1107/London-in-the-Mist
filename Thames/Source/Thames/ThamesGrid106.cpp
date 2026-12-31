#include "ThamesWalker.h"
#include "ThamesEvents96.h"
#include "ThamesSound.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/CameraTypes.h"
#include "CollisionShape.h"
#include "ProceduralMeshComponent.h"

void AThamesWalker::StageCamera106(FMinimalViewInfo& Out)
{
    const auto& C=Ride96;
    if(!C.Touring106()||bWaiting||Stay96.Open()||UI.bTitle)return;
    const auto& Road=C.Meta().Road;
    const FVector X=(Road.Sample(245.)-Road.Sample(0.)).GetSafeNormal2D();
    const FVector Y=FVector::UpVector^X;
    const FVector Z=FVector::UpVector;
    const double T=C.Presentation106;
    const bool Solo=C.Format==0;
    FVector Eye,Target;
    // A low reverse dolly at the front row, a travelling camera across
    // the player's cranks, then a wide sweep onto the start straight.
    double F=64.;
    if(T<1.8)
    {
        const double A=T/1.8;
        const double Bearing=FMath::Lerp(-.58,.39,A);
        const double Range=(Solo?496.:929.)-A*(Solo?112.:136.);
        Eye=Feet+(X*FMath::Cos(Bearing)+Y*FMath::Sin(Bearing))*Range+Z*(133.-A*66.);
        Target=Feet+X*(Solo?0.:149.)+Z*(89.+A*12.);
        F=58.+A*6.;
    }
    else if(T<3.36)
    {
        const double A=(T-1.8)/1.56;
        const double Theta=FMath::Lerp(1.05,2.08,A);
        Eye=Feet+(X*FMath::Cos(Theta)+Y*FMath::Sin(Theta))*(372.+14.*A)+Z*(50.+87.*A);
        Target=Feet+X*(26.-45.*A)+Z*(77.+12.*A);
        F=61.-1.5*A;
    }
    else
    {
        const double A=FMath::SmoothStep(3.36,ThamesCircuit96::FCircuit::OrbitSeconds106,T);
        const double Theta=FMath::Lerp(3.85,UE_DOUBLE_PI,A);
        Eye=Feet+(X*FMath::Cos(Theta)+Y*FMath::Sin(Theta))*FMath::Lerp(Solo?601.:890.,436.,A)+Z*(497.-269.*A);
        Target=Feet+X*(86.+233.*A)+Z*(67.+44.*A);
        F=65.+6.*A;
    }
    FHitResult Clip;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(Thames_GridCamera),true,this);
    const FVector Aim=Feet+Z*108.;
    if(GetWorld()->SweepSingleByChannel(Clip,Aim,Eye,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(14.f),Params))
    {
        Eye=Aim+(Eye-Aim)*FMath::Clamp(double(Clip.Time)-.018,.025,1.);
        if(FVector::DistSquared(Eye,Aim)<FMath::Square(131.))
        {
            Eye=Feet-X*278.+Z*233.;
            Target=Aim+X*58.;
        }
    }
    Out.Location=Eye;
    Out.Rotation=(Target-Eye).Rotation();
    Out.FOV=Out.DesiredFOV=F;
    Out.OffCenterProjectionOffset=FVector2D::ZeroVector;
}
void AThamesWalker::TickLights106(int Stage)
{
    if(!RaceKit98)return;
    // Channels 0 and 1 are the fixed road furniture and its reflector strips.
    for(int I=0;I<4;++I)
        if(RaceKit98->GetNumSections()>I+2)
            RaceKit98->SetMeshSectionVisible(I+2,I==3?Stage==3:(Stage>=I&&Stage<3));
}
void AThamesWalker::Countdown106(double Dt)
{
    using namespace ThamesCircuit96;
    auto& C=Ride96;
    C.Wait106+=Dt;
    int Ready=0;
    if(C.Format)for(const auto& A:C.Pack)Ready+=int(A.Visible);
    if(C.Format&&Ready<4&&C.Wait106<2.25)return;
    if(UI.bReduced100)C.Presentation106=FMath::Max(C.Presentation106,FCircuit::OrbitSeconds106);
    const double T=C.Presentation106;
    C.Presentation106=FMath::Min(FCircuit::Go106,T+FMath::Min(.1,Dt));
    const double Roll=C.Presentation106-FCircuit::OrbitSeconds106;
    const int Stage=Roll<0.?(C.Presentation106<1.8?-4:C.Presentation106<3.36?-3:-2):
        C.Presentation106>=FCircuit::Go106?4:FMath::Min(3,FMath::FloorToInt(Roll));
    if(C.Cue106!=Stage)
    {
        C.Cue106=Stage;
        if(Stage<=0)
            if(auto* PC=Cast<APlayerController>(Controller))if(PC->PlayerCameraManager)
                PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        if(Stage>=0)TickLights106(Stage);
        if(Ambience&&Stage>=0&&Stage!=3)Ambience->GridCue106(Stage==4);
        THAMES_EVENT96(Display,TEXT("R106 signal course=%d stage=%d clock=%.4f riders=%d x=%.1f y=%.1f speed=%.2f time=%.6f"),C.Course+1,Stage,C.Presentation106,Ready,Feet.X,Feet.Y,Life.Rig.Bike.Speed,C.Time);
    }
    if(Stage==4)
    {
        C.Pulse106=.94;
        if(!C.Format)C.Tape.Add(FVector4(Feet,0.));
        C.Phase=EPhase::Run;
    }
}
