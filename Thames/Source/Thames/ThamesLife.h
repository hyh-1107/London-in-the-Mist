#pragma once
#include "CoreMinimal.h"
#include "ThamesOptions.h"
#include "ThamesLighting.h"
#include "ThamesBody.h"
#include "Async/MappedFileHandle.h"
#include "ThamesLift.h"
#include "ThamesConcourse.h"
#include "Engine/StreamableManager.h"

class UStaticMesh;
class UTextureCube;
class UInstancedStaticMeshComponent;
class ULocalLightComponent;
class UMaterialInstanceDynamic;
class UMaterialParameterCollectionInstance;
class AThamesBindings;
class AThamesDistrict;
class ASkyLight;
class ADirectionalLight;
class AExponentialHeightFog;
class APostProcessVolume;
class UStaticMeshComponent;

struct FThamesLife
{
    struct FInstance
    {
        FTransform At;
        FVector Pivot;
        int Track=-1;
        int FleetRoot=INDEX_NONE;
        int8 FleetSide=0;
        bool bOffstage=false;
        int32 PassengerSeed=0;
        int Eye=0;
        int32 Local=INDEX_NONE;
        // Local action on a spatially streamed mechanism, independent of traffic tracks.
        uint8 Dial=0;
        double Far=0;
        bool bVisible=false;
    };
    struct FCompany
    {
        FString Id;
        TSoftObjectPtr<UStaticMesh> Model;
        TSharedPtr<FStreamableHandle> Ticket;
        TWeakObjectPtr<UInstancedStaticMeshComponent> Group;
        TArray<FInstance> Members;
        TArray<FTransform> Current,Previous;
        TArray<int> Selection,Last;
        FVector Hand=FVector::ZeroVector;
        int32 Dry=-1;
        double PavementNearest=DBL_MAX;
        bool bPavement=false;
        double Seen=-20;
        double Next=0;
        bool bEye=false,bCrowd=false,bWater=false,bGull=false,bVehicle=false,bRail=false;
    };
    struct FPractical : FThamesLighting::FFixture
    {
        FTransform Mount;
        float Score=0,Gain=1,Start=0,Target=0;
        bool bShow=false;
        TWeakObjectPtr<ULocalLightComponent> Light;
    };
    TArray<FCompany> Companies;
    TArray<FPractical> Lamps;
    TArray<int32> NearbyLamps;
    FVector LightAnchor=FVector::ZeroVector;
    bool bLightIndexValid=false;
    struct FClip
    {
        uint32 Offset,Count;
        float Period;
        int32 Parent,Kind;
    };
    // Destruction order matters: unmap the view before closing the file.
    TUniquePtr<IMappedFileHandle> ClipFile;
    TUniquePtr<IMappedFileRegion> ClipView;
    TArray<uint8> Keys;
    const uint8* ClipData() const { return ClipView ? ClipView->GetMappedPtr() : Keys.GetData(); }
    TArray<FClip> Clips;
    // The source format remains interleaved. Cooked readers keep a single copy
    // of equal channels and only one sample for a constant channel.
    struct FCurve
    {
        int32 Block,Stride;
    };
    struct FPose
    {
        FCurve Position,Rotation,Scale;
    };
    TArray<TArray<float>> Curves;
    TArray<FPose> Poses;
    const float* CurveAt(FCurve C,uint32 I) const { return Curves[C.Block].GetData()+C.Stride*I; }
    int64 ClipBytes=0,VerifiedKeys=0;
    bool ReadCurves(FArchive& Reader,bool bVerify);
    TArray<FVector> Deflection;
    int32 KeyBase=0;
    bool OpenClips(int32 Original);
    bool bReplay=false,bCheckMotion=false;
    double MaximumMove=0;
    int32 MaximumId=-1;
    int64 SamplesChecked=0;
    FThamesLifts Lift;
    FThamesConcourse Concourse;
    FVector Visitor=FVector::ZeroVector;
    bool bVisitor=false;
    void Passersby(float Delta,const FVector& Camera);
    void MakeRoom(const FVector& P,FVector Heading,FVector& Prev,float Delta);
    // Cyclic arclength paths, in UE centimetres. Grid entries are IDs, never asset references.
    struct FWalkLane
    {
        int32 First,Steps,Member,Count;
        float Hz,X,Y,Radius;
    };
    struct FWalker
    {
        int32 Company;
        int32 Umbrella=-1;
        float Start,Scale;
        FVector Offset=FVector::ZeroVector;
        bool bShowing=false;
    };
    TArray<FWalkLane> WalkLanes;
    TArray<FWalker> Walkers;
    TArray<FVector3f> Footfalls;
    TArray<int32> NearbyLanes;
    TMap<FIntPoint,TArray<int32>> WalkGrid;
    FIntPoint WalkerCell=FIntPoint(MAX_int32,MAX_int32);
    bool OpenPavements(int32 Expected);
    struct FWestRoad
    {
        TArray<FVector3f> Path;
        double Hz=0,Phase=0;
        int32 Cars=0;
    };
    TArray<FWestRoad> WestRoads;
    TArray<FTransform> WestCars;
    int32 WestFirstLane=MAX_int32,WestFirstCompany=INDEX_NONE;
    bool OpenWestStreets();
    void StepWestCars(const FVector& Camera,float Delta);
    TMap<int32,FVector> Grips;
    void StepPavements(const FVector& Camera,float Delta);
    int32 OnPavement=0;
    // Dimensions are in cm, projected onto the imported vehicle's local axes.
    struct FDriver
    {
        int32 Root=-1,Leader=-1;
        double Gap=0,Nominal=1,Left=0,Front=0,Rear=0,Top=0;
        double Lag=0,Velocity=0,Next=0;
        bool bYielding=false,bSilent=false,bDecided=false,bGreen=false;
        float Service=0.f;
    };
    TArray<FDriver> Drivers;
    TArray<int32> DriverByRoot,Crossers;
    FVector VisitorVelocity=FVector::ZeroVector,LastVisitor=FVector::ZeroVector;
    bool bHadVisitor=false,bTrafficDebug=false;
    int YieldCount=0,FollowingEvents=0,VehicleBlocks=0,InsideVehicle=0;
    double NearestCar=1.e8,MinimumSpacing=1.e8,StoppedTime=0;
    bool OpenDrivers();
    void SelectTraffic(const FVector& Camera);
    bool QuietTrack(int32 Track) const;
    int32 GreenDrivers=0,GreenVehicles=0,NearbyVehicles=0,NearbyWalkers=0,ActiveWalkers=0;
    int32 TrafficSamples=0,TrafficSwitches=0;
    double TrafficSeconds=0.;
    double ActiveCarSum=0.,ActiveFootSum=0.,GreenCarSum=0.;
    void Drive(double Delta,const FVector& Camera);
    bool VehicleOverlap(const FVector& P,const FVector& From,double Shoulder) const;
    bool TrafficAhead(const FVector& From,const FVector& Into);
    TArray<FTransform> Tracks;
    TArray<int32> ActiveLights;
    int32 NumFrames=0;
    float TickRate=24.f;
    TWeakObjectPtr<AThamesBindings> Host;
    TWeakObjectPtr<class UPlanarReflectionComponent> RiverMirror;
    void RefreshRiverMirror(const FVector& View);
    using FShopPlane=FThamesLighting::FShopPlane;
    TArray<FShopPlane> Displays;
    TWeakObjectPtr<class USceneCaptureComponent2D> PlateView;
    TWeakObjectPtr<class UTextureRenderTarget2D> PlateTarget;
    int32 Reflecting=INDEX_NONE;
    float GlassMix=0;
    double NextPane=-1,NextView=-1;
    FVector LastPaneEye=FVector::ZeroVector;
    int32 NumCaptures=0;
    void RefreshShopReflection(const FVector& Camera,double Delta);
    TWeakObjectPtr<ASkyLight> Dome;
    TWeakObjectPtr<ADirectionalLight> Sun;
    TWeakObjectPtr<AExponentialHeightFog> Air;
    TWeakObjectPtr<APostProcessVolume> Grade;
    TWeakObjectPtr<UMaterialInstanceDynamic> Sky;
    TWeakObjectPtr<UMaterialParameterCollectionInstance> MPC;
    TWeakObjectPtr<UStaticMeshComponent> Avatar;
    TWeakObjectPtr<class UPointLightComponent> FaceBounce;
    TSoftObjectPtr<UStaticMesh> AvatarMesh;
    TSharedPtr<FStreamableHandle> AvatarRequest;
    bool bAvatarFailed=false;
    FVector EyeCentre;
    FVector EyeAxis;
    FQuat WheelRotation=FQuat::Identity;
    double WheelPeriod=1800;
    TArray<FVector> Pods;
    bool bRidingCabin=false;
    FVector ActivePivot=FVector::ZeroVector;
    double ExtraTurn=0.,WheelRate=1.;
    struct FWaterKey
    {
        FVector Pos=FVector::ZeroVector,Head=FVector::ForwardVector;
    };
    TArray<FWaterKey> Channel;
    TArray<int32> LaunchTracks;
    FTransform LaunchOrigin,Launch,Deck;
    double CourseLength=0.,UnderWay=0.,SeaRate=1.,CruiseSpeed=0.,Gangway=0.,Reel=0.;
    bool bSailing=false,bAlongside=false,bArrived=false;
    void BeginCrossing();
    void FinishCrossing();
    void StepClock(double Delta,const FVector& Camera);
    void MoveLaunch(double Delta);
    bool PlaceLaunch(const FInstance& Item,FTransform& T) const;
    double Seconds=0,Elapsed=0,LightTime=-1,DistrictTime=-1;
    ThamesBody::FGait PlayerGait;
    float FloatPose=0,LandPose=0;
    int32 LastWeather=0,LastQuality=-1;
    float PooledWater=-1.f,DropActivity=0.f;
    int NumLive=0,Pending=0,NumGroups=0;
    bool bFrozen=false,bReady=false;
    FLinearColor PreviousState=FLinearColor::Black,PreviousGait=FLinearColor::Black;
    FThamesOptions* Settings=nullptr;
    UWorld* World=nullptr;
    bool Open(UWorld* W,FThamesOptions& O);
    void Update(double Delta,const FVector& Camera);
    void AnimateAvatar(const FVector& Feet,float Yaw,ThamesBody::EView View);
    void SetWeather(bool bForce=false);
    void FirstLight(const FVector& Camera);
    FLinearColor FirstPigment=FLinearColor::Black,FirstResponse=FLinearColor::Black;
    float LastLightArea=-1.f,FirstDome=1.f;
    float LastWaterfront=-1.f,BaseExposure=0.f;
    bool PrepareWeather(int Requested);
    TSharedPtr<FStreamableHandle> SkyRequest;
    int RequestedSky=0;
    // Parts are registered by additive population pages. No hard asset references.
    struct FRoost
    {
        FVector Start=FVector::ZeroVector,End=FVector::ZeroVector;
        double Run=0.,Target=0.,Hold=0.,Stride=0.,Move=0.,Yaw=0.;
    };
    TArray<FRoost> Flock;
    struct FPremise
    {
        FTransform Threshold=FTransform::Identity;
        FString Name,Category,Area,Address,Description,Website,MapURL,Verified;
        double Width=0.,Height=0.,Depth=0.,Street=0.,Amount=0.,Hold=0.;
        bool bSlider=false,bSingle=false,bOpen=false;
    };
    TArray<FPremise> Shops;
    int32 DoorFacing(const FVector& Feet,const FVector& Forward) const;
    bool DoorBlocks(const FVector& Feet,const FVector& Next) const;
    void AnimateEntries(double Delta);
    bool SetLeaf(int32 Key,FTransform& T) const;
    void ToggleEntry(int32 Number);
    FTransform Shop;
    double OpenAmount=0.,HoldDoor=0.;
    bool bBookshop=false,bOpen=false;
    int32 Startled=0;
    bool WithinGreen(const FVector& Position) const;
    bool GreenTraffic(const FVector& Position) const;
    void IndexLocal(const FInstance& Item);
    void StepLocal(double Delta,const FVector& Eye);
    bool PlaceLocal(const FInstance& Item,FTransform& T,const FVector& Eye) const;
    void StepPopulation(const FVector& Eye,float Delta);
    void StepLights(const FVector& Eye);
    void SampleTracks();
    void UpdateDistricts();
    void SetSky(UTextureCube* Cube);
    FVector SeatOffset(const FVector& Pivot) const;
    bool Ready() const {return bReady&&Pending==0;}
    void Close();
};
