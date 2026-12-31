#pragma once
#include "CoreMinimal.h"
#include "ThamesOptions.h"
#include "ThamesRig.h"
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
    TSharedPtr<class FJsonObject> MetroData;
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
    struct FPractical
    {
        FTransform Base,Mount;
        FLinearColor Colour;
        float Power=0,Radius=0,Width=0,Height=0,Cone=0;
        float Score=0,Gain=1,Start=0,Target=0;
        bool bWash=false,bShop=false,bBridge=false,bStreet=false,bFascia=false,bSconce=false,bArcade=false,bLibrary=false,bCanopy=false,bDisplay=false,bDeepCase=false,bCrown=false,bPalace=false,bClock=false;

        bool bEvening=false,bShow=false,bConcourse=false,bPool94=false;
        int Type=0,Track=-1;
        TWeakObjectPtr<ULocalLightComponent> Light;
    };
    TArray<FCompany> Companies;
    TArray<FPractical> Lamps;
    // Compact conservative broad phase, refreshed only after translating the camera.
    TArray<FVector4f> LightBounds94;
    TArray<int32> LocalLights94;
    FVector LastLampEye94=FVector::ZeroVector;
    bool bLampWindow94=false;
    void BuildLightIndex94();
    void FindPracticalLights94(const FVector& Eye);
    struct FClip
    {
        uint32 Offset,Count;
        float Period;
        int32 Parent,Kind;
    };
    TArray<uint8> Keys;
    TArray<FClip> Clips;
    TArray<FVector> Deflection;
    int32 KeyBase=0;
    bool OpenClips(int32 Original);
    bool bReplay=false,bCheckMotion=false;
    bool bArchitectureOnly=false;
    double MaximumMove=0;
    int32 MaximumId=-1;
    int64 SamplesChecked=0;
    FThamesLifts Lift;
    FThamesConcourse Concourse;
    FVector Visitor=FVector::ZeroVector;
    bool bVisitor=false;
    FVector BikeAxis104=FVector::ZeroVector;
    // Only while racing. Sample the marked route once per rider, not per walker.
    // Avoidance reads this hint; the contact manifold never reads it.
    FVector CourseAhead104[8]{};
    int32 AheadCount104=0;
    bool BikeHere104()const{return !BikeAxis104.IsZero();}
    FVector VisitorPoint104(const FVector& P) const
    {
        if(!BikeHere104())return Visitor;
        const double Y=FVector::DotProduct(P-Visitor,BikeAxis104);
        return Visitor+BikeAxis104*FMath::Clamp(Y,-78.,85.);
    }
    // Keep a previously visible person on their side of a stopped cycle. When
    // clear, step back onto the original path instead of popping through the rider.
    void GuardPed104(FVector& Wanted,const FVector& From,double Dt,double Radius)const;
    struct FWitness104
    {
        FVector Sole;
        float Radius,Height;
        int32 Key;
    };
    TArray<FWitness104> Bodies104;
    double WalkMax104=0.,RoleMax104=0.,NatureMax104=0.,BirdMax104=0.;
    void RegisterStreet104(const FVector& Sole,double Width,double Height,int32 Key)
    {
        if(bVisitor&&FVector::DistSquared(Visitor,Sole)<FMath::Square(2150.))
            Bodies104.Add(FWitness104{Sole,float(Width),float(Height),Key});
    }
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
        FVector Offset=FVector::ZeroVector,SeenAt104=FVector::ZeroVector;
        uint32 LastLaneTick104=0;
        bool bShowing=false;
    };
    TArray<FWalkLane> WalkLanes;
    // Derived in memory. The on-disk FWalkLane stays 32 bytes.
    TArray<FVector2D> PavementLevels104;
    uint32 PavementTick104=0;
    TArray<FWalker> Walkers;
    TArray<FVector3f> Footfalls;
    TArray<int32> NearbyLanes;
    TMap<FIntPoint,TArray<int32>> WalkGrid;
    FIntPoint WalkerCell=FIntPoint(MAX_int32,MAX_int32);
    bool OpenPavements(int32 Expected);
    TMap<int32,FVector> Grips;
    void StepPavements(const FVector& Camera,float Delta);
    int32 OnPavement=0;

    // City 95. Independent of the archive playback clock, never a level streaming source.
    struct FKit95
    {
        FTransform Rest=FTransform::Identity;
        int32 Company=INDEX_NONE;
        float Radius=0.f;
    };
    struct FRun95
    {
        FName Service;
        TArray<FVector3f> Course;
        TArray<FKit95> Parts;
        FTransform Body=FTransform::Identity,Panel=FTransform::Identity;
        TArray<int32> Times;
        int32 Tag=1,Frame=-1,Stop=-1;
        double Pitch=1.,Loop=1.,Nominal=0.,Length=0.,Width=0.,Height=0.,Start=0.;
        double Distance=0.,NextStop=0.,Speed=0.,Pause=0.,LastClock=-1.;
        // Optional local neighbourhood. Original route IDs and timing remain intact.
        int32 DeckKey104=INDEX_NONE,Line104=INDEX_NONE,Number104=INDEX_NONE,Wait105=INDEX_NONE;
        FBox Range104=FBox(ForceInit);
        TArray<float> StreetSpeed104;
        TArray<int32> Give104;
        TArray<uint8> Rule104;
        double Pace104=1.,Gate104=-1.,Ahead104=0.;
        double Phase104=0.;
        bool bAwake104=false;
        double Horizon104() const {return Tag==3?46700.:Length>500.?28600.:Width<65.?12400.:18800.;}
        // The former last preload distance is now also the absolute simulation limit.
        double Limit104()const{return Horizon104()+7490.;}
        void Sleep104(double Stamp,bool Reset=false)
        {
            if(bLimited104&&bAwake104&&LastClock>=0.&&!Reset)
                Phase104=FMath::Fmod(Distance-Start-Stamp*Nominal,Loop);
            if(Reset)Phase104=0.;
            bLive=bShowing=bWaiting=bPendingClear96=bDepart104=bWrapped104=bAwake104=false;
            Wait105=INDEX_NONE;LastClock=-1.;Pause=Speed=0.;
        }
        bool bLimited104=false,bClosed104=false,bDepart104=false,bWrapped104=false;
        bool bLive=false,bShowing=false,bWaiting=false,bPendingClear96=false;
    };
    bool bStreet95=false,bWatch95=false;
    TArray<FRun95> Runs95;
    TArray<int32> Motors104,TrafficView104;
    TMap<FIntPoint,TArray<int32>> RouteCells104;
    TArray<int32> Active104,Signs104,Consider104;
    TArray<uint32> Seen104;
    uint32 Stamp104=0;
    int32 Schedule104=-1,Probes104=0;
    FVector LastWatch104=FVector::ZeroVector;
    double DispatchDue104=-1.,Clock104=-1.,PeopleDue104=0.;
    bool bRange104=false;
    void BuildCatchment104();
    FTransform ObserveService104(int32 Index)const;
    FVector Sight104=FVector::ZeroVector,Watch104=FVector::ForwardVector;
    int32 Lanes104=0,ParkCount104=0,Yields104=0,Releases104=0,Rules104=0,StartDefers104=0;
    double NextCars104=0.;
    bool bDetail104=false;
    bool OpenRoad104();
    void Dispatch104(const FVector& Eye,double Delta);
    int32 Road95=0,River95=0,Calls95=0;
    int32 ClosedRoad96=0;
    int32 Support100=INDEX_NONE,Approach100=INDEX_NONE; // specific vehicle/launch carrying the player, if any
    bool bMirror96=false;
    double Census95=0.;
    bool OpenStreet95(const TSharedPtr<FJsonObject>& Data,const TMap<FString,TSoftObjectPtr<UStaticMesh>>& Catalogue);
    void StepStreet95(const FVector& Eye,double Delta);
    bool Traffic95(const FVector& Q,const FVector& From,double Shoulder) const;
    void CloseStreet95();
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
    struct FPool105
    {
        TWeakObjectPtr<class USpotLightComponent> Cone;
        int32 Lamp=INDEX_NONE;
        float Weight=0,Target=0,Flux=-1.f;
    };
    FPool105 Pools105[4];
    double PoolClock105=-1.,PoolPick105=-1.;
    void StepPools105(const FVector& Eye);
    void ResetPools105();
    int32 NumFrames=0;
    float TickRate=24.f;
    TWeakObjectPtr<AThamesBindings> Host;
    TWeakObjectPtr<class UPlanarReflectionComponent> RiverMirror;
    void RefreshRiverMirror(const FVector& View);
    struct FShopPlane
    {
        FVector Where,Normal;
        float HalfWidth=0.f;
        int32 Id=0;
    };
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
    TWeakObjectPtr<class UPointLightComponent> FaceBounce;
    TWeakObjectPtr<UStaticMeshComponent> Avatar;
    TSoftObjectPtr<class USkeletalMesh> TravellerSkin;
    TSoftObjectPtr<class USkeletalMesh> Looks99[6];
    TSoftObjectPtr<UStaticMesh> HandProp;
    TSharedPtr<struct FThamesJunction105> Junctions105;
    TSharedPtr<struct FThamesQuarter104> Quarter104;
    TSharedPtr<struct FThamesHabitat104> Habitat104;
    TWeakPtr<struct FThamesMetro> Metro104;
    bool bClassic103=false,bResident104=false;
    void ClassicAvatar103(const FVector& Feet,float Yaw,float Speed,float Delta,bool bVisible);
    bool bHands102=false,Rain102=false;
    int32 Worn96=INDEX_NONE;
    FThamesRig Rig;
    enum class ETravellerLook : uint8 { Walk, Umbrella, Rest, FirstPerson, Count };
    TSharedPtr<FStreamableHandle> WardrobeTicket;
    ETravellerLook TravellerLook=ETravellerLook::Walk;
    bool TravellerReady() const;
    bool bTravellerShown=false;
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
    int32 LaunchBody102=44;
    bool LoadTrip102(TMap<FString,TSoftObjectPtr<UStaticMesh>>& Assets,const TSharedPtr<FJsonObject>& Source);
    FTransform LaunchOrigin,Launch,Deck;
    double CourseLength=0.,UnderWay=0.,SeaRate=1.,CruiseSpeed=0.,Gangway=0.,Reel=0.;
    bool bSailing=false,bAlongside=false,bArrived=false;
    // The regular chart never changes. Hold its array during the optional all-bridge loop.
    TArray<FWaterKey> Berth103;
    double ShortLength103=0.;
    bool bSevenSpans103=false;
    void BeginCrossing(bool bRiverLoop=false);
    void FinishCrossing();
    void StepClock(double Delta,const FVector& Camera);
    void MoveLaunch(double Delta);
    bool PlaceLaunch(const FInstance& Item,FTransform& T) const;
    double Seconds=0,Elapsed=0,LightTime=-1,ShowersTime=-1;
    float FloatPose=0,LandPose=0;
    int32 LastWeather=0,LastQuality=-1,LastLighting105=-1,LastLamps105=-1;
    float PooledWater=-1.f,DropActivity=0.f;
    int NumLive=0,Pending=0,NumGroups=0;
    bool bFrozen=false,bReady=false;
    FLinearColor PreviousState=FLinearColor::Black,PreviousGait=FLinearColor::Black;
    FThamesOptions* Settings=nullptr;
    UWorld* World=nullptr;
    bool Open(UWorld* W,FThamesOptions& O);
    void Update(double Delta,const FVector& Camera);
    void AnimateAvatar(const FVector& Feet,float Yaw,float Speed,float Delta,bool bVisible);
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
    void SampleTracks(const FVector* Focus104=nullptr);
    void UpdateRain();
    void SetSky(UTextureCube* Cube);
    FVector SeatOffset(const FVector& Pivot) const;
    bool Ready() const {return bReady&&Pending==0;}
    void Close();
};
