#include "ThamesWalker.h"
#include "ThamesJunction105.h"
#include "ThamesEvents96.h"
#include "ThamesMetro.h"
#include "ThamesBanks.h"
#include "ThamesStreamPilot.h"
#include "ThamesViews102.h"
#include "ThamesSound.h"
#include "ThamesDistrict.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Engine/Engine.h"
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
    const FString CurrentWalkMap=GetWorld()->GetMapName();
    bStreetSeats103=CurrentWalkMap.Contains(TEXT("Borough103"));
    bStreetSeats101=bStreetSeats103||CurrentWalkMap.Contains(TEXT("Crown102"))||CurrentWalkMap.Contains(TEXT("Dials101"))||FParse::Param(FCommandLine::Get(),TEXT("THNorth101"));
    bStreetSeats99=CurrentWalkMap.Contains(TEXT("Margins99E"))||bStreetSeats101;
    UI.bReach=CurrentWalkMap.EndsWith(TEXT("GreenReach"))||CurrentWalkMap.EndsWith(TEXT("GreenQuays"));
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
    EyeHeight=Options.bClassic103?168.2f:(Options.Profile102.Person.Female()?154.7f:166.1f);
    BaseEyeHeight=EyeHeight;
    bBatch=Options.bTest;
    FParse::Value(FCommandLine::Get(),TEXT("THFolder="),RecordPath);
    if(!RecordPath.IsEmpty()){FPaths::NormalizeDirectoryName(RecordPath);IFileManager::Get().MakeDirectory(*RecordPath,true);}
    const bool bOpenMenu=(!bBatch||FParse::Param(FCommandLine::Get(),TEXT("THWelcome")))&&
        !FParse::Param(FCommandLine::Get(),TEXT("THMap"))&&!FParse::Param(FCommandLine::Get(),TEXT("THDirect"));
    if(bOpenMenu){Options.BeforeTitle=Options.Weather;Options.Weather=3;}
    Options.Apply(PC,!Options.bScreenSet);
    Meter.Begin(Options,RecordPath);
    // Both editions use the same camera, lead and backstop as the only WP sources.
    bSteadyStream=!FParse::Param(FCommandLine::Get(),TEXT("TH89Stream"));
    int32 Requested=4;
    FParse::Value(FCommandLine::Get(),TEXT("THStreamMask="),Requested);
    const bool Track=bBatch&&FParse::Param(FCommandLine::Get(),TEXT("THStreamRecord"));
    const bool EnablePrefetch=Requested==4&&(UI.bReach||GetWorld()->GetMapName()==TEXT("GreenStrand"));
    if((EnablePrefetch||Track)&&FPlatformProperties::RequiresCookedData())
        StreamPilot=MakeShared<FThamesStreamPilot>(GetWorld(),EnablePrefetch,Meter,Track);
    bContent=Survey.Open()&&Life.Open(GetWorld(),Options);
    if(bContent&&Life.MetroData)
    {
        Metro=MakeShared<FThamesMetro>();
        if(!Metro->Open(*this,Life.MetroData))
        {
            THAMES_EVENT96(Error,TEXT("THAMES_METRO catalogue mismatch"));
            Metro.Reset();
        }
        Life.MetroData.Reset();
    }
    if(!bContent)
    {
        UE_LOG(LogTemp,Error,TEXT("THAMES could not initialise the London scene."));
        Hint=TEXT("资源无法打开，请检查完整运行目录");HintTime=9999;return;
    }
    Route=Survey.bPilot?10:14;
    if(Route>=Survey.Routes.Num())Route=13;
    LastGood=Survey.bPilot?FVector(-21510,-33820,466):FVector(27628.,-4540.,1194.06);
    LastGoodView=Survey.bPilot?FRotator(0,67.58,0):FRotator(-4.,145.6,0);
    BootTest();
    if(FParse::Param(FCommandLine::Get(),TEXT("THMap")))ShowPlan(PC,true);
    if(bMovie||!FParse::Param(FCommandLine::Get(),TEXT("NoSound")))
    {
        // In walking-only sessions the listener still needs the same local wall and canopy data as flight.
        Chart100();
        Ambience=NewObject<UThamesSound>(this,NAME_None,RF_Transient);
        Ambience->SetupAttachment(GetRootComponent());
        Ambience->RegisterComponent();
        if(!Ambience->Open(Life,bMovie))UE_LOG(LogTemp,Warning,TEXT("THAMES_SOUND sound bank not present"));
    }
    // Optional station-side launch. Use the same safe ground and streaming path as the M map.
    if(!bWaiting&&!bBatch&&!bOpenMenu&&GetWorld()->GetMapName().EndsWith(TEXT("VegaGreenQuays"))&&
       FParse::Param(FCommandLine::Get(),TEXT("THDirect"))&&FParse::Param(FCommandLine::Get(),TEXT("THVega")))
    {
        GoToLocation(PC,73);
    }
    if(!bWaiting)TeleportLens(Survey.bPilot?212:1,false);
    if(Options.bThird&&bStand){LensShift=FVector2D::ZeroVector;GoalFov=72;Look.Pitch=-7;}
    IntroTime=bNoHud?0:7.2f;
    if(!bNoHud)
    {
        ReadInk();LoadJournal();ReadWalkLog98();
        // Opt-in parity for a measured replay: the real game already does this.
        if(UI.bMini&&(!bBatch||FParse::Param(FCommandLine::Get(),TEXT("THPlayerHUD"))))PrepareAtlas();
    }
    if(bOpenMenu)Welcome(PC,true);
}
void AThamesWalker::EndPlay(const EEndPlayReason::Type Reason)
{
    Ride96.FinishTrail106(true);
    Transit198Release();
    Folio102.Close();
    if(Pocket100.Dirty)PocketSave100();
    ++Pocket100.Serial;++Pocket100.Local.Serial;Pocket100.Visible=false;PocketPhoto100=nullptr;
    PocketArt104=nullptr;PocketStreetPhoto104=nullptr;
    ++PageSequence96;PagePhoto96=nullptr;bDecoding96=false;bReading96=false;
    if(auto* W=GetWorld()->GetSubsystem<UWorldPartitionSubsystem>())W->UnregisterStreamingSourceProvider(this);
    if(Metro){Metro->Shutdown();Metro.Reset();}
    StreamPilot.Reset();
    CloseQuery(Cast<APlayerController>(Controller));
    if(Ambience)Ambience->Release();
    Life.Close();Meter.Close();
    Super::EndPlay(Reason);
}
bool AThamesWalker::GetStreamingSources(TArray<FWorldPartitionStreamingSource>& Out) const
{
    if(!bBooted||!bContent)return false;
    auto Add=[&](FName Id,FVector P,EStreamingSourcePriority Pri)
    {
        auto& T=Out.Emplace_GetRef(Id,P,Look,EStreamingSourceTargetState::Activated,false,Pri,false);
        T.bUseVelocityContributionToCellsSorting=true;
    };
    Add(TEXT("Thames_View"),CameraPosition,EStreamingSourcePriority::High);
    if(FVector::DistSquared2D(CameraPosition,Lead)>22500)Add(TEXT("Thames_Ahead"),Lead,EStreamingSourcePriority::Normal);
    if(FVector::DistSquared2D(CameraPosition,Trail)>250000)Add(TEXT("Thames_Back"),Trail,EStreamingSourcePriority::Low);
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
    Transit198Camera(Out);
    Out.OffCenterProjectionOffset=FVector2D(LensShift.X*2.,LensShift.Y*2.*Aspect);
    if(UI.bTitle)
    {
        // From the Golden Jubilee Bridge. Same live water, boats, fog and moving Eye as the walk.
        const double Air100=UI.bReduced100?0.:FMath::Sin(UI.Time*.074);
        Out.Location=FVector(23260.,-5900.+Air100*60.,1788.+8.*Air100);
        Out.Rotation=FRotator(5.4,139.8+.46*Air100,0);
        Out.OffCenterProjectionOffset=FVector2D::ZeroVector;
        Out.FOV=Out.DesiredFOV=67.4f;
    }
    Out.PostProcessBlendWeight=0;
    if(Metro&&Metro->Active())Metro->View(Out);
    if(Stay96.Panel==ThamesStay96::EPanel::Garage||(Stay96.BikeSheet106()&&Garage102.Plinth.IsValid()))GarageEye102(Out);
    if(Folio102.Open&&Folio102.bPrepared)ViewFolio102(Out);
    if(Ride96.Touring106())StageCamera106(Out);
}
bool AThamesWalker::CheckStreaming()
{
    auto* Partition=GetWorld()->GetSubsystem<UWorldPartitionSubsystem>();
    return !Partition||Partition->IsStreamingCompleted(this);
}
bool AThamesWalker::RidingMetro() const { return Metro&&Metro->Active(); }
FVector AThamesWalker::MapPosition() const { return RidingMetro()?Metro->Eye:Feet; }
double AThamesWalker::MapHeading() const
{
    return RidingMetro()?FRotator::NormalizeAxis(Look.Yaw+Metro->Turn):Look.Yaw;
}
void AThamesWalker::Preload(const FVector& RequestedPlace,bool bRequireGround)
{
    if(Stay96.Open())EndStay96(false);
    Ride96.ReturnBike106=false;
    Stay96.bTransfer=false;
    if(Ride96.Active())StopCircuit96(false);
    FVector P=RequestedPlace;
    if(UI.bReach&&!ThamesBanks::Contains(P,!bRequireGround))
    {
        P=LastGood;Look=LastGoodView;bCamera=bFlying=bTour=false;bRequireGround=true;
        Notify(TEXT("已返回上一个可步行位置"));
    }
    // Only a committed relocation reaches Preload. Opening, searching and closing M never leave a train.
    // The rail service streams the far gate directly via StreamTo, not through this path.
    if(RidingMetro())Metro->LeaveForTravel();
    Life.Support100=Life.Approach100=INDEX_NONE;
    ParkCycle();bFreeDrop=bRoofWalk=bLandWhenReady=bDeck100=bSliding100=false;
    Impact100=SlopeAge100=0.;
    LeaveBench(true);ShelterIn=0;CloseWalkUp98();
    if(StreamPilot)StreamPilot->Reset(P);
    if(bRequireGround&&!bFlying&&!bCamera&&!bTour&&(!bBatch||bRehearsal)&&!RidingMetro())
    {
        Fov=GoalFov=(ThamesStay96::Upstairs(P)?Stay96.bThird:Options.bThird)?73.f:Options.WalkFov;
        LensShift=FVector2D::ZeroVector;
    }
    if(Riding())Leave(false);
    StopJump();
    bStop=false;bWaiting=true;bStand=bRequireGround;bStreaming=true;TravelTimer=0;WaitTicks=0;
    Steady=0;LandingWait=0;Return104=0;StandDelay104=0.f;Speed=TravelDirection=FVector::ZeroVector;
    Feet=P;Body=P;CurrentEye=Feet.Z+EyeHeight;
    CameraPosition=Feet+FVector(0,0,EyeHeight);
    Lead=Trail=CameraPosition;
    StreamCourse=FVector::ZeroVector;StreamOrigin=CameraPosition;
    SetActorLocation(Feet,false,nullptr,ETeleportType::TeleportPhysics);
    bFirst=true;AvatarYaw=Look.Yaw;Gait105={};FollowArm=325;
    if(auto* PC=Cast<APlayerController>(Controller))if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}
void AThamesWalker::IsReady(float Delta)
{
    if(!bWaiting)return;
    TravelTimer+=Delta;WaitTicks++;
    if(WaitTicks<3)return;
    bStreaming=!CheckStreaming();
    if(bStreaming||!Life.Ready())
    {
        Steady=0;
        if(TravelTimer<19)return;
    }
    Steady+=Delta;
    if(Steady<.1f&&WaitTicks<8)return;
    if(bStand)
    {
        FVector Contact;
        if(!Floor(Feet,Contact,false)||!CanStand(Contact))
        {
            // World Partition can report the last cell before all of its body
            // instances are registered. Give contact its own window AFTER the
            // wait for streaming, including a cold editor or a photo transfer.
            // In editor -game, a first uncooked visit to a district may need
            // shader compilation and uncached static-mesh bodies. The cooked
            // game keeps its own shorter availability window.
#if WITH_EDITOR
            constexpr float ColdWait104=96.f;
#else
            constexpr float ColdWait104=38.f;
#endif
            if(bStreaming||!Life.Ready()){
                StandDelay104=0.f;
                if(TravelTimer<ColdWait104)return;
            }else{
                StandDelay104+=Delta;
                if(StandDelay104<2.3f&&TravelTimer<ColdWait104+2.3f)return;
            }
            THAMES_EVENT96(Warning,TEXT("ARRIVE104 unavailable at=%.2f,%.2f,%.2f elapsed=%.2f wait=%.2f pending=%d fallback=%d"),Feet.X,Feet.Y,Feet.Z,TravelTimer,StandDelay104,int(bStreaming),int(Return104));
            if(Stay96.bTransfer)
            {
                const auto Previous=Stay96.Fallback;
                THAMES_EVENT96(Warning,TEXT("THAMES_STAY96 safe return from unloaded landing %s"),*Feet.ToString());
                Look=FRotator(-4.,Previous.Yaw,0.);
                Preload(Previous.P,true);Notify(TEXT("落脚点尚未就绪，已返回原处"));return;
            }
            if(FootTargets.Num())
            {
                UE_LOG(LogTemp,Error,TEXT("THAMES_FOOT_TEST unsafe arrival %s"),*Feet.ToString());
                GroundMiss++;FinishTest(false);return;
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
            // A failed walking transfer must not silently enable free flight at
            // a position whose collision cells were unloaded by the transfer.
            // Pure photo cameras already have bStand=false.
            if(Return104<2&&!Survey.bPilot){
                const bool Prev=Return104==0&&FVector::DistSquared(Feet,LastGood)>30.*30.;
                const FVector Safe=Prev?LastGood:FVector(27628.,-4540.,1194.06);
                bFlying=false;bCamera=false;bTour=false;
                Look=Prev?LastGoodView:FRotator(-4.,114.981,0.);
                Preload(Safe,true);
                Return104=Prev?1:2;
                Notify(TEXT("地面尚未就绪，正在回到安全位置"));
                return;
            }
            if(bBatch&&bRehearsal){GroundMiss++;FinishTest(false);return;}
            bFlying=true;bCamera=true;bStand=false;
            Notify(TEXT("机位位于步道外，已切换到摄影飞行"));
        }
        else
        {
            if(bRehearsal)THAMES_EVENT96(Display,TEXT("ARRIVE104 floor=%.3f,%.3f,%.3f elapsed=%.3f contactwait=%.3f fallback=%d"),Contact.X,Contact.Y,Contact.Z,TravelTimer,StandDelay104,int(Return104));
            Feet=Contact;LastGood=Feet;LastGoodView=Look;CurrentEye=Feet.Z+EyeHeight;Body=Feet;
        }
    }
    if(Stay96.bTransfer)
    {
        THAMES_EVENT96(Display,TEXT("THAMES_STAY96 arrived %.2fs floor=%d at %s"),TravelTimer,InRoom96()?26:0,*Feet.ToString());
        Stay96.bTransfer=false;
    }
    bWaiting=false;FadeTime=bBatch?0:.43f;
    if(Ride96.ReturnBike106){Ride96.ReturnBike106=false;if(!Cycling()&&!Ride96.Active())ToggleCycle();}
    if(StreamPilot)StreamPilot->Ready(Feet,bStreaming||!Life.Ready());
    SetRouteStatus(TEXT("READY"));
}
bool AThamesWalker::Ray(const FVector& A,const FVector& B,FHitResult& Hit) const
{
    FCollisionQueryParams P(SCENE_QUERY_STAT(Thames_Contact),true,this);
    P.bReturnPhysicalMaterial=false;P.bReturnFaceIndex=false;
    return GetWorld()->LineTraceSingleByChannel(Hit,A,B,ECC_Visibility,P);
}
bool AThamesWalker::Floor(const FVector& P,FVector& Contact,bool bDeep) const
{
    if(bDeck100&&!Cycling())return DeckFloor100(P,Contact,bDeep?49.:31.);
    if(bRoofWalk)
    {
        double Z=0.;
        if(!RoofPoint(P,P.Z+28.4,P.Z-(bDeep?49.:31.),Z))return false;
        Contact=FVector(P.X,P.Y,Z);return true;
    }
    static const FVector Offsets[]={FVector(0),FVector(8.9,0,0),FVector(-8.9,0,0),FVector(0,8.9,0),FVector(0,-8.9,0)};
    for(auto& Offset:Offsets)
    {
        FHitResult Hit;
        const FVector A=P+Offset+FVector(0,0,28.4);
        if(Ray(A,A-FVector(0,0,bDeep?1422:63.1),Hit)&&FMath::Abs(Hit.ImpactNormal.Z)>.591)
        {
            Contact=FVector(P.X,P.Y,Hit.ImpactPoint.Z);
            return true;
        }
    }
    return false;
}
bool AThamesWalker::CanStand(const FVector& P) const
{
    if(UI.bReach&&!ThamesBanks::Contains(P))return false;
    FHitResult Hit;
    return !Ray(P+FVector(0,0,31.9),P+FVector(0,0,EyeHeight+19.7),Hit);
}
#if WITH_EDITOR
static void ReportCut98(const FHitResult& Hit)
{
    static const bool bEnabled=FParse::Param(FCommandLine::Get(),TEXT("THLayers98"))&&FParse::Param(FCommandLine::Get(),TEXT("THVisitAudit"));
    if(!bEnabled)return;
    static TSet<FString> Seen;
    const auto* District=Cast<AThamesDistrict>(Hit.GetActor());
    const FString Key=(District?District->SurveyId.ToString():GetNameSafe(Hit.GetActor()))+TEXT(".")+GetNameSafe(Hit.GetComponent());
    if(Seen.Contains(Key))return;
    Seen.Add(Key);
    UE_LOG(LogTemp,Display,TEXT("THAMES_CUT98 contact %s at %s"),*Key,*Hit.ImpactPoint.ToString());
}
#endif
bool AThamesWalker::Step(const FVector& P,const FVector& D,FVector& Result,bool* Drop) const
{
    if(UI.bReach&&ThamesBanks::Crosses(P,P+D))return false;
    if(D.IsNearlyZero(.0001)){Result=P;return true;}
    if(!Life.Shops.IsEmpty()&&Life.DoorBlocks(P,P+D))return false;
    if(Life.Junctions105&&Life.Junctions105->Holds(P,D))return false;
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
#if WITH_EDITOR
        ReportCut98(BodyHit);
#endif
        if(!BodyHit.bStartPenetrating||FVector::DotProduct(BodyHit.Normal,Unit)<-.04)return false;
    }
    const double Heights[4]={30.7,70.9,107.7,EyeHeight};
    for(double H:Heights)for(double Offset:{-14.5,14.5})
    {
        FHitResult Hit;
        const FVector A=P+Right*Offset+FVector(0,0,H);
        if(Ray(A,A+Unit*(Size+(H<42?1.7:17.)),Hit))
        {
#if WITH_EDITOR
            ReportCut98(Hit);
#endif
            return false;
        }
    }
    // All lateral obstacles have been cleared. Only a missing or lower
    // floor can start a drop, never a wall, a door or an upward step.
    if(bDeck100&&!Cycling())return StepDeck100(P,D,Result,Drop);
    const bool Supported=Floor(P+D,Result);
    if(!Supported||Result.Z<P.Z-28.03)
    {
        if(Drop&&(bFreeDrop||bRoofWalk))*Drop=true;
        return false;
    }
    if(Result.Z>P.Z+28.03)return false;
    return CanStand(Result);
}
void AThamesWalker::Walk(const FVector& Move)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_ShoulderSweep);
    const int Substeps=FMath::Clamp(FMath::CeilToInt(Move.Size()/11.f),1,24);
    const FVector RequestedMove=Move/Substeps;
    for(int n=0;n<Substeps;n++)
    {
        const FVector D=UI.bReach?ThamesBanks::Slide(Feet,RequestedMove):RequestedMove;
        if(UI.bReach&&D.SizeSquared2D()<.00001){Speed=FVector::ZeroVector;break;}
        FVector Q;
        GroundChecks++;
        bool Drop=false;
        if(Step(Feet,D,Q,&Drop)&&!Life.TrafficAhead(Feet,Q)){Feet=Q;continue;}
        if(Drop&&!Life.TrafficAhead(Feet,Feet+D)){LeaveLedge(D);return;}
        if(bBatch&&FParse::Param(FCommandLine::Get(),TEXT("THWheelAudit")))
            THAMES_EVENT96(Display,TEXT("IMPACT102 walk t=%.5f frame=%llu xyz=%.3f,%.3f,%.3f"),double(CueAge),static_cast<unsigned long long>(GFrameCounter),Feet.X,Feet.Y,Feet.Z);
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
void AThamesWalker::TeleportLens(int Number,bool bFixed)
{
    Lens=FMath::Clamp(Number-1,0,Survey.Lenses.Num()-1);
    auto& Cam=Survey.Lenses[Lens];
    bCamera=bFixed;bFlying=bFixed;bTour=false;
    Look=Cam.Q.Rotator();Fov=GoalFov=Cam.Fov;LensShift=Cam.Shift;
    FVector P=Cam.Centre-FVector(0,0,EyeHeight);
    if(Cam.bAboard)P+=Life.SeatOffset(Cam.Capsule);
    // Lens 1 is an authored photo at the handrail. On foot give the
    // third-person boom and the cyclist the full width of Jubilee Bridge.
    if(!Survey.bPilot&&!bFixed&&Lens==0&&FVector::DistSquared2D(P,FVector(27410,-4540,0))<220.*220.){
        P=FVector(27628.,-4540.,1194.06);Look=FRotator(-4.,145.6,0.);
    }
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
void AThamesWalker::TakePhoto96()
{
    if(bPendingShot||bWaiting||FScreenshotRequest::IsScreenshotRequested())return;
    FString D=AlbumFolder96();
    IFileManager::Get().MakeDirectory(*D,true);
    const FDateTime Now=FDateTime::Now();
    LastPhoto=D/(Now.ToString(TEXT("Thames_%Y-%m-%d_%H-%M-%S"))+FString::Printf(TEXT("_%03d.png"),Now.GetMillisecond()));
    if(bHelp)UI.PhotoMessage100=2.85;
    BookShot96();
    if(Pocket100.Visible)Pocket100.Pending=true;
    FScreenshotRequest::RequestScreenshot(LastPhoto,false,false);
    bPendingShot=true;
}
void AThamesWalker::UpdateInput(APlayerController* PC,float Delta)
{
    // Early exits (menu, travel, riding) cannot leave a held look behind.
    const auto LastGait105=Gait105;
    Gait105={};
    if((bNoHud||bBatch)&&!bKeyTest&&!bPanelTest&&!bRehearsal)return;
    auto Down=[PC](FKey K){return PC->IsInputKeyDown(K);};
    // An active race owns the keyboard. Keep world travel, atlas, vehicles and
    // camera flight out of the race, including between transfer and mounting.
    const bool Locked99=Ride96.Active();
    // Escape always releases the race, even while streaming the grid,
    // viewing the result or looking at the ride pause overlay.
    if(Locked99&&PC->WasInputKeyJustPressed(EKeys::Escape)){
        if(Stay96.Open()){
            EndStay96(false);
            Speed=Ride96.PauseSpeed99;
        }
        StopCircuit96(true);
        return;
    }
    if(Locked99&&!Stay96.Open()){
        if(bWaiting||Ride96.Phase==ThamesCircuit96::EPhase::Arrive)return;
        if(Ride96.InMotion()){
            const int32 Next107=int32(PC->WasInputKeyJustPressed(EKeys::RightBracket))-int32(PC->WasInputKeyJustPressed(EKeys::LeftBracket));
            const bool Toggle107=PC->WasInputKeyJustPressed(EKeys::P);
            if(Next107||Toggle107){
                if(Next107){
                    Ride96.Track107=Ride96.Order107.Step(Ride96.Track107,Next107);
                    ++Ride96.RadioRev107;Ride96.Heard107=-1;
                    Ride96.bMusic107=true;
                }else Ride96.bMusic107=!Ride96.bMusic107;
                Ride96.Caption107=3.65;
                THAMES_EVENT96(Display,TEXT("R107 controls track=%d playing=%d"),Ride96.Track107+1,int(Ride96.bMusic107));
            }
        }
        if(PC->WasInputKeyJustPressed(EKeys::N)){
            if(Ride96.Phase==ThamesCircuit96::EPhase::Finish){StopCircuit96(false);OpenCircuit96();return;}
            Ride96.PauseSpeed99=Speed;Ride96.PauseAction99=0;
            BeginStay96(ThamesStay96::EPanel::Ride);Stay96.Choice=Ride96.Course;
            THAMES_EVENT96(Display,TEXT("R99 pause course=%d t=%.3f"),Ride96.Course+1,Ride96.Time);
            return;
        }
        if(PC->WasInputKeyJustPressed(EKeys::F)||PC->WasInputKeyJustPressed(EKeys::B)||PC->WasInputKeyJustPressed(EKeys::G)||PC->WasInputKeyJustPressed(EKeys::M))
        {
            Notify(TEXT("N  暂停比赛    ·    Esc  返回自由骑行"),1.2f);
            THAMES_EVENT96(Display,TEXT("R99 guard course=%d fly=%d mounted=%d"),Ride96.Course+1,int(bFlying),int(Cycling()));
        }
    }
    if(Pocket100.Visible){
        PocketInput100(PC);
        if(Cycling()&&!Locked99){
            // Leave the steering controls live. The handset owns the pointer,
            // digit row and arrows, never WASD or a brake on a moving bike.
            auto& B107=Life.Rig.Bike;
            bPrecision=Down(EKeys::LeftControl)||Down(EKeys::RightControl);
            if(!bInAir){
                const int Manual=int(PC->WasInputKeyJustPressed(EKeys::E))-int(PC->WasInputKeyJustPressed(EKeys::Q));
                if(Manual)B107.Drive.PlayerShift(Manual);
            }
            B107.Manual=false;
            const double Key107=int(Down(EKeys::D))-int(Down(EKeys::A));
            const double Side107=B107.Handling.Key(Key107,Delta,B107.Speed-B107.Reverse99,B107.Drive.Corner99(),B107.Response102);
            const double Before107=B107.Heading;
            Look.Yaw=FRotator::NormalizeAxis(Look.Yaw-B107.Handling.lag);
            PedalInput(Delta,Down(EKeys::W),Down(EKeys::S),Side107,Down(EKeys::LeftShift)||Down(EKeys::RightShift),bPrecision,false);
            const double Change107=FMath::FindDeltaAngleDegrees(Before107,B107.Heading);
            Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+B107.Handling.Follow(Change107,Delta,B107.Damping102,!Follow96()));
        }
        return;
    }
    if(!Locked99&&!bWaiting&&!Stay96.Open()&&!bHelp&&!bAtlas&&!UI.bTitle&&!UI.bConfirm&&
        LensDial<0&&PC->WasInputKeyJustPressed(EKeys::O)){
        if(bCamera||bFlying||bInAir||Riding()||bTour){Notify(TEXT("回到街道后可拿出手机"),1.65);return;}
        if(WalkFocus98!=INDEX_NONE)WalkFocus98=INDEX_NONE;
        PhoneOpen100(PC,true);return;
    }
    if(!Locked99&&WalkFocus98!=INDEX_NONE&&WalkInput98(PC))return;
    if(Stay96.Open()){StayKeys96(PC,Delta);return;}
    if(bAtlas){MapKeys(PC);return;}
    if(UI.bTitle&&bWaiting)return;
    SampleInterface(PC);
    const bool Before=UI.bTitle||bHelp||UI.bConfirm;
    const FKey Click=Before?MenuInput(PC):FKey();
    if(Before&&!Click.IsValid())return;
    auto Press=[PC,&Click,Locked99,Before](FKey K){
        if(Before)return K==Click;
        if(Locked99&&K!=EKeys::Q&&K!=EKeys::E&&K!=EKeys::T&&K!=EKeys::R&&K!=EKeys::X&&K!=EKeys::SpaceBar&&
           K!=EKeys::V&&K!=EKeys::Tab&&K!=EKeys::I&&K!=EKeys::F6&&K!=EKeys::F7&&K!=EKeys::F8&&K!=EKeys::F10&&
           K!=EKeys::MouseScrollUp&&K!=EKeys::MouseScrollDown&&K!=EKeys::MiddleMouseButton)return false;
        return PC->WasInputKeyJustPressed(K)||K==Click;
    };
    static const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    static const FKey Keypad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
    if(Press(EKeys::M)&&!bWaiting)
    {
        ShowPlan(PC,true);return;
    }
    if(Press(EKeys::Tab)&&RidingMetro()&&!Before&&!bWaiting&&LensDial<0)
    {
        Metro->Plan=!Metro->Plan;bLegends=true;return;
    }
    if(Press(EKeys::I)&&!bWaiting){UI.bMini=!UI.bMini;if(UI.bMini)PrepareAtlas();StoreJournal();return;}
    if(Press(EKeys::Escape))
    {
        if(LensDial>=0){LensDial=-1;Dial.Reset();}
        else HelpScreen(PC,!bHelp);
        return;
    }
    if(Press(EKeys::F1)){HelpScreen(PC,!bHelp);return;}
    if(Press(EKeys::Comma)||Press(EKeys::Period))
    {
        Options.WalkFov=FMath::Clamp(Options.WalkFov+(Press(EKeys::Period)?1.f:-1.f),75.f,105.f);
        if(!Follow96()&&!bFlying&&!bCamera&&!bTour&&!Riding()&&!RidingMetro())GoalFov=Options.WalkFov;
        Options.Write();
        if(!Before)Notify(FString::Printf(TEXT("第一人称视野    %.0f°"),Options.WalkFov),1.2f);
        return;
    }
    if(Press(EKeys::Hyphen)||Press(EKeys::Equals)||Press(EKeys::Add)||Press(EKeys::Subtract))
    {
        const bool Up=Press(EKeys::Equals)||Press(EKeys::Add);
        Options.Sensitivity=FMath::Clamp(Options.Sensitivity*FMath::Pow(2.f,(Up?1.f:-1.f)/4),.014f,.7f);
        Options.Write();
        Notify(FString::Printf(TEXT("鼠标灵敏度    %.0f%%"),Options.Sensitivity/.00107f));
    }
    if(Press(EKeys::F6))bStats=!bStats;
    if(Press(EKeys::H)){bLegends=!bLegends;IntroTime=HintTime=0;if(!bLegends)bStats=false;}
    if(Press(EKeys::F7))TakePhoto96();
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
    if(Press(EKeys::U))
    {
        if(Options.Quality)Notify(TEXT("摄影模式下请在设置的画质页单独调整"));
        else
        {
            Options.WalkStyle=(Options.WalkStyle+1)%3;
            RefreshSettings(PC);
            Notify(FString::Printf(TEXT("基础光影    %s"),Options.WalkName()));
        }
    }
    if(Press(EKeys::L))
    {
        Options.Lumen=Options.Lumen<0?1:Options.Lumen==1?2:Options.Lumen==2?0:-1;
        Options.Tune105.MethodChanged();
        RefreshSettings(PC);
        Life.SetWeather(true);
        Notify(FString::Printf(TEXT("全局光照    %s"),Options.LightName()));
    }
    if(Press(EKeys::F8))
    {
        Options.NextCap();
        RefreshSettings(PC);Notify(FString::Printf(TEXT("帧率上限    %s"),*Options.CapName()));
    }
    if(Press(EKeys::F10))
    {
        Options.Audio=(Options.Audio+1)%3;Options.Write();
        Notify(Options.Audio==2?TEXT("静音"):Options.Audio==1?TEXT("城市环境与《水线》配乐"):TEXT("城市环境声"));
    }
    if(Press(EKeys::F9)){Life.bFrozen=!Life.bFrozen;Notify(Life.bFrozen?TEXT("城市时间已暂停"):TEXT("城市时间已恢复"));}
    if(Press(EKeys::C)&&!Locked99&&!UI.bTitle&&!bHelp&&!bAtlas&&!bWaiting&&!bTour&&!bCamera&&!RidingMetro()&&
        !Riding()&&!Resting()&&!bFlying&&LensDial<0&&(Cycling()||Down(EKeys::LeftShift))){
        if(bInAir)Notify(TEXT("落地后按 C 打开车库"));
        else EnterGarage102();
        return;
    }
    if((!Metro||!Metro->Active())&&(Press(EKeys::C)||(!Ride96.InMotion()&&Press(EKeys::R))))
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
    if(bHelp||UI.bTitle)return;
    if(Metro&&Metro->Active()){Metro->Control(PC);return;}
    if(Resting()&&!bWaiting)
    {
        if(Press(EKeys::E)||Press(EKeys::B)||Press(EKeys::SpaceBar))
        {LeaveBench();return;}
        if(Press(EKeys::F)||Press(EKeys::G)||Press(EKeys::Home)||Press(EKeys::End)||
           Press(EKeys::LeftBracket)||Press(EKeys::RightBracket)||Press(EKeys::PageUp)||Press(EKeys::PageDown)||
           Press(EKeys::J)||Press(EKeys::K))LeaveBench(true);
    }
    if(Press(EKeys::N)&&!bWaiting&&!bCamera&&!bFlying&&!bTour&&!Riding()&&!bInAir&&!Resting())
    {OpenCircuit96();return;}
    if(Ride96.InMotion()&&Press(EKeys::R))ForkKey98();
    if(Ride96.InMotion()&&Press(EKeys::X))GiftKey98();
    if(Press(EKeys::T)&&Ride96.InMotion()){
        if(Ride96.Style==LondonRide::Mode::Manual)Notify(TEXT("专业模式    ·    手动转向"),1.4f);
        else {
            Ride96.bAssist=!Ride96.bAssist;Ride96.Eligible=false;
            Notify(Ride96.bAssist?TEXT("辅助开启    ·    本次练习"):TEXT("手动转向    ·    本次练习"),1.4f);
        }
    }
    if(Press(EKeys::P)&&!bWaiting&&!bCamera&&!bFlying&&!bTour&&!Riding()&&!bInAir&&!Cycling()&&!Resting())
    {OpenBook96();return;}
    if(Press(EKeys::B)&&Life.Support100!=INDEX_NONE){Notify(TEXT("请回到街道上再骑车"));return;}
    if(Press(EKeys::B)&&Interior96()&&!bFlying&&!Cycling()){Notify(TEXT("请到室外骑车"));return;}
    if(Press(EKeys::B)&&!Riding()&&!bTour&&!bFlying&&!bWaiting&&!bCamera)
    {ToggleCycle();return;}
    if(Press(EKeys::Y)){ToggleUmbrella();return;}
    if((Press(EKeys::J)||Press(EKeys::K))&&!bWaiting)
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
    if(Press(EKeys::T)&&bFlying&&!bWaiting&&!bCamera){
        Options.AirGear102=(Options.AirGear102+1)%int32(UE_ARRAY_COUNT(ThamesViews102::Pace));
        const auto& Pace102=ThamesViews102::Pace[Options.AirGear102];
        Options.Write();
        Notify(FString::Printf(TEXT("飞行   %s    ·    %.1f m/s     Shift 加速    Ctrl 微调"),Pace102.Name,Pace102.Glide*.01*Options.SpeedScale),1.76f);
        THAMES_EVENT96(Display,TEXT("C102 airgear=%d glide=%.2f"),Options.AirGear102,Pace102.Glide);
    }
    if(Press(EKeys::Tab)&&!bWaiting&&!bCamera&&(bFlying||Cycling())){
        const bool Ride=Cycling();
        int32& Index=Ride?Options.BikeLens102:Options.AirLens102;
        const int32 Count=Ride?int32(UE_ARRAY_COUNT(ThamesViews102::Bike)):int32(UE_ARRAY_COUNT(ThamesViews102::Air));
        // V is still the direct first/third person toggle. Tab changes the rig
        // and leaves the current orbit and the direction of travel untouched.
        if(!Options.bThird){Index=0;Options.bThird=true;}
        else if(Index+1<Count)++Index;
        else Options.bThird=false;
        Options.Write();
        const auto& Rig102=Ride?ThamesViews102::Bike[Index]:ThamesViews102::Air[Index];
        GoalFov=Options.bThird?Rig102.Fov:Options.WalkFov;
        LensShift=FVector2D::ZeroVector;
        Notify(FString::Printf(TEXT("%s    ·    %s"),Ride?TEXT("骑行"):TEXT("飞行"),Options.bThird?Rig102.Name:TEXT("第一人称")),1.17f);
        THAMES_EVENT96(Display,TEXT("C102 lens ride=%d index=%d third=%d"),int(Ride),Index,int(Options.bThird));
    }
    else if(Press(EKeys::Tab)||Press(EKeys::V))
    {
        if(AboardMode==EVisit::Lift){Notify(TEXT("升降机内使用第一人称"),1.2f);return;}
        const bool FreeView=bFlying||bInAir;
        if(InRoom96()&&!bFlying)Stay96.bThird=!Stay96.bThird;
        else{Options.bThird=!Options.bThird;Options.Write();}
        if(!FreeView)Look.Roll=0;
        if(Follow96()){GoalFov=bFlying?ThamesViews102::Air[Options.AirLens102].Fov:73.f;if(!FreeView)Look.Pitch=Cycling()?-8.8:-6.;}
        else GoalFov=Riding()?76.f:Options.WalkFov;
        if(FreeView)AirNote100(TEXT("view"));
        LensShift=FVector2D::ZeroVector;Notify(Follow96()?TEXT("第三人称"):TEXT("第一人称"),1.12f);
    }
    if(Press(EKeys::F)&&!bWaiting)
    {
        if(bFlying)ReturnOnFoot();else Fly100();
        return;
    }
    if(Press(EKeys::G))
    {
        if(bTour){bTour=false;bStop=false;GoalFov=WalkLens();Notify(TEXT("自由行走"));}
        else
        {
            double Entry=0;
            int Idx=PickRoute(&Entry);
            if(!Survey.bPilot&&FVector::Dist2D(Feet,Survey.Routes[14].Steps[0].Feet)<200){Idx=14;Entry=0;}
            EnterTour(Idx+1,Entry*.01);
        }
    }
    if(!bFlying&&!bTour&&!bWaiting&&!Cycling()&&Press(EKeys::E)&&Use(Down(EKeys::LeftShift)||Down(EKeys::RightShift)))return;
    if(Riding()&&Press(EKeys::B)){Leave(true);return;}
    if(Riding()&&Press(EKeys::SpaceBar))RideSpeed();
    if(Ride96.Touring106()&&(Press(EKeys::SpaceBar)||Press(EKeys::Enter))){
        Ride96.Presentation106=ThamesCircuit96::FCircuit::OrbitSeconds106;
    }else if(!Riding()&&!bTour&&Press(EKeys::SpaceBar))RequestHop();
    if(bTour&&Press(EKeys::SpaceBar)){bStop=!bStop;Notify(bStop?TEXT("导览已暂停"):TEXT("继续导览"));}
    if(bTour&&Press(EKeys::B)){RouteSign=-RouteSign;Notify(TEXT("沿原路返回"));}
    if(Press(EKeys::MouseScrollUp))GoalFov=FMath::Max(17.f,GoalFov-4.f);
    if(Press(EKeys::MouseScrollDown))GoalFov=FMath::Min(110.f,GoalFov+4.f);
    const bool bManualLens=!bFlying&&!bTour&&!bCamera&&!Riding();
    if(Press(EKeys::MiddleMouseButton))GoalFov=bManualLens?WalkLens():76.f;
    if(bWaiting)return;
    const FRotator LookStart105=Look;
    // GetInputMouseDelta includes BaseInput's 0.07 scale. Our sensitivity is degrees per count.
    float X=0,Y=0;
    if(PC->PlayerInput)
    {
        X=PC->PlayerInput->GetRawKeyValue(EKeys::MouseX);
        Y=PC->PlayerInput->GetRawKeyValue(EKeys::MouseY);
    }
    const float Multiplier=Options.Sensitivity*FMath::Clamp(Fov/(bManualLens&&!Follow96()?Options.WalkFov:76.f),.27f,1.42f)*(!Cycling()&&Down(EKeys::RightMouseButton)?.42f:1.f);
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
    bPrecision=Down(EKeys::LeftControl)||Down(EKeys::RightControl);
    const double Forward=int(Down(EKeys::W))-int(Down(EKeys::S));
    const double Right=int(Down(EKeys::D))-int(Down(EKeys::A));
    if(!Cycling()&&!bInAir&&!bFlying&&!bCamera&&!bTour&&!Riding()&&!Resting()&&!RidingMetro())
    {
        Gait105=LastGait105;
        const int32 Keys105=(Forward!=0.||Right!=0.)?5+int32(Forward)*3+int32(Right):0;
        const double Steer105=Gait105.Update(Delta,Follow96(),Down(EKeys::LeftAlt),
            FMath::Abs(X)+FMath::Abs(Y)>.0001f,Keys105,LookStart105.Yaw,LookStart105.Pitch,Look.Yaw,Look.Pitch);
        // Turn existing momentum with a held input. Retain ordinary acceleration
        // for key changes and braking, and leave all airborne physics untouched.
        if(FMath::Abs(Steer105)>.00001)
            Speed=Speed.RotateAngleAxis(Steer105,FVector::UpVector);
    }
    if(Cycling())
    {
        auto& Bike=Life.Rig.Bike;
        if(!bInAir)
        {
            const int Shift99=int(Press(EKeys::E))-int(Press(EKeys::Q));
            if(Shift99)
            {
                Bike.Drive.PlayerShift(Shift99);
                THAMES_EVENT96(Display,TEXT("R99 gear=%d step=%d speed=%.2f"),Bike.Drive.gear,Shift99,Bike.Speed*.036);
            }
        }
        Bike.Manual=Down(EKeys::Z);
        // A short correction is progressive on the ground and in the air.
        const double Rider102=Bike.Handling.Key(Right,Delta,Bike.Speed-Bike.Reverse99,Bike.Drive.Corner99(),Bike.Response102);
        const double Direction102=Ride96.InMotion()&&!(Down(EKeys::S)&&Bike.Speed<120.)?Guide96(Rider102):Rider102;
        const double Before102=Bike.Heading;
        Look.Yaw=FRotator::NormalizeAxis(Look.Yaw-Bike.Handling.lag);
        PedalInput(Delta,Down(EKeys::W),Down(EKeys::S),Direction102,Fast,bPrecision,FMath::Abs(X)+FMath::Abs(Y)>.001f);
        const double YawDelta102=FMath::FindDeltaAngleDegrees(Before102,Bike.Heading);
        Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+Bike.Handling.Follow(YawDelta102,Delta,Bike.Damping102,!Follow96()));
        return;
    }
    const double Up=bFlying?(int(Down(EKeys::E))-int(Down(EKeys::Q))):0;
    if(Resting())
    {
        if(Forward==0&&Right==0)
        {
            if(!Options.bThird)
            {
                Look.Pitch=FMath::Clamp(Look.Pitch,-69.,80.);
                Look.Yaw=SeatYaw+FMath::Clamp(FRotator::NormalizeAxis(Look.Yaw-SeatYaw),-107.,107.);
            }
            Speed=FVector::ZeroVector;return;
        }
        LeaveBench();
    }
    if(bTour&&Forward==0&&Right==0)
    {
        PathSpeed=Fast?393.:bPrecision?82.:156.;
        return;
    }
    if(Forward!=0||Right!=0||Up!=0)
    {
        if(!bFlying&&!Riding()&&(bCamera||bTour))GoalFov=WalkLens();
        bTour=false;bStop=false;bCamera=false;LensShift=FVector2D::ZeroVector;
    }
    const FRotator Flat(0,Gait105.Keys?Gait105.Bearing:Look.Yaw,0);
    const FVector Direction=((bFlying?Look:Flat).Vector()*Forward+FRotationMatrix(Flat).GetUnitAxis(EAxis::Y)*Right+FVector::UpVector*Up).GetSafeNormal();
    const double FootPace=Fast?530.:bPrecision?90.:225.;
    const auto& Flight102=ThamesViews102::Pace[Options.AirGear102];
    const double Pace=(bFlying?(Fast?Flight102.Boost:bPrecision?Flight102.Trim:Flight102.Glide):Riding()?(Fast?438.:bPrecision?77.:162.):FootPace)*Options.SpeedScale;
    const double TravelPace=Riding()?(AboardMode==EVisit::Eye?91.:FMath::Min(182.,Pace)):Pace;
    if(bInAir&&bDeck100&&!Cycling()){
        const double Rate=Direction.IsNearlyZero()?.64:3.25;
        Speed+=(Direction*TravelPace-Speed)*(1.-FMath::Exp(-Rate*Delta));Speed.Z=0.;
    }else if(bInAir||bFlying||Riding())
        Speed=FMath::VInterpTo(Speed,Direction*TravelPace,Delta,bInAir?(Direction.IsNearlyZero()?1.64f:4.2f):(Direction.IsNearlyZero()?13.1f:9.7f));
    else
    {
        // Time constants in seconds, identical response on fast and slow displays.
        const bool Braking=Direction.IsNearlyZero();
        const double Rate=Braking?22.:FVector::DotProduct(Direction,Speed)<0.?20.:15.;
        Speed+=(Direction*TravelPace-Speed)*(1.-FMath::Exp(-Rate*Delta));
        if(Braking&&Speed.SizeSquared()<1.)Speed=FVector::ZeroVector;
    }
    if(Speed.SizeSquared()<.75)Speed=FVector::ZeroVector;
}
void AThamesWalker::Advance(float Delta)
{
    if(Unpark107>=0.f&&(Unpark107-=Delta)<=0.f)RaceContacts107(0);
    if(Metro&&Metro->Active()){Metro->Sim(Delta);return;}
    if(Riding()){RideStep(Delta);return;}
    if(Stay96.Open()||bAtlas||bHelp||UI.bTitle||LensDial>=0||bWaiting||Resting())return;
    if(Life.Support100!=INDEX_NONE)FollowCarrier100();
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
            Feet+=UI.bReach?ThamesBanks::Slide(Feet,Speed*Delta,true):Speed*Delta;
            Feet.Z=FMath::Clamp(Feet.Z,-1200.,220000.);
            Feet.X=FMath::Clamp(Feet.X,-1000000.,1000000.);Feet.Y=FMath::Clamp(Feet.Y,-1000000.,1000000.);
            WarmDeck100(Delta);
        }
        else if(bInAir&&bDeck100&&!Cycling())Fall100(Delta);
        else if(bInAir)JumpMotion(Delta);
        else if(Cycling())CycleMotion(Delta);
        else if(!Speed.IsNearlyZero())Walk(Speed*Delta);
        Travelled+=FVector::Dist2D(Feet,Before);
    }
    if(FootTargets.Num()&&TestStart>0)InspectStep(Before);
    LatchedSpeed=FVector::Dist2D(Feet,Before)/FMath::Max(double(Delta),.001);
    if(!bTour&&!bCamera&&LatchedSpeed>1)
    {
        TravelDirection=(Feet-Before).GetSafeNormal2D();
        if(!Cycling()){
            const double Aim=TravelDirection.Rotation().Yaw;
            const double Facing105=Gait105.Keys?Gait105.Bearing:double(AvatarYaw);
            const double Separation=FMath::Abs(FMath::FindDeltaAngleDegrees(Facing105,Aim));
            const bool SideOrBack=!bTour&&!bCamera&&!bFlying&&!bInAir&&Separation>57.;
            AvatarYaw=FMath::FixedTurn(AvatarYaw,float(SideOrBack?Facing105:Aim),Delta*(Separation>131.?339.f:412.f));
        }
    }
    // When standing or hovering keep the last actual movement bearing.
    SetActorLocation(Feet,false);
}
void AThamesWalker::PrepareView(float Delta)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_Camera);
    bool bThird=Follow96()&&(!Metro||!Metro->Active())&&!bCamera&&!bWaiting&&AboardMode!=EVisit::Lift&&!Pocket100.Lens();
    if(!(bAtlas||bHelp||LensDial>=0)){
        LandingDip=FMath::Max(0.,LandingDip-Delta*(6.2-Impact100*2.84));
        if(LandingDip<=0.)Impact100=0.;
    }
    if(bFirst||bFlying||Riding()||(bInAir&&bDeck100)||LandingDip>0.)CurrentEye=Feet.Z+EyeHeight;
    else if(!bThird&&!bInAir&&!bTour&&!bCamera)
    {
        const float EyeGoal=float(Feet.Z)+EyeHeight;
        CurrentEye=EyeGoal+FMath::Clamp(CurrentEye-EyeGoal,-22.f,22.f)*FMath::Exp(-13.f*Delta);
    }
    else CurrentEye=FMath::FInterpTo(CurrentEye,float(Feet.Z)+EyeHeight,Delta,17.f);
    Body=FVector(Feet.X,Feet.Y,CurrentEye-EyeHeight-(3.9+Impact100*6.1)*FMath::Sin(LandingDip*UE_DOUBLE_PI));
    // Approach, turn and sit over a short continuous interval. Walking collision
    // stays on its validated safe point, independent of the cosmetic motion.
    RestWeight=FMath::FInterpConstantTo(RestWeight,Resting()?1.f:0.f,Delta,Resting()?.88f:1.34f);
    SeatApproachBlend=FMath::SmoothStep(0.f,.78f,RestWeight);
    Life.Rig.Seat=FMath::SmoothStep(.35f,1.f,RestWeight);
    Life.Rig.Transfer=FMath::SmoothStep(0.f,.12f,RestWeight)*(1.f-Life.Rig.Seat);
    if(RestWeight>0.f)
    {
        Body=FMath::Lerp(Body,SeatBase,double(SeatApproachBlend))-FVector(0,0,36.*Life.Rig.Seat);
        if(Resting()&&!bThird&&RestWeight<.61f)
        {
            const double Alpha=FMath::SmoothStep(0.,.59,double(RestWeight));
            Look=FRotator(FMath::Lerp(SeatLookStart.Pitch,-3.,Alpha),
                SeatLookStart.Yaw+FMath::FindDeltaAngleDegrees(SeatLookStart.Yaw,double(SeatYaw))*Alpha,0.);
        }
    }
    const bool RideView99=Cycling()&&!bTour&&!bCamera&&!bWaiting&&!bFlying&&LensDistance<=0.;
    const float Wind99=RideView99?FMath::SmoothStep(240.f,2140.f,float(Life.Rig.Bike.Speed)):0.f;
    const auto& Rig102=bFlying?ThamesViews102::Air[Options.AirLens102]:ThamesViews102::Bike[Options.BikeLens102];
    const bool Dynamic102=RideView99||(bFlying&&!bCamera&&!bWaiting&&!bTour&&LensDistance<=0.);
    const float BikeFov99=bThird?Rig102.Fov+Wind99*Rig102.Gain:FMath::Min(106.f,Options.WalkFov+3.f*Wind99);
    Fov=FMath::FInterpTo(Fov,RideView99?BikeFov99:GoalFov,Delta,RideView99?4.3f:9.f);
    CameraPosition=Body+FVector(0,0,EyeHeight);
    if(Cycling()&&!bThird)
    {
        const auto& B=Life.Rig.Bike;
        // Use the rider's supported head position. Rolling a point 1.5 m
        // above the crank with the frame used to throw it ~75 cm sideways.
        const FVector Forward102=FRotator(0,B.Heading,0).Vector();
        const double LookAhead102=FMath::Clamp(B.Grade*.84+B.Nose*.38,-20.,23.);
        const double Height102=(Options.Profile102.Person.Female()?140.4:148.5)+B.Size102().SeatRise+FMath::Clamp(B.Offset100,-8.,8.)+B.Rise99;
        CameraPosition=Body+Forward102*(-20.5-LookAhead102)+FVector(0,0,Height102);
    }
    float Show=0;
    if(bThird)
    {
        const bool Portrait=LensDistance>0. && !Cues.IsEmpty();
        const double Rise102=RideView99?Life.Rig.Bike.Size102().SeatRise*.58:0.;
        const FVector Target=Body+FVector(0,0,Portrait?LensHeight:(Riding()?149.:Dynamic102?Rig102.Target+Rise102:Cycling()?112.:123.+31.*Life.Rig.Seat));
        const double Arm102=Riding()?328.:Dynamic102?Rig102.Boom:Cycling()?418.:353.-51.*Life.Rig.Seat;
        const FVector Goal=Portrait ? Target-Look.Vector()*LensDistance :
            Target-Look.Vector()*Arm102+FRotationMatrix(Look).GetUnitAxis(EAxis::Y)*(Dynamic102?Rig102.Side:49.)+FVector(0,0,Riding()?21.:Dynamic102?Rig102.Rise:17.);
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
    Life.LandPose=FMath::Sin(float(LandingDip)*PI)*float(1.+Impact100*.89);
    Life.Rig.bFlying100=bFlying&&!bCamera&&!bWaiting;
    Life.Rig.AirDrive100=bFlying?FMath::Clamp(LatchedSpeed/1350.f,0.f,1.f):0.f;
    Life.Rig.AirClimb100=bFlying?FMath::Clamp(float(Speed.Z)/620.f,-1.f,1.f):0.f;
    Life.Rig.AirFall100=bInAir&&bDeck100&&!Cycling()?FMath::SmoothStep(55.f,840.f,float(-Lift)):0.f;
    if(Stay96.Open())
    {
        StayView96(Delta);
        if(Stay96.Mirror()){bThird=true;Show=259.f;}
        else if(Stay96.Panel!=ThamesStay96::EPanel::Book&&Stay96.Panel!=ThamesStay96::EPanel::Ride)bThird=false;
    }
    if(bBatch&&Dynamic102){
        static const bool MotionLog102=FParse::Param(FCommandLine::Get(),TEXT("THDash102"));
        if(MotionLog102){
            const auto& B102=Life.Rig.Bike;
            THAMES_EVENT96(Display,TEXT("C102 turn t=%.5f dt=%.5f bike=%d third=%d model=%d xyz=%.3f,%.3f,%.3f air=%d v=%.3f heading=%.5f yaw=%.5f steer=%.4f arm=%.2f age=%.3f pitch=%.3f"),
                double(CueAge),double(Delta),int(Cycling()),int(bThird),B102.Drive.model99,Feet.X,Feet.Y,Feet.Z,int(bInAir),Speed.Size(),B102.Heading,Look.Yaw,B102.Steer,double(Show),B102.Handling.age,B102.Grade);
        }
    }
    Life.Rig.Phone100=Cycling()?0.f:float(Pocket100.Motion);
    Life.Rig.Tap100=Cycling()?0.f:float(Pocket100.Finger);
    // The start cameras are external even when the player saved a handlebar view.
    // Keep the selected lens intact so the cut back occurs before the first lamp.
    if(Ride96.Touring106()&&!Stay96.Open()){bThird=true;Show=355.f;}
    TravellerView(Delta,bThird,Show);
    float Range=Life.Host.IsValid()?Life.Host->PrefetchMetres:44.f;
    float Keep=Life.Host.IsValid()?Life.Host->RetentionMetres:24.f;
    if(!bWaiting&&(!Metro||!Metro->Active()))
    {
        FVector Heading=TravelDirection.IsNearlyZero()?Look.Vector().GetSafeNormal2D():TravelDirection;
        FVector Anchor=CameraPosition;
        // Auxiliary sources describe the player's path, never a camera orbit.
        // Suppress idle turnover, without altering the live primary view or WP radii.
        if(bInAir&&bDeck100){
            Anchor=Feet+FVector(0,0,EyeHeight);
            Heading=Speed.Size2D()>8.?Speed.GetSafeNormal2D():FVector::ZeroVector;
            StreamCourse=FVector::ZeroVector;
        }
        else if(bSteadyStream&&!bFlying&&!bCamera&&!bTour&&!Riding())
        {
            const FVector Pivot=Feet+FVector(0,0,EyeHeight);
            const bool Moving=LatchedSpeed>12.&&!TravelDirection.IsNearlyZero();
            if(StreamCourse.IsNearlyZero()||Moving||FVector::DistSquared2D(Pivot,StreamOrigin)>1600.)
            {
                StreamCourse=Heading;
                StreamOrigin=Pivot;
            }
            Anchor=StreamOrigin;Heading=StreamCourse;
        }
        else StreamCourse=FVector::ZeroVector;
        FVector Target=Anchor+Heading*Range*100;
        if(bTour)Target=Survey.Routes[Route].Sample(RouteAt+RouteSign*Range*100).Feet;
        Lead=FMath::VInterpTo(Lead,Target,Delta,2.44f);
        Trail=FMath::VInterpTo(Trail,Anchor-Heading*Keep*100,Delta,.741f);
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
        const int32 Plate=Exposure96;
        BookSaved96(PhotoSize>0);
        PocketHit100(PhotoSize>0,Plate);
        THAMES_EVENT96(Display,TEXT("THAMES_PHOTO bytes=%lld file=%s"),PhotoSize,*LastPhoto);
        bPendingShot=false;
    }
    // Only scripted frame exports use a film clock. In Shipping, platform
    // frame throttling can ignore FApp's fixed step when PNG readback stalls.
    const float Safe=(bMovie&&bRehearsal)?float(1./MovieFps):FMath::Min(Delta,.12f);
    UI.Time+=Safe;UI.bReduced100=Options.bStill100;
    UI.Tick100(Safe,LatchedSpeed<4.&&!bWaiting&&!bAtlas&&!bHelp&&!bFlying&&!UI.bTitle);
    if(UI.bTitle&&!bWaiting)UI.Restart100+=Safe;
    if(Metro)Metro->Poll(Safe);
    if(Pocket100.RailGoal>=0&&(RidingMetro()||Watching96>=0||Ride96.Active()))Pocket100.RailGoal=-1;
    if(!bWaiting)
    {
        HintTime=FMath::Max(0.f,HintTime-Safe);
        IntroTime=FMath::Max(0.f,IntroTime-Safe);
        FadeTime=FMath::Max(0.f,FadeTime-Safe);
    }
    if(!Options.bClassic103&&!bFittingTest102&&!bWaiting&&bRehearsal&&FParse::Param(FCommandLine::Get(),TEXT("THFitting102"))){
        bFittingTest102=true;BeginFitting102(PC,false);
    }
    if(Folio102.Open){Gait105={};FolioKeys102(PC,Safe);}
    else if(!bBatch||bKeyTest||bPanelTest||bRehearsal)UpdateInput(PC,Safe);
    if(bLandWhenReady&&bFlying&&!bWaiting&&!bHelp&&!bAtlas)ReturnOnFoot();
    IsReady(Safe);
    Life.StepClock(bWaiting?0.:(bMovie?1./MovieFps:double(Safe)),CameraPosition);
    if(!bWaiting)
    {
        if((StreamingPoll-=Safe)<=0){bStreaming=!CheckStreaming();StreamingPoll=.115f;}
        if(!Folio102.Open&&(!bTourTest||TestStart>0))Advance(bMovie?float(1./MovieFps):Safe);
    }
    // Rendered evidence uses the same film clock for physics and timing. The live race still uses the real frame interval.
    if(Ride96.PendingTrail106.IsValid())Ride96.FinishTrail106(false);
    if(Ride96.Active()&&!bWaiting)StepCircuit96(double(bMovie&&bRehearsal?Safe:Delta));
    PocketTick100(PC,Safe);
    PrepareView(Safe);
    if(Folio102.Open)PoseFolio102(PC,Safe);
    Palm100();
    ObserveAir100(Safe);
    if(!bWaiting&&bTourTest&&TestStart<=0)LatchedSpeed=0;
    if(StreamPilot)
    {
        const int32 Mode=bWaiting?1:(Riding()||(Metro&&Metro->Active()))?2:bCamera?3:bFlying?4:bTour?5:(Cycling()&&bSteadyStream)?6:0;
        const bool Paused=Folio102.Open||UI.bTitle||bHelp||bAtlas||bStop||LensDial>=0||Stay96.Panel==ThamesStay96::EPanel::Garage||Stay96.BikeSheet106();
        FVector Bend=FVector::ZeroVector;
        if(Mode==5&&LatchedSpeed>40.)
        {
            const double Base=Life.Host.IsValid()?Life.Host->PrefetchMetres:44.;
            const auto& Road=Survey.Routes[Route];
            Bend=Road.Sample(RouteAt+RouteSign*(Base+12.)*100.).Feet-Road.Sample(RouteAt+RouteSign*Base*100.).Feet;
        }
        StreamPilot->Step(CameraPosition,Lead,TravelDirection,Bend,LatchedSpeed,Delta,Mode==0||Mode==5||Mode==6,Paused,bStreaming,Mode);
    }
    if((!(bInAir&&bDeck100)&&!bFlying)||bCamera||bWaiting)Life.Approach100=INDEX_NONE;
    Life.Metro104=Metro;
    Life.bVisitor=!UI.bTitle&&!bFlying&&!bWaiting&&!Riding()&&(!Metro||!Metro->Active());Life.Visitor=Feet;
    Life.BikeAxis104=Life.bVisitor&&Cycling()?FRotator(0.,Life.Rig.Bike.Heading,0.).Vector():FVector::ZeroVector;
    Life.AheadCount104=0;
    Life.bRidingCabin=AboardMode==EVisit::Eye;
    if(Life.bRidingCabin)Life.ActivePivot=Cabin;
    Life.Update(bWaiting?0.:(bMovie?1./MovieFps:double(Safe)),CameraPosition);
    if(Ambience)
    {
        Ambience->Listen(Life,CameraPosition,Look,Options.Weather,bWaiting||bFlying||bAtlas||bHelp||bStop||bInAir||Cycling()||UI.bTitle?0:LatchedSpeed,Options.Audio,bWaiting,bMovie?float(1./MovieFps):Safe,Metro.Get(),bInAir,
            Ride96.InMotion()?float(FMath::Max3(Ride96.Fx.Push,Ride96.Fx.Tune,Ride96.Fx.Nitro)):0.f,
            Ride96.InMotion()?float(Ride96.Fx.Pulse):0.f);
    }
    PC->SetControlRotation(Look);
    Meter.Measure(GetWorld(),CameraPosition,Look,bStreaming,Life.NumLive,Life.ActiveLights.Num(),Life.Pending);
    if(bBatch)TestFrame(Safe);
}
