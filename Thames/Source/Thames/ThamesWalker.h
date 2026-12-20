#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "WorldPartition/WorldPartitionStreamingSource.h"
#include "ThamesData.h"
#include "ThamesOptions.h"
#include "ThamesLife.h"
#include "ThamesMeter.h"
#include "InputCoreTypes.h"
#include "ThamesInterface.h"
#include "ThamesLocalGuide.h"
#include "ThamesTube.h"
#include "ThamesWalker.generated.h"

UCLASS()
class THAMES_API AThamesGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AThamesGameMode();
};

UCLASS()
class THAMES_API AThamesHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    void DrawWelcome(class AThamesWalker& P,struct FThamesInk& D);
    void DrawSettings(class AThamesWalker& P,struct FThamesInk& D);
    void DrawLondon(class AThamesWalker& P,struct FThamesInk& D,bool Mini);
    void DrawDialogue(class AThamesWalker& P,struct FThamesInk& D);
    void DrawSkyline(struct FThamesInk& D,float X,float Y,float K);
    void DrawBrand(class AThamesWalker& P,struct FThamesInk& D,float X,float Y,float K);
};

UCLASS()
class THAMES_API AThamesWalker : public APawn,public IWorldPartitionStreamingSourceProvider
{
    GENERATED_BODY()
    friend class AThamesHUD;
public:
    AThamesWalker();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& Out) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual bool GetStreamingSources(TArray<FWorldPartitionStreamingSource>& Out) const override;
    virtual const UObject* GetStreamingSourceOwner() const override {return this;}
    virtual FVector GetPawnViewLocation() const override {return CameraPosition;}
    virtual FRotator GetViewRotation() const override {return Look;}
private:
    FThamesSurvey Survey;
    FThamesOptions Options;
    FThamesLife Life;
    FThamesMeter Meter;
    UPROPERTY(Transient) TObjectPtr<class UThamesSound> Ambience;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Plan;
    bool bAtlas=false;
    TSharedPtr<struct FThamesKensington> Kensington;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> WestChart;
    bool bWestPage=false;
    int32 WestTrial=0;
    bool bTubeTransfer=false;
    const ThamesTube::FStop* TubeDestination() const;
    int32 PlaceCount() const;
    bool ValidPlace(int32 ID) const;
    const ThamesLocalGuide::FEntry* GuideEntry(int32 ID) const;
    void SetPlanRegion(bool West);
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> HighStreet;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> InkMasks;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Logotype;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> SkyPlates;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> GuidePictures;
    ThamesUI::FPage UI;
    TSharedPtr<class SEditableText> QueryBox;
    TSharedPtr<class SWidget> QuerySlot;
    void OpenQuery(APlayerController* PC);
    void CloseQuery(APlayerController* PC);
    void ReadInk();
    void PointerMode(APlayerController* PC,bool bOpen);
    void Welcome(APlayerController* PC,bool Open);
    FKey MenuInput(APlayerController* PC);
    void GoToLocation(APlayerController* PC,int32 ID);
    void IndexPlaces();
    void FocusPlace(int32 ID,bool Zoom);
    void GuideAction(APlayerController* PC,int32 Code);
    void LoadJournal();
    void StoreJournal();
    FVector Where(int32 ID) const;
    FString PlaceTitle(int32 ID) const;
    int32 KindOfPlace(int32 ID)const;
    void SampleInterface(APlayerController* PC);
    bool bJournalRead=false;
    int Spot=0;
    int HoverAction=-1,QueuedWeather=0;
    void HelpScreen(APlayerController* PC,bool bShow);
    FKey HelpPointer(APlayerController* PC);
    FKey PanelHit(float X,float Y,bool bClick);
    FString LastPhoto;
    FVector2D LastMouse=FVector2D::ZeroVector;
    void ShowPlan(APlayerController* PC, bool bVisible);
    void MapKeys(APlayerController* PC);
    FVector StandingPlace(int Selection) const;
    void Visit(int Selection);
    void PrepareAtlas(bool bWithGallery=false);
    FVector Feet=FVector::ZeroVector,Speed=FVector::ZeroVector,CameraPosition=FVector::ZeroVector,Body=FVector::ZeroVector;
    FVector LastGood=FVector::ZeroVector,TravelDirection=FVector::ZeroVector,Lead=FVector::ZeroVector,Trail=FVector::ZeroVector;
    FRotator Look=FRotator::ZeroRotator,LastGoodView=FRotator::ZeroRotator;
    FVector2D LensShift=FVector2D::ZeroVector;
    float EyeHeight=168.2f,Fov=76,AvatarYaw=0,CurrentEye=0,StepPhase=0;
    float FollowArm=328.f,GoalFov=76;
    int Route=14,Lens=0,LensDial=-1;
    double RouteAt=0,RouteSign=1,Travelled=0,PathSpeed=156,BackAt=0;
    bool bFirstPersonBody=true;
    ThamesBody::FSlide Slide;
    bool bSlideMoving=false;
    FVector SlideHeading=FVector::ZeroVector;
    bool bStagedStreaming=true;
    TSharedPtr<struct FThamesWalkPacing> WalkPacing;
    int32 WalkProbeRadius=0;
    float PredictionScale=.65f;
    bool bBooted=false,bContent=false,bWaiting=false,bStreaming=true,bFirst=true,bStand=false,bAborting=false;
    bool bCamera=false,bFlying=false,bTour=false,bHelp=false,bStats=false,bLegends=true,bOverlay=false;
    bool bDolly=false,bPreserveLast=false,bManualPan=false,bStop=false,bReturn=false,bInputBlocked=false;
    float TourYaw=0,TourPitch=0,IntroTime=0,HintTime=0,TravelTimer=0,Steady=0,StreamingPoll=0,LandingWait=0,FadeTime=0;
    float Stride=0,ShowHelpDelay=0,LookAge=0,LatchedSpeed=0;
    int WaitTicks=0,LostFloor=0,GroundChecks=0,GroundMiss=0,Blocked=0,Screen=0,Panel=0;
    FString Hint,Dial,RecordPath;
    FString SkyTitle() const;
    void Initialise(APlayerController* PC);
    enum class EVisit : uint8 { Shore,Launch,Eye,Lift };
    EVisit AboardMode=EVisit::Shore;
    FVector PierReturn=FVector::ZeroVector,DeckPoint=FVector::ZeroVector,Cabin=FVector::ZeroVector;
    FRotator PierLook=FRotator::ZeroRotator;
    double Revolved=0.,BowYaw=0.;
    int32 RideRate=0;
    bool Riding() const{return AboardMode!=EVisit::Shore;}
    EVisit NearbyRide() const;
    FString RidePrompt() const;
    void Board(EVisit Choice);
    void Leave(bool bBack);
    void RideStep(float Delta);
    void RideSpeed();
    void TakeLift(int32 I);
    void LiftStep(float Delta);
    void VisitStop(bool bWheel);
    float RideArm(const FVector& Target,const FVector& Line,float Reach) const;
    FVector CabinCentre() const;
    FString Interaction() const;
    bool AtDoor() const;
    bool Use();
    void UpdateInput(APlayerController* PC,float Delta);
    void Advance(float Delta);
    void PrepareView(float Delta);
    void Preload(const FVector& P,bool bRequireGround);
    void IsReady(float Delta);
    void TeleportLens(int Number,bool bFixed);
    void EnterTour(int Number,double StartMetres=0);
    void ReturnOnFoot();
    void Notify(const FString& Message,float Seconds=2.6f);
    bool Ray(const FVector& A,const FVector& B,FHitResult& Hit) const;
    bool Floor(const FVector& P,FVector& Contact,bool bDeep=false,FVector* Surface=nullptr) const;
    bool CanStand(const FVector& P) const;
    bool Step(const FVector& Origin,const FVector& Delta,FVector& Result,FVector* Surface=nullptr) const;
    void Walk(const FVector& Move);
    // On-foot arc. Feet and LastGood are intentionally separate while airborne.
    bool bInAir=false;
    double Lift=0, AirAge=0, LandingDip=0, ArcTop=0;
    int32 Hops=0, Landings=0, Bonks=0, Recoveries=0;
    FVector LaunchPoint=FVector::ZeroVector;
    void StopJump();
    void RequestHop();
    void JumpMotion(float Delta);
    void Travel(float Delta);
    bool CheckStreaming();
    int PickRoute(double* Entry=nullptr) const;
    void RefreshSettings(APlayerController* PC,bool Resize=false);
    void SetWeather(int Sky);
    void PointAt(int Number);
    // Reproducible packaged-build harness. All captures use the actual player camera and streaming sources.
    bool bBatch=false,bTourTest=false,bShot=false,bSpin=false,bMovie=false,bCaptureSent=false,bNoHud=false,bFrameWait=false,bDone=false;
    bool bKeyTest=false,bPlaceTest=false,bHadThird=false,bControlPassed=false,bTurned=false,bEscapedTour=false;
    bool bPanelTest=false,bPanelPassed=false,bMenuHold=false;
    int MenuStage=0;
    double MenuNext=0,NextGraphicsCheck=0;
    void InspectPanel();
    int KeyEvent=0;
    float KeyStartYaw=0;
    void ExerciseControls(float Delta);
    // Off-guide collision and access QA. Only read for a dedicated test run.
    TArray<FVector> FootTargets;
    double FurthestOffRoute=0,NextFootSample=0,FootStall=0,FootRise=0,FootDrop=0;
    double TestWait=0,TestResume=0;
    int FootTarget=0,StepsUp=0,StepsDown=0;
    bool bFootArrived=false,bCheckEnd=false;
    bool BeginOnFootTest(const FString& Targets);
    void SteerOnFootTest(float Delta);
    void InspectStep(const FVector& Old);
    bool bStoreFrames=false,bPendingShot=false,bTestStats=false,bAutoWalk=false,bGroundAudit=false;
    int ShotIndex=0,MovieIndex=0,MovieLength=0,CurrentLeg=0,WaitFrames=0,PhotoFrame=0;
    double LastSurveyPlateTime=0;
    double RunSeconds=0,WarmSeconds=5,TestAge=0,ShotHold=0,MaxTravel=0,TestStart=0,MovieFps=30;
    double ShotLoadStarted=0,LastProgress=0,SpinInterval=20,CaptureSettle=2.25,AuditNext=0;
    FString ShotFile;
    TArray<FIntPoint> Frames;
    TSharedPtr<struct FThamesMeshProbe> MeshProbe;
    void BootTest();
    bool bRehearsal=false;
    TArray<FString> Cues;
    int32 Cue=0;
    double CueAge=0;
    FString BodyChecks;
    double LensDistance=0.,LensHeight=0.;
    bool BeginRehearsal();
    void Rehearse(float Delta);
    void PrepareShot();
    void TestFrame(float Delta);
    void FinishTest(bool bOK);
    void SetRouteStatus(const TCHAR* Event);
};
