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
#include "ThamesStay96.h"
#include "ThamesCircuit96.h"
#include "ThamesPhone100.h"
#include "ThamesService102.h"
#include "ThamesFolio102.h"
#include "ThamesStride105.h"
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
    void DrawCourse96(AThamesWalker& P,FThamesInk& D,bool Select);
    void DrawStay96(AThamesWalker& P,FThamesInk& D);
    void DrawDialogue(class AThamesWalker& P,struct FThamesInk& D);
    void DrawLaunch100(AThamesWalker& P,FThamesInk& D);
    void DrawBrand(class AThamesWalker& P,struct FThamesInk& D,float X,float Y,float K);
};

UCLASS()
class THAMES_API AThamesWalker : public APawn,public IWorldPartitionStreamingSourceProvider
{
    GENERATED_BODY()
    friend class AThamesHUD;
    friend struct FThamesRig;
    friend struct FThamesMetro;
    friend struct FAcoustic100;
    friend class UThamesSound;
    TSharedPtr<struct FThamesMetro> Metro;
    double RailAwait=0.;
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
    TSharedPtr<struct FThamesTransit198> Resident198;
    void MotionCheck105(const FString& Label)const;
    bool Transit198Pose(float Delta,bool Third,bool Visible,const FVector& Origin,float Facing,float Pace);
    void Transit198Camera(FMinimalViewInfo& Out) const;
    void Transit198Release();
    bool Transit199Fitting(float Delta);
    double Transit199Height() const;
    USceneComponent* PalmAnchor104() const;
    bool FittingReady104() const;
    void NoteCast104(float Delta,bool bEye104);
    FThamesMeter Meter;
    TSharedPtr<struct FThamesStreamPilot> StreamPilot;
    UPROPERTY(Transient) TObjectPtr<class UThamesSound> Ambience;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Plan;
    bool bAtlas=false;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> HighStreet;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> InkMasks;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> RacePaper102;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Chart106;
    int Loaded106=INDEX_NONE;
    float Projection106[9]={};
    void SelectChart106(int Pick);
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Logotype;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Quay105;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> SkyPlates;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> GuidePictures;
    ThamesUI::FPage UI;
    TSharedPtr<class FThamesReachAtlas> ReachAtlas;
    TSharedPtr<class SEditableText> QueryBox;
    TSharedPtr<class SWidget> QuerySlot;
    void OpenQuery(APlayerController* PC);
    void CloseQuery(APlayerController* PC);
    void ReadInk();
    void Setting100(int Index);
    void Back100(APlayerController* PC);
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
    // Underground travel preloads a different street. Keep map and streaming poses separate.
    FVector MapPosition() const;
    double MapHeading() const;
    bool RidingMetro() const;
    void ShowPlan(APlayerController* PC, bool bVisible);
    void MapKeys(APlayerController* PC);
    FVector StandingPlace(int Selection) const;
    void Visit(int Selection);
    void PrepareAtlas();
    FVector Feet=FVector::ZeroVector,Speed=FVector::ZeroVector,CameraPosition=FVector::ZeroVector,Body=FVector::ZeroVector;
    // Plant the auxiliary streaming sources at rest. Never pin the view itself.
    FVector StreamCourse=FVector::ZeroVector,StreamOrigin=FVector::ZeroVector;
    bool bSteadyStream=true;
    FVector LastGood=FVector::ZeroVector,TravelDirection=FVector::ZeroVector,Lead=FVector::ZeroVector,Trail=FVector::ZeroVector;
    FRotator Look=FRotator::ZeroRotator,LastGoodView=FRotator::ZeroRotator;
    FVector2D LensShift=FVector2D::ZeroVector;
    float EyeHeight=168.2f,Fov=76,AvatarYaw=0,CurrentEye=0,StepPhase=0;
    ThamesStride105::FStride Gait105;
    float FollowArm=328.f,GoalFov=76;
    ThamesStay96::FState Stay96;
    FThamesFolio102 Folio102;
    bool bFittingTest102=false;
    void BeginFitting102(APlayerController* PC,bool First,bool Dressing=false);
    void ExitFitting102(APlayerController* PC,bool Save);
    void FolioKeys102(APlayerController* PC,float Dt);
    void PoseFolio102(APlayerController* PC,float Dt);
    void ViewFolio102(FMinimalViewInfo& Out)const;
    void PaintFolio102(FThamesInk& D);
    FThamesGarage102 Garage102;
    void EnterGarage102();
    void LeaveGarage102(bool Save);
    void GarageKeys102(APlayerController* PC,float Delta,int32 Code);
    void ShowGarage102(float Delta);
    void GarageEye102(FMinimalViewInfo& Out)const;
    void PaintGarage102(FThamesInk& D);
    bool InRoom96() const {return ThamesStay96::Upstairs(Feet);}
    bool Interior96() const {return InRoom96()||ThamesStay96::Lobby(Feet);}
    bool Follow96() const {return InRoom96()&&!bFlying&&!bCamera?Stay96.bThird:Options.bThird;}
    float WalkLens() const {return Follow96()?73.f:Options.WalkFov;}
    ThamesStay96::EPlace FindPlace96() const;
    FString HomeHint96() const;
    bool HomeUse96();
    void HomeTransfer96(const ThamesStay96::FSpot& To,const TCHAR* Caption,double Pitch=-5.);
    void BeginStay96(ThamesStay96::EPanel Page);
    void EndStay96(bool Save);
    void StayKeys96(APlayerController* PC,float Delta);
    void StayView96(float Delta);
    void TakePhoto96();
    ThamesPocket::FHandset Pocket100;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> PocketPhoto100;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> PocketArt104;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> PocketStreetPhoto104;
    void PocketAsset104(bool ArtOnly=false);
    void PocketView104(APlayerController* PC,int Scene,int From);
    void PocketFocus104(float Delta,bool Immediate=false);
    void PocketRelease104();
    void PocketExpose104();
    void PocketCollect104(bool Load);
    void PocketLog104(const TCHAR* Event)const;
    UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> Device100;
    void PhoneOpen100(APlayerController* PC,bool Show);
    void PhonePage100(APlayerController* PC,ThamesPocket::EApp Page);
    void PocketInput100(APlayerController* PC);
    void PocketTick100(APlayerController* PC,float Delta);
    void PocketPaint100(FThamesInk& D);
    void Palm100();
    void PocketRead100();
    void PocketSave100();
    void PocketParse100();
    void PocketPreview100();
    void PocketHit100(bool bSaved,int ID);
    void PocketStreet100(int To=-1);
    void PocketBook100();
    int PocketLens100()const;
    void PocketPin100(int Item);
    void PocketState100(const TCHAR* Name)const;
    void OpenBook96();
    void BookKeys96(APlayerController* PC,FKey Intent);
    void DrawBook96(FThamesInk& D);
    void BookCommit96();
    void BookShot96();
    void BookSaved96(bool bSaved);
    void BookPreview96();
    void DrawCompass96(FThamesInk& D)const;
    bool BookPin96(FVector& P) const;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> PagePhoto96;
    int32 PageSequence96=0,Watching96=INDEX_NONE,Exposure96=INDEX_NONE;
    FString SelectedPrint96;
    bool bEnlarged96=false,bDecoding96=false,bReading96=false;
    // The only scripted account allowed to save is the sandbox checked in Options::Read.
    bool Ephemeral96() const { return (bBatch||Options.bTest)&&!Options.bTestProfile; }
    ThamesCircuit96::FCircuit Ride96;
    UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> RaceKit98;
    UPROPERTY(Transient) TArray<TObjectPtr<class UProceduralMeshComponent>> Sections106;
    void CreateRaceKit98();
    void PickupMeshes99();
    // Short rolling road tape. Static samples persist while screen space and velocity change.
    struct FDatum102 {
        int32 Tick=MIN_int32;
        FVector Point=FVector::ZeroVector,Across=FVector::ZeroVector;
        double Arc=0.,Curvature=0.,Envelope=0.,Apex=0.;
        bool Gap=false,Branch=false;
    };
    TArray<FDatum102> LaneCache102;
    uint32 LaneBits102=0;
    int32 LaneFlag102=-1;
    double PaintClock102=-1.,InkSpeed102=0.;
    UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> RoadInk102;
    void RoadGuide102(double Dt);
    void ClearGuide102();
    UPROPERTY(Transient) TArray<TObjectPtr<class UProceduralMeshComponent>> Pickup99;
    TArray<int32> PickupIndex99;
    UPROPERTY(Transient) TArray<TObjectPtr<class UProceduralMeshComponent>> Claim102;
    UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> Slip102;
    void SpawnTrail102(double Dt);
    void EndTrail102();
    void RemoveRaceKit98();
    void ForkKey98();
    void GiftKey98();
    void RaceRejoin98(bool Missed);
    void CheckFork98();
    bool TrackKit98(double Before,double Dt);
    bool Ramp98(const FVector& Move,FVector& Result,double& Angle);
    bool RacePier98(double Top,double Bottom,double& Height);
    FVector RailMove106(const FVector& Move,double Dt);
    bool ContactDeck106(const FVector& P,double& Height,double* Angle=nullptr)const;
    void StageCamera106(FMinimalViewInfo& Out);
    void Countdown106(double Dt);
    void TickLights106(int Stage);
    double SpeedKit98(double SpeedCm,double Old,double Dt,bool Brake,bool Pedal)const;
    void OpenCircuit96();
    void RideKeys96(APlayerController* PC,FKey Intent);
    void StartCircuit96(int32 Track);
    void StepCircuit96(double Dt);
    void RidePackStep(double Dt);
    void StopCircuit96(bool Note);
    double Guide96(double Manual);
    double SafetyPace96(double V,double Old,double Dt) const;
    void CourseMap96(FThamesInk& D,FVector2D Origin,double Magnification,bool bSmall) const;
    int32 Desk96=0;
    TArray<FString> Album96;
    FString AlbumFolder96()const;
    int Route=14,Lens=0,LensDial=-1;
    double RouteAt=0,RouteSign=1,Travelled=0,PathSpeed=156,BackAt=0;
    bool bBooted=false,bContent=false,bWaiting=false,bStreaming=true,bFirst=true,bStand=false,bAborting=false;
    bool bCamera=false,bFlying=false,bTour=false,bHelp=false,bStats=false,bLegends=true,bOverlay=false,bPrecision=false;
    bool bDolly=false,bPreserveLast=false,bManualPan=false,bStop=false,bReturn=false,bInputBlocked=false;
    float StandDelay104=0.f;
    uint8 Return104=0;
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
    int32 WalkFocus98=INDEX_NONE,Flavour98=0;
    uint32 WalkMarks98=0;
    double WalkMoment98=0.;
    bool bWalkMenu98=false;
    void ReadWalkLog98();
    void MarkWalkUp98(int32 K);
    int32 NextWalkUp98() const;
    int32 AtWalkUp98() const;
    FString WalkUpHint98() const;
    bool UseWalkUp98();
    bool WalkInput98(APlayerController* PC);
    bool DrawWalkUp98(FThamesInk& D) const;
    void CloseWalkUp98();
    bool bStreetSeats99=false;
    bool bStreetSeats101=false;
    bool bStreetSeats103=false;
    int32 BenchIndex=INDEX_NONE;
    FVector SeatBase=FVector::ZeroVector;
    float SeatYaw=0.f,RestWeight=0.f,ApproachYaw=0.f,SeatApproachBlend=0.f;
    FRotator SeatLookStart=FRotator::ZeroRotator;
    int32 FindBench() const;
    bool SitOnBench();
    bool SeatApproach(int32 At,const FVector& From) const;
    void AuditBench(int32 At,bool bStream);
    void LeaveBench(bool bCut=false);
    bool Resting() const {return BenchIndex!=INDEX_NONE;}
    // An override applies only to the current weather. Automatic in night rain.
    int32 UmbrellaWeather=INDEX_NONE;
    bool bUmbrellaWanted=false,bUmbrellaOpen=false,bShelter=false;
    float ShelterIn=0.f;
    bool WantsUmbrella() const;
    void UpdateUmbrella(float Delta);
    void TravellerView(float Delta,bool bThird,float Arm);
    void ToggleUmbrella();
    bool Use(bool bLongCruise=false);
    void UpdateInput(APlayerController* PC,float Delta);
    void Advance(float Delta);
    void PrepareView(float Delta);
    void Preload(const FVector& P,bool bRequireGround);
    void IsReady(float Delta);
    void TeleportLens(int Number,bool bFixed);
    void EnterTour(int Number,double StartMetres=0);
    void ReturnOnFoot();
    // Static model contact is independent of WP's visible proxy state and of the lens.
    TSharedPtr<struct FDeckQuery100> Deck100;
    bool bDeck100=false,bSliding100=false;
    double NextCast100=0.,SlopeAge100=0.,Impact100=0.,SpeedAtContact100=0.;
    FVector SlideNormal100=FVector::UpVector;
    bool Chart100();
    void RaceContacts107(uint8 Active);
    float Unpark107=-1.f;
    uint8 RoadMask107=0;
    void Fly100();
    FTransform Carrier100=FTransform::Identity;
    void FollowCarrier100();
    void ReleaseCarrier100();
    void WarmDeck100(double Dt);
    bool Cast100(const FVector& A,const FVector& B,FVector& Q,FVector& N,int32& Surface,int32 Mask=31,double MinUp=.005)const;
    bool Under100(const FVector& A,const FVector& B,FVector& Q,FVector& N,int32& Surface)const;
    bool StepDeck100(const FVector& At,const FVector& D,FVector& Result,bool* Drop)const;
    bool DeckFloor100(const FVector& At,FVector& Q,double Depth)const;
    bool FreeSpan100(const FVector& At,const FVector& Delta,FVector& Normal)const;
    void Fall100(float Dt);
    void AirNote100(const TCHAR* Key)const;
    void ObserveAir100(float Dt)const;
    bool bFreeDrop=false,bRoofWalk=false,bLandWhenReady=false;
    TSharedPtr<struct FThamesRooftops> Rooftops;
    void WarmRooftops();
    bool RoofPoint(const FVector& P,double Top,double Bottom,double& Z)const;
    bool RoofSupport(const FVector& At,double Top,double Bottom,FVector& Point)const;
    bool Cycling()const{return Life.Rig.Bike.Active;}
    void ToggleCycle();
    void ParkCycle();
    bool CycleClear(const FVector& Origin,const FVector& Forward,double& Grade,bool Both,FTread100* Wheels=nullptr)const;
    bool Treads100(const FVector& Origin,const FVector& Forward,FTread100& Wheels,bool Both)const;
    void Tilt100(const FTread100& Wheels,const FVector& Next,double Grade,double Dt,bool Back);
    void BikeTap100(double Dt)const;
    void PedalInput(float Delta,bool Push,bool Brake,double Side,bool Fast,bool Slow,bool Pan);
    // contact 1 local person, 2 live street vehicle, 3 placed geometry. Fraction is
    // the continuous collision time, never a request to move the player.
    int32 LaneContact104(const FVector& At,const FVector& Axis,const FVector& Move,double Grade,bool Fit,double& Fraction,FVector* OutNormal=nullptr) const;
    bool Deflect105(const FVector& Motion,const FVector& Wall,int32 Kind,bool Shield,bool Air);
    void CycleMotion(float Delta);
    void Notify(const FString& Message,float Seconds=2.6f);
    bool Ray(const FVector& A,const FVector& B,FHitResult& Hit) const;
    bool Floor(const FVector& P,FVector& Contact,bool bDeep=false) const;
    bool CanStand(const FVector& P) const;
    bool Step(const FVector& Origin,const FVector& Delta,FVector& Result,bool* Drop=nullptr) const;
    void Walk(const FVector& Move);
    // On-foot arc. Feet and LastGood are intentionally separate while airborne.
    bool bInAir=false;
    double Lift=0, AirAge=0, LandingDip=0, ArcTop=0;
    int32 Hops=0, Landings=0, Bonks=0, Recoveries=0;
    FVector LaunchPoint=FVector::ZeroVector;
    void StopJump(bool Resolved=false);
    void LeaveLedge(const FVector& Delta);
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
    void BootTest();
    bool bRehearsal=false;
    TArray<FString> Cues;
    int32 Cue=0;
    double CueAge=0;
    double LensDistance=0.,LensHeight=0.;
    bool BeginRehearsal();
    void Rehearse(float Delta);
    void PrepareShot();
    void TestFrame(float Delta);
    void FinishTest(bool bOK);
    void SetRouteStatus(const TCHAR* Event);
};
