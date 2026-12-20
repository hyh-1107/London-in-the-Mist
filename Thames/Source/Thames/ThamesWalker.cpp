#include "ThamesWalker.h"
#include "ThamesKensington.h"
#include "ThamesWalkPacing.h"
#include "ThamesSound.h"
#include "ThamesDistrict.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWindow.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "WorldPartition/WorldPartitionSubsystem.h"
#include "InputCoreTypes.h"
#include "UnrealClient.h"
#include "Kismet/KismetSystemLibrary.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Misc/FileHelper.h"
#include "Misc/App.h"
#include "HAL/PlatformMisc.h"

AThamesGameMode::AThamesGameMode()
{
    DefaultPawnClass=AThamesWalker::StaticClass();
    HUDClass=AThamesHUD::StaticClass();
}
AThamesWalker::AThamesWalker()
{
    auto* Origin=CreateDefaultSubobject<USceneComponent>(TEXT("Walker"));
    SetRootComponent(Origin);
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PrePhysics;
    bUseControllerRotationPitch=false;bUseControllerRotationRoll=false;bUseControllerRotationYaw=false;
    AutoPossessPlayer=EAutoReceiveInput::Disabled;
    BaseEyeHeight=168.2f;
}
void AThamesWalker::BeginPlay()
{
    Super::BeginPlay();
    if(GetWorld()->WorldType==EWorldType::Game)
        if(auto* Viewport=GetWorld()->GetGameViewport())
            if(auto Window=Viewport->GetWindow())
                Window->SetTitle(FText::FromString(TEXT("雾岸伦敦   |   London in the Mist")));
    Feet=GetActorLocation()-FVector(0,0,90);
    Body=Feet;Look=GetActorRotation();CurrentEye=Feet.Z+EyeHeight;
    CameraPosition=Feet+FVector(0,0,EyeHeight);Lead=Trail=CameraPosition;
    if(auto* W=GetWorld()->GetSubsystem<UWorldPartitionSubsystem>())W->RegisterStreamingSourceProvider(this);
}
void AThamesWalker::Initialise(APlayerController* PC)
{
    bBooted=true;
    PC->bShowMouseCursor=false;
    PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    if(PC->PlayerCameraManager)
    {
        PC->PlayerCameraManager->ViewPitchMin=-88.5f;PC->PlayerCameraManager->ViewPitchMax=88.5f;
    }
    Options.Read();
    bFirstPersonBody=!FParse::Param(FCommandLine::Get(),TEXT("THNoFirstPersonBody"));
    bStagedStreaming=!FParse::Param(FCommandLine::Get(),TEXT("THLegacyStreaming"));
    bBatch=Options.bTest;
    if(bBatch && bStagedStreaming)
    {
        FParse::Value(FCommandLine::Get(),TEXT("THWalkProbe="),WalkProbeRadius);
        if(WalkProbeRadius!=16 && WalkProbeRadius!=181)WalkProbeRadius=0;
    }
    FParse::Value(FCommandLine::Get(),TEXT("THFolder="),RecordPath);
    if(!RecordPath.IsEmpty()){FPaths::NormalizeDirectoryName(RecordPath);IFileManager::Get().MakeDirectory(*RecordPath,true);}
    const bool bOpenMenu=(!bBatch||FParse::Param(FCommandLine::Get(),TEXT("THWelcome")))&&
        !FParse::Param(FCommandLine::Get(),TEXT("THMap"))&&!FParse::Param(FCommandLine::Get(),TEXT("THDirect"));
    if(bOpenMenu){Options.BeforeTitle=Options.Weather;Options.Weather=3;}
    Options.Apply(PC,!Options.bScreenSet);
    Meter.Begin(GetWorld(),Options,RecordPath);
    bContent=Survey.Open()&&Life.Open(GetWorld(),Options);
    if(!bContent)
    {
        UE_LOG(LogTemp,Error,TEXT("THAMES could not initialise the London scene."));
        Hint=TEXT("资源无法打开，请检查完整运行目录");HintTime=9999;return;
    }
    Route=Survey.bPilot?10:14;
    if(Route>=Survey.Routes.Num())Route=13;
    LastGood=Survey.bPilot?FVector(-21510,-33820,466):FVector(27410,-4540,1184);
    LastGoodView=Survey.bPilot?FRotator(0,67.58,0):FRotator(0,193.78,0);
    Kensington=MakeShared<FThamesKensington>();
    if(Survey.bPilot||!Kensington->Open())Kensington.Reset();
    else
    {
        WestChart=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Kensington/T_Chart.T_Chart"));
        if(!WestChart)Kensington.Reset();
        else
        {
            if(!Life.OpenWestStreets())UE_LOG(LogTemp,Warning,TEXT("THAMES_WEST_LIFE catalogue missing or invalid"));
            // Append only after the entire optional sheet loads. Original route IDs stay stable.
            for(auto& Guide:Kensington->Guides)
            {
                Guide.Name=FString::Printf(TEXT("%02d • %s"),Survey.Routes.Num()+1,*Guide.Name);
                Survey.Routes.Add(MoveTemp(Guide));
            }
            Kensington->Guides.Reset();
        }
    }
    BootTest();
    int32 Destination=0;
    if(Kensington&&FParse::Value(FCommandLine::Get(),TEXT("THKensington="),Destination)
        &&Destination>=1&&Destination<=Kensington->Stops.Num())
        GoToLocation(PC,ThamesLocalGuide::GalleryCount+Destination-1);
    if(FPlatformProperties::RequiresCookedData()&&bStagedStreaming&&!Survey.bPilot&&!WalkProbeRadius&&!MeshProbe&&
        !FParse::Param(FCommandLine::Get(),TEXT("THNoWalkPacing")))
        WalkPacing=MakeShared<FThamesWalkPacing>(bBatch&&FParse::Param(FCommandLine::Get(),TEXT("THCellEvents")));
    if(FParse::Param(FCommandLine::Get(),TEXT("THMap")))ShowPlan(PC,true);
    if(bMovie||!FParse::Param(FCommandLine::Get(),TEXT("NoSound")))
    {
        Ambience=NewObject<UThamesSound>(this,NAME_None,RF_Transient);
        Ambience->SetupAttachment(GetRootComponent());
        Ambience->RegisterComponent();
        if(!Ambience->Open(Life,bMovie))UE_LOG(LogTemp,Warning,TEXT("THAMES_SOUND sound bank not present"));
    }
    if(!bWaiting)TeleportLens(Survey.bPilot?212:1,false);
    if(Options.bThird&&bStand){LensShift=FVector2D::ZeroVector;GoalFov=72;Look.Pitch=-7;}
    IntroTime=bNoHud?0:7.2f;
    if(!bNoHud){ReadInk();LoadJournal();if(UI.bMini&&!bBatch)PrepareAtlas();}
    if(bOpenMenu)Welcome(PC,true);
}
void AThamesWalker::EndPlay(const EEndPlayReason::Type Reason)
{
    if(auto* W=GetWorld()->GetSubsystem<UWorldPartitionSubsystem>())W->UnregisterStreamingSourceProvider(this);
    CloseQuery(Cast<APlayerController>(Controller));
    if(Ambience)Ambience->Release();
    MeshProbe.Reset();
    Kensington.Reset();
    WalkPacing.Reset();
    Life.Close();Meter.Close();
    Super::EndPlay(Reason);
}
bool AThamesWalker::GetStreamingSources(TArray<FWorldPartitionStreamingSource>& Out) const
{
    if(!bBooted||!bContent)return false;
    auto Add=[&](FName Id,FVector P,EStreamingSourcePriority Pri, EStreamingSourceTargetState State=EStreamingSourceTargetState::Activated)
    {
        auto& T=Out.Emplace_GetRef(Id,P,Look,State,false,Pri,false);
        T.bUseVelocityContributionToCellsSorting=true;
    };
    Add(TEXT("Thames_View"),CameraPosition,EStreamingSourcePriority::High);
    // Keep the full near field (including collision). Let WP order and cancel speculative IO.
    const bool Stage=bStagedStreaming && !bCamera && !bFlying && !Riding();
    if(FVector::DistSquared2D(CameraPosition,Lead)>22500)
    {
        if(Stage)
        {
            Add(TEXT("Thames_Next"),FMath::Lerp(CameraPosition,Lead,.4),EStreamingSourcePriority::Normal);
            Add(TEXT("Thames_Ahead"),Lead,EStreamingSourcePriority::Normal,EStreamingSourceTargetState::Loaded);
            // Experiment only. Both probes reach 8 m beyond the Pedestrian horizon.
            // The small disk separates contacts at a shared corner. Neither replaces
            // a normal source or activates collision ahead of the player.
            if(WalkProbeRadius && FVector::DistSquared2D(CameraPosition,Lead)>FMath::Square(3000.))
            {
                const FVector Direction=(Lead-CameraPosition).GetSafeNormal2D();
                const FVector Centre=Lead+Direction*((181+8-WalkProbeRadius)*100.);
                Add(TEXT("Thames_WalkProbe"),Centre,EStreamingSourcePriority::Low,EStreamingSourceTargetState::Loaded);
                auto& Probe=Out.Last();
                Probe.TargetBehavior=EStreamingSourceTargetBehavior::Include;
                Probe.TargetGrids.Add(TEXT("Pedestrian"));
                auto& Shape=Probe.Shapes.AddDefaulted_GetRef();
                Shape.bUseGridLoadingRange=false;
                Shape.Radius=WalkProbeRadius*100.f;
            }
        }
        else Add(TEXT("Thames_Ahead"),Lead,EStreamingSourcePriority::Normal);
    }
    if(FVector::DistSquared2D(CameraPosition,Trail)>250000)
        Add(TEXT("Thames_Back"),Trail,EStreamingSourcePriority::Low,
            Stage?EStreamingSourceTargetState::Loaded:EStreamingSourceTargetState::Activated);
    return true;
}
void AThamesWalker::CalcCamera(float Delta,FMinimalViewInfo& Out)
{
    Out.Location=CameraPosition;Out.Rotation=Look;
    Out.FOV=Fov;Out.DesiredFOV=Fov;
    Out.bConstrainAspectRatio=false;
    Out.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
    const double Aspect=Options.Output.Y>0?double(Options.Output.X)/Options.Output.Y:1.6;
    Out.AspectRatio=Aspect;
    Out.OffCenterProjectionOffset=FVector2D(LensShift.X*2.,LensShift.Y*2.*Aspect);
    if(UI.bTitle)
    {
        // From the Golden Jubilee Bridge. Same live water, boats, fog and moving Eye as the walk.
        Out.Location=FVector(26700,-3700,1880);
        Out.Rotation=FRotator(4.06,141.3+1.24*FMath::Sin(UI.Time*.049),0);
        Out.OffCenterProjectionOffset=FVector2D::ZeroVector;
        Out.FOV=Out.DesiredFOV=81.5f;
    }
    Out.PostProcessBlendWeight=0;
}
bool AThamesWalker::CheckStreaming()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_CheckStreaming);
    auto* Partition=GetWorld()->GetSubsystem<UWorldPartitionSubsystem>();
    return !Partition||Partition->IsStreamingCompleted(this);
}
void AThamesWalker::Preload(const FVector& P,bool bRequireGround)
{
    if(Riding())Leave(false);
    StopJump();
    bTubeTransfer=false;
    bStop=false;bWaiting=true;bStand=bRequireGround;bStreaming=true;TravelTimer=0;WaitTicks=0;
    Steady=0;LandingWait=0;Speed=TravelDirection=FVector::ZeroVector;
    LatchedSpeed=0;
    Life.PlayerGait={};
    Slide={};
    SlideHeading=FVector::ZeroVector;
    Feet=P;Body=P;CurrentEye=Feet.Z+EyeHeight;
    CameraPosition=Feet+FVector(0,0,EyeHeight);
    Lead=Trail=CameraPosition;PredictionScale=.65f;
    SetActorLocation(Feet,false,nullptr,ETeleportType::TeleportPhysics);
    bFirst=true;AvatarYaw=Look.Yaw;FollowArm=325;
    if(auto* PC=Cast<APlayerController>(Controller))if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}
void AThamesWalker::IsReady(float Delta)
{
    if(!bWaiting)return;
    TravelTimer+=Delta;WaitTicks++;
    if(WaitTicks<3)return;
    const bool West=Kensington&&FThamesKensington::West(Feet)&&bStand;
    if(West&&!Kensington->Ready)
    {
        bStreaming=true;Steady=0;
        if(!Kensington->Failed&&TravelTimer<45.f)return;
        UE_LOG(LogTemp,Error,TEXT("Kensington arrival failed at %s"),*Feet.ToString());
        if(bBatch){GroundMiss++;FinishTest(false);return;}
        Visit(0);Notify(TEXT("肯辛顿分块未就绪，已返回金禧步行桥"),5);return;
    }
    bStreaming=!CheckStreaming();
    if(bStreaming||!Life.Ready())
    {
        Steady=0;
        if(bTubeTransfer)
        {
            if(TravelTimer<45.f)return;
            UE_LOG(LogTemp,Error,TEXT("Tube streaming timed out at %s"),*Feet.ToString());
            if(bBatch){GroundMiss++;FinishTest(false);return;}
            Visit(0);Notify(TEXT("地铁站未就绪，已返回金禧步行桥"),5);return;
        }
        if(TravelTimer<19)return;
    }
    Steady+=Delta;
    if(Steady<.1f&&WaitTicks<8)return;
    if(bStand)
    {
        FVector Contact;
        if(!Floor(Feet,Contact,false)||!CanStand(Contact))
        {
            if(TravelTimer<2.3f)return;
            if(FootTargets.Num())
            {
                UE_LOG(LogTemp,Error,TEXT("THAMES_FOOT_TEST unsafe arrival %s"),*Feet.ToString());
                GroundMiss++;FinishTest(false);return;
            }
            if(West||bTubeTransfer)
            {
                UE_LOG(LogTemp,Error,TEXT("Unsafe district arrival at %s"),*Feet.ToString());
                if(bBatch){GroundMiss++;FinishTest(false);return;}
                Visit(0);Notify(TEXT("落脚处无法站立，已返回金禧步行桥"),5);return;
            }
            if(bPlaceTest)
            {
                UE_LOG(LogTemp,Error,TEXT("THAMES unsafe map point %d"),ShotIndex+1);GroundMiss++;FinishTest(false);return;
            }
            if(bTour)
            {
                UE_LOG(LogTemp,Warning,TEXT("THAMES route %d missing start floor at %s"),Route+1,*Feet.ToString());
                GroundMiss++;
                if(bTourTest){FinishTest(false);return;}
                bTour=false;
            }
            bFlying=true;bCamera=true;bStand=false;
            Notify(TEXT("机位位于步道外，已切换到摄影飞行"));
        }
        else
        {
            Feet=Contact;LastGood=Feet;LastGoodView=Look;CurrentEye=Feet.Z+EyeHeight;Body=Feet;
        }
    }
    bTubeTransfer=false;
    bWaiting=false;FadeTime=bBatch?0:.43f;
    SetRouteStatus(TEXT("READY"));
}
bool AThamesWalker::Ray(const FVector& A,const FVector& B,FHitResult& Hit) const
{
    FCollisionQueryParams P(SCENE_QUERY_STAT(Thames_Contact),true,this);
    P.bReturnPhysicalMaterial=false;P.bReturnFaceIndex=false;
    return GetWorld()->LineTraceSingleByChannel(Hit,A,B,ECC_Visibility,P);
}
bool AThamesWalker::Floor(const FVector& P,FVector& Contact,bool bDeep,FVector* Surface) const
{
    static const FVector Offsets[]={FVector(0),FVector(8.9,0,0),FVector(-8.9,0,0),FVector(0,8.9,0),FVector(0,-8.9,0)};
    for(auto& Offset:Offsets)
    {
        FHitResult Hit;
        const FVector A=P+Offset+FVector(0,0,28.4);
        if(Ray(A,A-FVector(0,0,bDeep?1422:63.1),Hit)&&FMath::Abs(Hit.ImpactNormal.Z)>.591)
        {
            Contact=FVector(P.X,P.Y,Hit.ImpactPoint.Z);
            if(Surface)*Surface=Hit.ImpactNormal;
            return true;
        }
    }
    return false;
}
bool AThamesWalker::CanStand(const FVector& P) const
{
    FHitResult Hit;
    return !Ray(P+FVector(0,0,31.9),P+FVector(0,0,EyeHeight+19.7),Hit);
}
bool AThamesWalker::Step(const FVector& P,const FVector& D,FVector& Result,FVector* Surface) const
{
    if(D.IsNearlyZero(.0001)){Result=P;return true;}
    if(!Life.Shops.IsEmpty()&&Life.DoorBlocks(P,P+D))return false;
    const FVector Unit=D.GetSafeNormal2D();
    const FVector Right(-Unit.Y,Unit.X,0);
    const double Size=D.Size2D();
    // A real capsule catches narrow poles and gaps between railing pickets.
    // Keep the lower contact above the 28 cm step tolerance.
    const float Radius=15.f, Half=74.f;
    const FVector Start=P+FVector(0,0,104.);
    FHitResult BodyHit;
    if(GetWorld()->SweepSingleByChannel(BodyHit,Start,Start+D,FQuat::Identity,ECC_Visibility,
        FCollisionShape::MakeCapsule(Radius,Half),FCollisionQueryParams(SCENE_QUERY_STAT(Thames_Capsule),true,this)))
    {
        if(!BodyHit.bStartPenetrating||FVector::DotProduct(BodyHit.Normal,Unit)<-.04)return false;
    }
    const double Heights[4]={30.7,70.9,107.7,EyeHeight};
    for(double H:Heights)for(double Offset:{-14.5,14.5})
    {
        FHitResult Hit;
        const FVector A=P+Right*Offset+FVector(0,0,H);
        if(Ray(A,A+Unit*(Size+(H<42?1.7:17.)),Hit))return false;
    }
    if(!Floor(P+D,Result,false,Surface)||FMath::Abs(Result.Z-P.Z)>28.03)return false;
    return CanStand(Result);
}
void AThamesWalker::Walk(const FVector& Move)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_ShoulderSweep);
    const int Substeps=FMath::Clamp(FMath::CeilToInt(Move.Size()/11.f),1,24);
    FVector D=Move/Substeps;
    for(int n=0;n<Substeps;n++)
    {
        FVector Q;
        GroundChecks++;
        if(Step(Feet,D,Q)&&!Life.TrafficAhead(Feet,Q)){Feet=Q;continue;}
        Blocked++;
        bool Moved=false;
        // Slide along a wall or railing without increasing the requested walking speed.
        const FVector Forward=D.GetSafeNormal2D();
        FVector Trial[4]={FVector(D.X,0,0),FVector(0,D.Y,0),D.RotateAngleAxis(41.,FVector::UpVector)*.67,D.RotateAngleAxis(-41.,FVector::UpVector)*.67};
        if(FMath::Abs(D.X)<FMath::Abs(D.Y))Swap(Trial[0],Trial[1]);
        for(const FVector& T:Trial)if(T.Size2D()>.08&&FVector::DotProduct(T,Forward)>.05&&Step(Feet,T,Q)&&!Life.TrafficAhead(Feet,Q))
        {
            Feet=Q;Moved=true;break;
        }
        if(!Moved){Speed=FVector::ZeroVector;break;}
    }
    LastGood=Feet;LastGoodView=Look;
}
int AThamesWalker::PickRoute(double* Entry) const
{
    int R=0;double Best=DBL_MAX,Offset=0;
    for(int i=0;i<Survey.Routes.Num();++i)
    {
        double Dist=0;double Where=Survey.Routes[i].Nearest(Feet,&Dist);
        if(Dist<Best-.1){Best=Dist;R=i;Offset=Where;}
    }
    if(Entry)*Entry=Offset;
    return R;
}
void AThamesWalker::ReturnOnFoot()
{
    FVector Landing;
    if(Floor(Feet,Landing,true)&&CanStand(Landing))Feet=Landing;
    else{Feet=LastGood;Look=LastGoodView;}
    bCamera=bFlying=bTour=false;
    LensShift=FVector2D::ZeroVector;Look.Roll=0;GoalFov=76;
    Preload(Feet,true);
}
void AThamesWalker::TeleportLens(int Number,bool bFixed)
{
    Lens=FMath::Clamp(Number-1,0,Survey.Lenses.Num()-1);
    auto& Cam=Survey.Lenses[Lens];
    bCamera=bFixed;bFlying=bFixed;bTour=false;
    Look=Cam.Q.Rotator();Fov=GoalFov=Cam.Fov;LensShift=Cam.Shift;
    FVector P=Cam.Centre-FVector(0,0,EyeHeight);
    if(Cam.bAboard)P+=Life.SeatOffset(Cam.Capsule);
    Preload(P,!bFixed);
    if(bFixed)Notify(FString::Printf(TEXT("%03d    %s"),Cam.Number,*Cam.Name),3);
}
void AThamesWalker::EnterTour(int Number,double StartMetres)
{
    Route=FMath::Clamp(Number-1,0,Survey.Routes.Num()-1);
    const auto& Path=Survey.Routes[Route];
    RouteAt=FMath::Clamp(StartMetres*100,0.,Path.Length());RouteSign=1;
    bCamera=bFlying=false;bTour=true;bStop=false;
    TourYaw=TourPitch=0;LookAge=0;
    auto K=Path.Sample(RouteAt);
    Look=K.Tangent.Rotation();Look.Pitch=-2.f;AvatarYaw=Look.Yaw;
    LensShift=FVector2D::ZeroVector;Fov=GoalFov=78;
    Preload(K.Feet,true);
    Notify(Path.Name,3.5f);
}
void AThamesWalker::Travel(float Delta)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_Guide);
    if(!bTour||bStop)return;
    const auto& Path=Survey.Routes[Route];
    const double AdvanceCm=PathSpeed*Delta*RouteSign;
    const int Count=FMath::Clamp(FMath::CeilToInt(FMath::Abs(AdvanceCm)/13.),1,112);
    for(int i=0;i<Count;++i)
    {
        double S=FMath::Clamp(RouteAt+AdvanceCm/Count,0.,Path.Length());
        auto K=Path.Sample(S);
        FVector Contact;
        GroundChecks++;
        bool Ground=Floor(K.Feet,Contact)&&FMath::Abs(Contact.Z-K.Feet.Z)<28.05&&CanStand(Contact);
        if(!Ground)
        {
            GroundMiss++;LandingWait+=Delta;
            if(LandingWait>.95f||GroundMiss<3)
            {
                UE_LOG(LogTemp,Warning,TEXT("GROUND_STOP %02d s=%.3f xyz=%s loading=%d"),Route+1,S*.01,*K.Feet.ToString(),bStreaming);
            }
            if(LandingWait>1.1f)
            {
                if(bTourTest)FinishTest(false);
                else{bTour=false;Notify(TEXT("前方步道尚未载入，已停在安全位置"));}
            }
            return;
        }
        // Wait at an occupied crossing, keeping a continuous connection to
        // the last loaded footpath. Moving actors are managed independently
        // from the static collision mesh used by the geometry audit.
        if(Life.TrafficAhead(Feet,Contact))return;
        if(bGroundAudit)
        {
            FVector Q;
            if(!Step(Feet,FVector(K.Feet.X-Feet.X,K.Feet.Y-Feet.Y,0),Q))
            {
                Blocked++;
                if(Blocked<20||Blocked%100==0)UE_LOG(LogTemp,Warning,TEXT("SHOULDER_HIT route %d at %.3f"),Route+1,S/100.);
            }
        }
        LandingWait=0;Travelled+=FMath::Abs(S-RouteAt);
        Feet=Contact;RouteAt=S;LastGood=Feet;LastGoodView=Look;
        if(RouteAt<=0||RouteAt>=Path.Length())
        {
            CurrentLeg++;
            SetRouteStatus(TEXT("ROUTE_END"));
            if(bTourTest||bReturn)
            {
                RouteSign*=-1;Meter.Leg=CurrentLeg;
            }
            else{bTour=false;Notify(TEXT("导览到达终点，已切换为自由行走"));}
            break;
        }
    }
    auto Front=Path.Sample(RouteAt+RouteSign*361.);
    auto Behind=Path.Sample(RouteAt-RouteSign*63.);
    auto Heading=(Front.Feet-Behind.Feet).GetSafeNormal2D();
    if(!Heading.IsNearlyZero())AvatarYaw=FMath::FixedTurn(AvatarYaw,Heading.Rotation().Yaw,Delta*183.f);
    LookAge+=Delta;
    if(LookAge>3.f)
    {
        TourYaw=FMath::FInterpTo(TourYaw,0,Delta,1.84f);TourPitch=FMath::FInterpTo(TourPitch,0,Delta,1.84f);
    }
    float Offset=0,Pitch=0;
    if(bSpin&&TestAge>0&&SpinInterval>0)
    {
        double Age=FMath::Fmod(TestAge,SpinInterval);
        auto S=[](double V){V=FMath::Clamp(V,0.,1.);return V*V*(3.-2.*V);};
        Offset=float(176.*(S((Age-3.2)/.37)-S((Age-4.38)/.42))-78.*(S((Age-7.3)/.82)-S((Age-10.2)/.92)));
        Pitch=float(18.*(S((Age-7.3)/.82)-S((Age-10.2)/.92)));
    }
    const float BaseYaw=Look.Yaw-TourYaw;
    Look=FRotator(FMath::Clamp(-1.9f+TourPitch+Pitch,-85.f,85.f),FMath::FixedTurn(BaseYaw,AvatarYaw+Offset,Delta*(bSpin?813.f:144.f))+TourYaw,0);
    TravelDirection=Heading;
}

FString AThamesWalker::SkyTitle() const
{
    static const TCHAR* Names[]={TEXT("雨后阴天"),TEXT("晨雾"),TEXT("落日"),TEXT("蓝调时刻"),TEXT("夜雨"),TEXT("晴日")};
    return Names[FMath::Clamp(Options.Weather-1,0,5)];
}
void AThamesWalker::Notify(const FString& Message,float Duration)
{
    Hint=Message;HintTime=Duration;
}
void AThamesWalker::RefreshSettings(APlayerController* PC,bool Resize)
{
    Options.Apply(PC,Resize);
    Life.SetWeather();
    Options.Write();
    Notify(FString::Printf(TEXT("%s   /   %s   /   %s"),Options.Quality?TEXT("摄影"):TEXT("漫游"),*Options.ResolveName(),Options.bUsingFG?TEXT("帧生成 2×"):TEXT("原始帧")));
}
void AThamesWalker::SetWeather(int Sky)
{
    QueuedWeather=FMath::Clamp(Sky,1,6);
    if(!Life.PrepareWeather(QueuedWeather))return;
    Options.Weather=QueuedWeather;QueuedWeather=0;
    Life.SetWeather();Options.Write();Notify(SkyTitle());
}
void AThamesWalker::UpdateInput(APlayerController* PC,float Delta)
{
    if((bNoHud||bBatch)&&!bKeyTest&&!bPanelTest&&!bRehearsal)return;
    auto Down=[PC](FKey K){return PC->IsInputKeyDown(K);};
    if(bTubeTransfer)return;
    if(bAtlas){MapKeys(PC);return;}
    if(UI.bTitle&&bWaiting)return;
    SampleInterface(PC);
    const bool Before=UI.bTitle||bHelp||UI.bConfirm;
    const FKey Click=Before?MenuInput(PC):FKey();
    if(Before&&!Click.IsValid())return;
    auto Press=[PC,&Click](FKey K){return PC->WasInputKeyJustPressed(K)||K==Click;};
    static const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    static const FKey Keypad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
    if(Press(EKeys::M)&&!bWaiting){ShowPlan(PC,true);return;}
    if(Press(EKeys::I)&&!bWaiting){UI.bMini=!UI.bMini;if(UI.bMini)PrepareAtlas();StoreJournal();return;}
    if(Press(EKeys::Escape))
    {
        if(LensDial>=0){LensDial=-1;Dial.Reset();}
        else HelpScreen(PC,!bHelp);
        return;
    }
    if(Press(EKeys::F1)){HelpScreen(PC,!bHelp);return;}
    if(Press(EKeys::Hyphen)||Press(EKeys::Equals)||Press(EKeys::Add)||Press(EKeys::Subtract))
    {
        const bool Up=Press(EKeys::Equals)||Press(EKeys::Add);
        Options.Sensitivity=FMath::Clamp(Options.Sensitivity*FMath::Pow(2.f,(Up?1.f:-1.f)/4),.014f,.7f);
        Options.Write();
        Notify(FString::Printf(TEXT("鼠标灵敏度    %.0f%%"),Options.Sensitivity/.00107f));
    }
    if(Press(EKeys::F6))bStats=!bStats;
    if(Press(EKeys::H)){bLegends=!bLegends;IntroTime=HintTime=0;if(!bLegends)bStats=false;}
    if(Press(EKeys::F7))
    {
        FString D=(bPanelTest?RecordPath:FPaths::ProjectSavedDir())/TEXT("Photographs");
        IFileManager::Get().MakeDirectory(*D,true);
        const FDateTime Now=FDateTime::Now();
        LastPhoto=D/(Now.ToString(TEXT("Thames_%Y-%m-%d_%H-%M-%S"))+FString::Printf(TEXT("_%03d.png"),Now.GetMillisecond()));
        if(bHelp)HelpScreen(PC,false);
        FScreenshotRequest::RequestScreenshot(LastPhoto,false,false);
        bPendingShot=true;
    }
    if(Press(EKeys::F2)){Options.Quality=1-Options.Quality;RefreshSettings(PC);}
    if(Press(EKeys::F3)){Options.Upscale=(Options.Upscale+1)%4;RefreshSettings(PC);}
    if(Press(EKeys::F4))
    {
        if(Options.bFGCapable){Options.bFrameGen=!Options.bFrameGen;RefreshSettings(PC);}
        else Notify(TEXT("当前设备或运行方式不支持帧生成，已保留超分辨率"));
    }
    if(Press(EKeys::F5))
    {
        Options.Resolution=(Options.Resolution+1)%4;Options.bScreenSet=false;
        RefreshSettings(PC,true);auto D=Options.Pixels();
        Notify(FString::Printf(TEXT("输出    %d × %d"),D.X,D.Y));
    }
    if(Press(EKeys::F8))
    {
        Options.Cap=Options.Cap==0?60:Options.Cap==60?90:Options.Cap==90?120:0;
        RefreshSettings(PC);Notify(Options.Cap?FString::Printf(TEXT("帧率上限    %d"),Options.Cap):TEXT("帧率不锁定"));
    }
    if(Press(EKeys::F10))
    {
        Options.Audio=(Options.Audio+1)%3;Options.Write();
        Notify(Options.Audio==2?TEXT("静音"):Options.Audio==1?TEXT("城市环境与《水线》配乐"):TEXT("城市环境声"));
    }
    if(Press(EKeys::F9)){Life.bFrozen=!Life.bFrozen;Notify(Life.bFrozen?TEXT("城市时间已暂停"):TEXT("城市时间已恢复"));}
    if(Press(EKeys::C)||Press(EKeys::R))
    {
        if(bHelp)HelpScreen(PC,false);
        LensDial=Press(EKeys::C)?1:0;Dial.Empty();return;
    }
    if(LensDial>=0)
    {
        for(int i=0;i<10;i++)if((Press(Digits[i])||Press(Keypad[i]))&&Dial.Len()<3)Dial.AppendInt(i);
        if(Press(EKeys::BackSpace)&&Dial.Len())Dial.LeftChopInline(1);
        if(Press(EKeys::Enter))
        {
            int Target=FCString::Atoi(*Dial);
            if(Target>=1&&Target<=(LensDial?Survey.Lenses.Num():Survey.Routes.Num()))
            {
                if(LensDial)TeleportLens(Target,true);else EnterTour(Target);
                LensDial=-1;Dial.Reset();
            }
            else{Notify(TEXT("请重新输入编号"));Dial.Reset();}
        }
        return;
    }
    if(AboardMode==EVisit::Lift)
    {
        if(!bHelp&&!Life.bFrozen)for(int d=0;d<=2;d++)if(Press(Digits[d])||Press(Keypad[d])){Life.Lift.Destination(d);return;}
    }
    else for(int d=1;d<7;d++)if(Press(Digits[d])||Press(Keypad[d]))SetWeather(d);
    if(bHelp&&!UI.bTitle&&(Press(EKeys::Tab)||Press(EKeys::V)||Press(EKeys::F)||Press(EKeys::G)||Press(EKeys::Home)||Press(EKeys::End)))
        HelpScreen(PC,false);
    if(bHelp)
    {
        if(Press(EKeys::X)){Options.Write();UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);}
        if(Press(EKeys::Enter)||Press(EKeys::SpaceBar))HelpScreen(PC,false);
        Speed=FVector::ZeroVector;return;
    }
    if((Press(EKeys::J)||Press(EKeys::K))&&!bWaiting&&Life.bAlongside)
    {
        VisitStop(Press(EKeys::K));return;
    }
    if(Press(EKeys::Home)){TeleportLens(Survey.bPilot?212:1,false);return;}
    if(Press(EKeys::End)){EnterTour(Survey.bPilot?11:15,Survey.bPilot?208.:0.);return;}
    if(Press(EKeys::LeftBracket)||Press(EKeys::RightBracket))
    {
        int n=Survey.Routes.Num();
        EnterTour((n+Route+(Press(EKeys::RightBracket)?1:-1))%n+1);
        return;
    }
    if(Press(EKeys::PageUp)||Press(EKeys::PageDown))
    {
        int n=Survey.Lenses.Num();
        TeleportLens((n+Lens+(Press(EKeys::PageDown)?1:-1))%n+1,true);return;
    }
    if(Press(EKeys::Tab)||Press(EKeys::V))
    {
        if(AboardMode==EVisit::Lift){Notify(TEXT("升降机内使用第一人称"),1.2f);return;}
        if(bFlying)ReturnOnFoot();
        Options.bThird=!Options.bThird;Options.Write();Look.Roll=0;AvatarYaw=Look.Yaw;
        if(Options.bThird){GoalFov=73;Look.Pitch=-6;}else GoalFov=76;
        LensShift=FVector2D::ZeroVector;Notify(Options.bThird?TEXT("第三人称"):TEXT("第一人称"));
    }
    if(Riding()&&Press(EKeys::F))
    {
        bFlying=true;bCamera=bTour=false;Speed=FVector::ZeroVector;
        Feet=CameraPosition-FVector(0,0,EyeHeight);
        Leave(false);Notify(TEXT("自由摄影    Q 降低    E 升高"));return;
    }
    if(Press(EKeys::F))
    {
        if(bFlying){ReturnOnFoot();Notify(TEXT("回到步道"));}
        else
        {
            StopJump();
            bFlying=true;bTour=false;bCamera=false;Speed=FVector::ZeroVector;
            Feet=CameraPosition-FVector(0,0,EyeHeight);Notify(TEXT("自由摄影    Q 降低    E 升高"));
        }
    }
    if(Press(EKeys::G))
    {
        if(bTour){bTour=false;bStop=false;Notify(TEXT("自由行走"));}
        else
        {
            double Entry=0;
            int Idx=PickRoute(&Entry);
            if(!Survey.bPilot&&FVector::Dist2D(Feet,Survey.Routes[14].Steps[0].Feet)<200){Idx=14;Entry=0;}
            EnterTour(Idx+1,Entry*.01);
        }
    }
    if(!bFlying&&!bTour&&!bWaiting&&Press(EKeys::E)&&Use())return;
    if(Riding()&&Press(EKeys::B)){Leave(true);return;}
    if(Riding()&&Press(EKeys::SpaceBar))RideSpeed();
    if(!Riding()&&!bTour&&Press(EKeys::SpaceBar))RequestHop();
    if(bTour&&Press(EKeys::SpaceBar)){bStop=!bStop;Notify(bStop?TEXT("导览已暂停"):TEXT("继续导览"));}
    if(bTour&&Press(EKeys::B)){RouteSign=-RouteSign;Notify(TEXT("沿原路返回"));}
    if(Press(EKeys::MouseScrollUp))GoalFov=FMath::Max(17.f,GoalFov-4.f);
    if(Press(EKeys::MouseScrollDown))GoalFov=FMath::Min(110.f,GoalFov+4.f);
    if(Press(EKeys::MiddleMouseButton))GoalFov=76.f;
    if(bWaiting)return;
    // GetInputMouseDelta includes BaseInput's 0.07 scale. Our sensitivity is degrees per count.
    float X=0,Y=0;
    if(PC->PlayerInput)
    {
        X=PC->PlayerInput->GetRawKeyValue(EKeys::MouseX);
        Y=PC->PlayerInput->GetRawKeyValue(EKeys::MouseY);
    }
    const float Multiplier=Options.Sensitivity*FMath::Clamp(Fov/76.f,.27f,1.42f)*(Down(EKeys::RightMouseButton)?.42f:1.f);
    X*=Multiplier;Y*=Multiplier;
    if(FMath::Abs(X)+FMath::Abs(Y)>.0001f)
    {
        if(bTour)
        {
            TourYaw=FRotator::NormalizeAxis(TourYaw+X);TourPitch=FMath::Clamp(TourPitch+Y,-74.f,83.f);LookAge=0;
        }
        Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+X);Look.Pitch=FMath::Clamp(Look.Pitch+Y,-88.8f,88.8f);
        if(!bCamera)LensShift=FVector2D::ZeroVector;
    }
    const bool Fast=Down(EKeys::LeftShift)||Down(EKeys::RightShift);
    const bool FineCamera=bFlying&&(Down(EKeys::LeftControl)||Down(EKeys::RightControl));
    if(!bFlying&&!bCamera&&!bTour&&!Riding()&&!bInAir&&!bWaiting&&
        (Press(EKeys::LeftControl)||Press(EKeys::RightControl))&&!TravelDirection.IsNearlyZero()&&
        Slide.Start(LatchedSpeed))
        SlideHeading=TravelDirection.GetSafeNormal2D();
    if(Slide.Active&&!bInAir&&!bFlying&&!bCamera&&!bTour&&!Riding())
    {
        bSlideMoving=Down(EKeys::W)||Down(EKeys::S)||Down(EKeys::A)||Down(EKeys::D);
        return;
    }
    const double Forward=int(Down(EKeys::W))-int(Down(EKeys::S));
    const double Right=int(Down(EKeys::D))-int(Down(EKeys::A));
    const double Up=bFlying?(int(Down(EKeys::E))-int(Down(EKeys::Q))):0;
    if(bTour&&Forward==0&&Right==0)
    {
        PathSpeed=Fast?393.:156.;
        return;
    }
    if(Forward!=0||Right!=0||Up!=0)
    {
        bTour=false;bStop=false;bCamera=false;LensShift=FVector2D::ZeroVector;
        if(!bFlying&&GoalFov>90)GoalFov=76.f;
    }
    const FRotator Flat(0,Look.Yaw,0);
    const FVector Direction=((bFlying?Look:Flat).Vector()*Forward+FRotationMatrix(Flat).GetUnitAxis(EAxis::Y)*Right+FVector::UpVector*Up).GetSafeNormal();
    const double Pace=(bFlying?(Fast?2730.:FineCamera?97.:711.):(Fast?438.:162.))*Options.SpeedScale;
    const double TravelPace=Riding()?(AboardMode==EVisit::Eye?91.:FMath::Min(182.,Pace)):Pace;
    Speed=FMath::VInterpTo(Speed,Direction*TravelPace,Delta,bInAir?(Direction.IsNearlyZero()?1.64f:4.2f):(Direction.IsNearlyZero()?13.1f:9.7f));
    if(Speed.SizeSquared()<.75)Speed=FVector::ZeroVector;
}
void AThamesWalker::Advance(float Delta)
{
    const bool Away=bFlying||bCamera||bTour||Riding()||bWaiting;
    if(Away||bAtlas||bHelp||UI.bTitle||LensDial>=0||bInAir)Slide.Stop();
    Slide.UpdatePose(Delta);
    if(Away)Slide.Blend=0.;
    if(Riding()){RideStep(Delta);return;}
    if(bAtlas||bHelp||UI.bTitle||LensDial>=0||bWaiting)return;
    const FVector Before=Feet;
    if(bCamera)
    {
        const auto& Cam=Survey.Lenses[Lens];
        Feet=Cam.Centre-FVector(0,0,EyeHeight)+(Cam.bAboard?Life.SeatOffset(Cam.Capsule):FVector::ZeroVector);
    }
    else if(bTour)Travel(Delta);
    else
    {
        if(bFlying)
        {
            Feet+=Speed*Delta;Feet.Z=FMath::Clamp(Feet.Z,Kensington&&FThamesKensington::West(Feet)?-3000.:-1200.,220000.);
            Feet.X=FMath::Clamp(Feet.X,-1000000.,1000000.);Feet.Y=FMath::Clamp(Feet.Y,-1000000.,1000000.);
        }
        else if(bInAir)JumpMotion(Delta);
        else if(Slide.Active)
        {
            // Keep the same 11 cm collision bound as walking. Update the
            // grade after each accepted step, without extra scene queries.
            const double UpperSpeed=FMath::Min(ThamesBody::FSlide::MaxSpeed,Slide.Velocity()+441.*Delta);
            const int Count=FMath::Max(1,FMath::CeilToInt(float(Delta*UpperSpeed/11.)));
            for(int Index=0;Index<Count&&Slide.Active;++Index)
            {
                auto Next=Slide;
                const double Distance=Next.Move(double(Delta)/Count);
                if(Distance<=.0001){Slide=Next;break;}
                FVector Contact,Surface=FVector::UpVector;
                ++GroundChecks;
                if(!Step(Feet,SlideHeading*Distance,Contact,&Surface)||Life.TrafficAhead(Feet,Contact))
                {
                    ++Blocked;
                    Slide.Stop();
                    Speed=FVector::ZeroVector;
                    break;
                }
                Next.Ground(Distance,Feet.Z-Contact.Z,FVector::DotProduct(Surface,SlideHeading),Surface.Z);
                Feet=Contact;
                Slide=Next;
                // Do not carry the boost into the ordinary braking tail after key-up.
                Speed=SlideHeading*Slide.Velocity();
                if(!Slide.Active&&!bSlideMoving)
                    Speed=FVector::ZeroVector;
            }
        }
        else if(!Speed.IsNearlyZero())Walk(Speed*Delta);
        Travelled+=FVector::Dist2D(Feet,Before);
    }
    if(FootTargets.Num()&&TestStart>0)InspectStep(Before);
    LatchedSpeed=FVector::Dist2D(Feet,Before)/FMath::Max(double(Delta),.001);
    if(!bTour&&!bCamera&&LatchedSpeed>1)
    {
        TravelDirection=(Feet-Before).GetSafeNormal2D();
        AvatarYaw=FMath::FixedTurn(AvatarYaw,TravelDirection.Rotation().Yaw,Delta*680.f);
    }
    SetActorLocation(Feet,false);
}
void AThamesWalker::PrepareView(float Delta)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_Camera);
    bool bThird=Options.bThird&&!bFlying&&!bWaiting&&AboardMode!=EVisit::Lift;
    if(!(bAtlas||bHelp||LensDial>=0))LandingDip=FMath::Max(0.,LandingDip-Delta*6.2);
    if(bFirst||bFlying||Riding())CurrentEye=Feet.Z+EyeHeight;
    else CurrentEye=FMath::FInterpTo(CurrentEye,float(Feet.Z)+EyeHeight,Delta,17.f);
    Body=FVector(Feet.X,Feet.Y,CurrentEye-EyeHeight-68.*Slide.Amount()-3.9*FMath::Sin(LandingDip*UE_DOUBLE_PI));
    Fov=FMath::FInterpTo(Fov,GoalFov,Delta,9.f);
    CameraPosition=Body+FVector(0,0,EyeHeight);
    float Show=0;
    if(bThird)
    {
        const bool Portrait=LensDistance>0. && !Cues.IsEmpty();
        const FVector Target=Body+FVector(0,0,Portrait?LensHeight:(Riding()?149.:123.));
        const FVector Goal=Portrait ? Target-Look.Vector()*LensDistance :
            Target-Look.Vector()*(Riding()?328.:353.)+FRotationMatrix(Look).GetUnitAxis(EAxis::Y)*49.+FVector(0,0,Riding()?21.:17.);
        const FVector Direction=(Goal-Target).GetSafeNormal();
        FHitResult Hit;
        const bool bWall=GetWorld()->SweepSingleByChannel(Hit,Target,Goal,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(13),FCollisionQueryParams(SCENE_QUERY_STAT(Thames_Follow),true,this));
        float Reach=bWall?FMath::Max(7.f,Hit.Distance-3.f):float(FVector::Distance(Target,Goal));
        if(Riding())Reach=RideArm(Target,Direction,Reach);
        FollowArm=Portrait||Reach<FollowArm?Reach:FMath::FInterpTo(FollowArm,Reach,Delta,5.6f);
        CameraPosition=Target+Direction*FollowArm;
        Show=FollowArm;
    }
    Life.FloatPose=bInAir?float(FMath::Clamp(AirAge*8.5,0.,1.)*FMath::Clamp((Feet.Z-LaunchPoint.Z+11.)/34.,.48,1.)):0.f;
    Life.LandPose=FMath::Sin(float(LandingDip)*PI);
    const bool Hidden=UI.bTitle||bWaiting||bFlying||bCamera;
    const auto View=ThamesBody::View(bThird,Show,Hidden,bFirstPersonBody);
    const bool Paused=bAtlas||bHelp||bStop||LensDial>=0;
    const FVector Ahead=FRotator(0,Look.Yaw,0).Vector();
    const FVector Right(-Ahead.Y,Ahead.X,0);
    Life.PlayerGait.Advance(View,bMovie?1./MovieFps:Delta,Paused?0.f:LatchedSpeed,
        FVector::DotProduct(TravelDirection,Ahead),FVector::DotProduct(TravelDirection,Right),
        bInAir,Life.FloatPose,Slide.Amount());
    Life.PlayerGait.Grade=float(Slide.Grade);
    // Move only the render proxy. The eye, collision sweeps, interaction rays,
    // streaming source and the logical position on a moving deck stay put.
    if(View==ThamesBody::EView::First)
        Life.AnimateAvatar(Feet-Ahead*(ThamesBody::EyeLead-33.*Slide.Amount()),float(Look.Yaw)+Life.PlayerGait.Turn,View);
    else
        Life.AnimateAvatar(Feet,AvatarYaw,View);
    float Range=Life.Host.IsValid()?Life.Host->PrefetchMetres:44.f;
    float Keep=Life.Host.IsValid()?Life.Host->RetentionMetres:24.f;
    if(!bWaiting)
    {
        if(bStagedStreaming && !bCamera && !bFlying && !Riding())
        {
            // Smooth the prediction itself so one slow frame cannot move the horizon abruptly.
            const float Factor=FMath::GetMappedRangeValueClamped(FVector2f(0,400),FVector2f(.65f,1.1f),LatchedSpeed);
            PredictionScale=FMath::FInterpTo(PredictionScale,Factor,Delta,2.f);
            Range*=PredictionScale;
        }
        const FVector Heading=TravelDirection.IsNearlyZero()?Look.Vector().GetSafeNormal2D():TravelDirection;
        FVector Target=CameraPosition+Heading*Range*100;
        if(bTour)Target=Survey.Routes[Route].Sample(RouteAt+RouteSign*Range*100).Feet;
        Lead=FMath::VInterpTo(Lead,Target,Delta,2.44f);
        Trail=FMath::VInterpTo(Trail,CameraPosition-Heading*Keep*100,Delta,.741f);
    }
    bFirst=false;
}
void AThamesWalker::Tick(float Delta)
{
    Super::Tick(Delta);
    APlayerController* PC=Cast<APlayerController>(Controller);
    if(!PC||bDone)return;
    if(!bBooted)Initialise(PC);
    if(!bContent)
    {
        if(bBatch)FinishTest(false);
        return;
    }
    Options.Recheck(PC);
    if(QueuedWeather)SetWeather(QueuedWeather);
    if(bPendingShot&&!FScreenshotRequest::IsScreenshotRequested())
    {
        const int64 PhotoSize=IFileManager::Get().FileSize(*LastPhoto);
        Notify(PhotoSize>0?TEXT("照片已保存到 Saved / Photographs"):TEXT("照片尚未写入，请检查空间"));
        UE_LOG(LogTemp,Display,TEXT("THAMES_PHOTO bytes=%lld file=%s"),PhotoSize,*LastPhoto);
        bPendingShot=false;
    }
    const float Safe=FMath::Min(Delta,.12f);
    UI.Time+=Safe;
    if(!bWaiting)
    {
        HintTime=FMath::Max(0.f,HintTime-Safe);
        IntroTime=FMath::Max(0.f,IntroTime-Safe);
        FadeTime=FMath::Max(0.f,FadeTime-Safe);
    }
    if(!bBatch||bKeyTest||bPanelTest||bRehearsal)UpdateInput(PC,Safe);
    if(bHelp&&SkyPlates&&!SkyPlates->GetResource())SkyPlates->UpdateResource();
    if(Kensington)Kensington->Update(Life.Host.Get(),Feet,bWaiting,Safe,Options.Weather);
    IsReady(Safe);
    Life.StepClock(bWaiting?0.:(bMovie?1./MovieFps:double(Safe)),CameraPosition);
    if(!bWaiting)
    {
        if((StreamingPoll-=Safe)<=0){bStreaming=!CheckStreaming();StreamingPoll=.115f;}
        if(!bTourTest||TestStart>0)Advance(bMovie?float(1./MovieFps):Safe);
    }
    if(!bWaiting&&bTourTest&&TestStart<=0)LatchedSpeed=0;
    PrepareView(Safe);
    Life.bVisitor=!UI.bTitle&&!bFlying&&!bWaiting&&!Riding();Life.Visitor=Feet;
    Life.bRidingCabin=AboardMode==EVisit::Eye;
    if(Life.bRidingCabin)Life.ActivePivot=Cabin;
    Life.Update(bWaiting?0.:(bMovie?1./MovieFps:double(Safe)),CameraPosition);
    if(Ambience)
    {
        Ambience->Listen(Life,CameraPosition,Look,Options.Weather,bWaiting||bFlying||bAtlas||bHelp||bStop||bInAir||Slide.Blend>0.||UI.bTitle?0:LatchedSpeed,Options.Audio,bWaiting,bMovie?float(1./MovieFps):Safe);
    }
    if(WalkPacing)
        WalkPacing->Update(Lead,TravelDirection,LatchedSpeed,Delta,
            !bWaiting&&!bCamera&&!bFlying&&!Riding()&&!UI.bTitle&&!bAtlas&&!bHelp&&!bStop,Meter);
    PC->SetControlRotation(Look);
    Meter.Measure(GetWorld(),CameraPosition,Look,bStreaming,Life.NumLive,Life.ActiveLights.Num(),Life.Pending);
    if(bBatch)TestFrame(Safe);
}
