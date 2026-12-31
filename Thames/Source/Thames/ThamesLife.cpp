#include "ThamesLife.h"
#include "ThamesCivic104.h"
#include "ThamesJunction105.h"
#include "ThamesHabitat104.h"
#include "ThamesMetro.h"
#include "ThamesEvents96.h"
#include "Components/PoseableMeshComponent.h"
#include "Misc/PackageName.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/PackageName.h"
#include "ThamesWalkLists.inl"
#include "ThamesDistrict.h"
#if WITH_EDITOR
namespace ThamesReview { void Attach(AThamesBindings*); }
#endif
#include "ThamesData.h"
#include "Engine/AssetManager.h"
#include "Engine/World.h"
#include "Engine/TextureCube.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/PostProcessVolume.h"
#include "EngineUtils.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/PlanarReflectionComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

namespace ThamesAtmos
{
struct FSky
{
    float Power,Elevation,Azimuth,Angle,Density,Lights,EV,Windows,Evening,Dry;
    FLinearColor Sun,Air;
};
// The six panoramic skies have very different integrated luminance. The clear
// cube is particularly dark below the horizon. Keep a separate direct key,
// sky fill and highlight response instead of compensating the whole picture.
static const FSky Conditions[]={
    {.69f,29,-123,6.20f,.00051f,.159f,.061f,.321f,.052f,.061f,{.924f,.965f,1},{.369f,.448f,.529f}},
    {1.57f,14,91,3.40f,.00237f,.112f,.042f,.21f,.034f,.277f,{1,.818f,.587f},{.576f,.516f,.451f}},
    {2.91f,11,-107,1.18f,.00061f,.34f,-.123f,.551f,.146f,.329f,{1,.503f,.201f},{.676f,.312f,.127f}},
    {.384f,18,-92,4.9f,.00069f,.712f,.136f,.81f,.703f,.132f,{.491f,.676f,1},{.103f,.184f,.344f}},
    {.052f,37,39,5.6f,.00082f,.887f,1.166f,1.106f,.964f,0,{.428f,.576f,1},{.008f,.016f,.037f}},
    {2.84f,44,-38,.84f,.000234f,.026f,-.065f,.081f,.002f,.965f,{1,.946f,.831f},{.57f,.714f,.876f}}
};
static_assert(UE_ARRAY_COUNT(Conditions)==6);
static TAutoConsoleVariable<float> Exposure(TEXT("th.Exposure"),0,TEXT("Absolute compensation, stops"));
static TAutoConsoleVariable<float> DomeScale(TEXT("th.Sky"),1,TEXT("Sky image radiance"));
static TAutoConsoleVariable<float> AmbientScale(TEXT("th.Ambient"),1,TEXT("Sky diffuse radiance"));
static TAutoConsoleVariable<float> Direct(TEXT("th.Direct"),1,TEXT("Sun illuminance multiplier"));
static TAutoConsoleVariable<float> Fog(TEXT("th.Fog"),1,TEXT("Haze optical depth"));
static TAutoConsoleVariable<float> Bulbs(TEXT("th.Lamps"),1,TEXT("Practical lights in lumen per Blender watt"));
static TAutoConsoleVariable<float> Emission(TEXT("th.Emission"),1,TEXT("Luminous surface multiplier"));
static TAutoConsoleVariable<float> Occlusion(TEXT("th.Occlusion"),1,TEXT("Geometric ambient visibility strength"));
static TAutoConsoleVariable<float> StreetScale(TEXT("th.Street"),1,TEXT("Public lighting scale"));
static TAutoConsoleVariable<float> FacadeScale(TEXT("th.Facade"),1,TEXT("Landmark wash scale"));
static TAutoConsoleVariable<float> ArcadeScale(TEXT("th.Arcade"),1,TEXT("Warm interior lamps along Bridge Street"));
static TAutoConsoleVariable<float> DisplayScale(TEXT("th.Display"),1,TEXT("Shop window and counter illumination"));
static TAutoConsoleVariable<float> CrownScale(TEXT("th.Sign"),1,TEXT("Shaded fascia fixtures"));
static TAutoConsoleVariable<float> PubScale(TEXT("th.Shop"),1,TEXT("Shop window lights scale"));
static TAutoConsoleVariable<float> Choppy(TEXT("th.Chop"),1,TEXT("Small wind wave strength"));
static TAutoConsoleVariable<float> Swell(TEXT("th.Swell"),1,TEXT("Long wave slope strength"));
static TAutoConsoleVariable<float> Surface(TEXT("th.Roughness"),1,TEXT("River roughness"));
static TAutoConsoleVariable<float> Tidal(TEXT("th.Tide"),1,TEXT("River skylight response"));
static TAutoConsoleVariable<float> Enclosure(TEXT("th.Cabin"),1,TEXT("Cabin glass and shade"));
static TAutoConsoleVariable<float> Plate(TEXT("th.Glass"),1,TEXT("Window specular transmission"));
static TAutoConsoleVariable<float> Trim(TEXT("th.Trim"),1,TEXT("Brass and varnish response"));
static TAutoConsoleVariable<float> Contact(TEXT("th.Contact"),1,TEXT("Recess contrast"));
static TAutoConsoleVariable<float> Damp(TEXT("th.Damp"),1,TEXT("Carbonate stone wetness"));
static TAutoConsoleVariable<float> Court(TEXT("th.Court"),1,TEXT("Street-scale sky occlusion"));
static TAutoConsoleVariable<float> Vestibule(TEXT("th.Vestibule"),1,TEXT("Diffuse response under canopies"));
static TAutoConsoleVariable<float> Mortar(TEXT("th.Mortar"),1,TEXT("Masonry colour scale"));
static TAutoConsoleVariable<float> Glints(TEXT("th.Glint"),1,TEXT("Wave specular gain from waterfront fixtures"));
static TAutoConsoleVariable<float> Spread(TEXT("th.Spread"),1,TEXT("Microfacet angular spread"));
static TAutoConsoleVariable<float> Wall(TEXT("th.Wall"),1,TEXT("Light directed from pub sconces"));
static TAutoConsoleVariable<float> Refraction(TEXT("th.WaterDistortion"),2200,TEXT("Reflection sphere radius in cm"));
static TAutoConsoleVariable<float> RiverBlur(TEXT("th.WaterBlur"),.0042f,TEXT("Planar reflection prefilter"));
static TAutoConsoleVariable<int32> Mirror(TEXT("th.Mirror"),0,TEXT("1 optional planar reflection with non-Lumen GI"));
static TAutoConsoleVariable<int32> MirrorPixels(TEXT("th.MirrorPixels"),58,TEXT("Reflection pass percentage"));
static TAutoConsoleVariable<int32> MaxLightCount(TEXT("th.LightLimit"),0,TEXT("Zero selects automatic quality budget"));
}
bool FThamesLife::Open(UWorld* W,FThamesOptions& O)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_OpenSurvey);
    World=W;Settings=&O;
    for(TActorIterator<AThamesBindings> A(W);A;++A){Host=*A;break;}
    if(!Host.IsValid()){UE_LOG(LogTemp,Error,TEXT("THAMES: world catalogue is missing"));return false;}
    for(TActorIterator<ASkyLight> A(W);A;++A){Dome=*A;break;}
    for(TActorIterator<ADirectionalLight> A(W);A;++A){Sun=*A;break;}
    for(TActorIterator<AExponentialHeightFog> A(W);A;++A){Air=*A;break;}
    for(TActorIterator<APostProcessVolume> A(W);A;++A){Grade=*A;break;}
    for(TActorIterator<AStaticMeshActor> A(W);A;++A)
    {
        if(A->Tags.Contains(TEXT("ThamesSky")))
        {
            Sky=A->GetStaticMeshComponent()->CreateDynamicMaterialInstance(0);
            break;
        }
    }
#if WITH_EDITOR
    ThamesReview::Attach(Host.Get());
#endif
    if(Host->Clock)MPC=World->GetParameterCollectionInstance(Host->Clock);
    TMap<FString,TSoftObjectPtr<UStaticMesh>> Assets;
    for(auto& Mesh:Host->Movables)Assets.Add(Mesh.ToSoftObjectPath().GetAssetName(),Mesh);
    using FS=FThamesSurvey;
    const auto SourceLife=FS::Read(TEXT("Population.json"));
    if(!SourceLife)return false;
    const auto Life=MakeShared<FJsonObject>();
    Life->Values=SourceLife->Values;
    const TSharedPtr<FJsonObject>* Network=nullptr;
    if(Life->TryGetObjectField(TEXT("metro"),Network))MetroData=*Network;
    NumFrames=Life->GetIntegerField(TEXT("frames"));TickRate=24.f/Life->GetNumberField(TEXT("stride"));
    if(NumFrames<=0)return false;
    const TCHAR* Args=FCommandLine::Get();
    bReplay=!Life->HasField(TEXT("streamCount"))||FParse::Param(Args,TEXT("THReplay"))||!IFileManager::Get().FileExists(*FS::Asset(TEXT("Circulation.bin")));
    bCheckMotion=FParse::Param(Args,TEXT("THMotionQA"));
    Life->TryGetBoolField(TEXT("architectureOnly"),bArchitectureOnly);
    if(!bReplay)
    {
        if(!OpenClips(Life->GetIntegerField(TEXT("streamCount"))))return false;
        if(!bArchitectureOnly && !OpenDrivers())return false;
    }
    else
    {
        if(!FFileHelper::LoadFileToArray(Keys,*FS::Asset(TEXT("Life.bytes")))||!Keys.Num()||Keys.Num()%(NumFrames*sizeof(float)*10)!=0)return false;
        Tracks.SetNum(Keys.Num()/(NumFrames*sizeof(float)*10));
    }
    FParse::Value(Args,TEXT("THTime="),Seconds);
    Seconds=FMath::Max(0.,Seconds);
    if(bArchitectureOnly&&!bReplay&&!Life->HasField(TEXT("excursion"))
        &&!LoadTrip102(Assets,Life))return false;
    Deflection.SetNumZeroed(Tracks.Num());
    SampleTracks();
    const auto& E=Life->GetObjectField(TEXT("wheel"));
    EyeCentre=FS::V(E->GetArrayField(TEXT("origin")));
    EyeAxis=FS::V(E->GetArrayField(TEXT("axis"))).GetSafeNormal();
    WheelPeriod=E->GetNumberField(TEXT("period"));
    if(Life->HasField(TEXT("excursion")))
    {
        const auto& X=Life->GetObjectField(TEXT("excursion"));
        CourseLength=X->GetNumberField(TEXT("distance"));
        for(const auto& Id:X->GetArrayField(TEXT("tracks")))
        {
            const int32 Idx=int32(Id->AsNumber());
            if(!Tracks.IsValidIndex(Idx))return false;
            LaunchTracks.Add(Idx);
        }
        for(const auto& Key:X->GetArrayField(TEXT("curve")))
        {
            const auto& V=Key->AsArray();
            if(V.Num()!=4)return false;
            Channel.Add(FWaterKey{FVector(V[0]->AsNumber(),V[1]->AsNumber(),0),FVector(V[2]->AsNumber(),V[3]->AsNumber(),0).GetSafeNormal()});
        }
        if(CourseLength<1000.||Channel.Num()<4||!LaunchTracks.Contains(LaunchBody102))return false;
        LaunchOrigin=FTransform(Channel[0].Head.Rotation(),Channel[0].Pos);
        Launch=LaunchOrigin;bAlongside=true;MoveLaunch(0.);
        UE_LOG(LogTemp,Display,TEXT("THAMES_LAUNCH course=%.2fm keys=%d tracks=%d"),CourseLength*.01,Channel.Num(),LaunchTracks.Num());
    }
    Shops.Reset();
    if(Life->HasField(TEXT("premises")))
    {
        for(const auto& Value: Life->GetArrayField(TEXT("premises")))
        {
            const auto& Entry=Value->AsObject();
            if(Entry->GetIntegerField(TEXT("id"))!=Shops.Num())return false;
            const auto& A=Entry->GetArrayField(TEXT("at"));
            if(A.Num()!=10)return false;
            auto& Unit=Shops.AddDefaulted_GetRef();
            Unit.Threshold=FTransform(FS::Q(A,3),FS::V(A));
            Unit.Name=Entry->GetStringField(TEXT("name"));
            Unit.Category=Entry->GetStringField(TEXT("category"));
            Unit.Width=Entry->GetNumberField(TEXT("width"));
            Unit.Height=Entry->GetNumberField(TEXT("height"));
            Unit.Depth=Entry->GetNumberField(TEXT("run"));
            Unit.Street=Entry->GetNumberField(TEXT("street"));
            Unit.bSingle=Entry->GetStringField(TEXT("action"))==TEXT("single");
            Unit.bSlider=Entry->GetStringField(TEXT("action"))==TEXT("slide");
            Entry->TryGetStringField(TEXT("area"),Unit.Area);
            Entry->TryGetStringField(TEXT("address"),Unit.Address);
            Entry->TryGetStringField(TEXT("description"),Unit.Description);
            Entry->TryGetStringField(TEXT("website"),Unit.Website);
            Entry->TryGetStringField(TEXT("mapURL"),Unit.MapURL);
            // The previous directions page labels its tab as Old Nick in Holborn.
            // Keep the verified Westminster address and the same approved host.
            if(Unit.Website==TEXT("https://www.ststephenstavern.co.uk/find-us"))
                Unit.Website=TEXT("https://www.ststephenstavern.co.uk/");
            Unit.MapURL.ReplaceInline(TEXT("Westminster%20Station%20Westminster%20Station"),
                TEXT("Westminster%20Station"),ESearchCase::CaseSensitive);
            Entry->TryGetStringField(TEXT("verified"),Unit.Verified);
            if(Unit.Width<78.||Unit.Height<198.)return false;
        }
        UE_LOG(LogTemp,Display,TEXT("THAMES_PREMISES %d"),Shops.Num());
    }
    // Request both views before the first reveal. Switching views never
    // incurs a load or resets the current gait, and releases no shared asset.
    TArray<FSoftObjectPath> Models;
    bClassic103=Settings->bClassic103;
    if(bClassic103){
        // A single skeletal mesh for every outdoor third-person pose.
        static constexpr const TCHAR* Looks[]={
            #include "ThamesTravellerModels.inl"
        };
        static_assert(UE_ARRAY_COUNT(Looks)==int32(ETravellerLook::Count));
        HandProp=TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(FString(Looks[int32(ETravellerLook::FirstPerson)])));
        TravellerSkin=TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Thames/Traveller88/SK_Traveller88.SK_Traveller88")));
        Models.Add(TravellerSkin.ToSoftObjectPath());Models.Add(HandProp.ToSoftObjectPath());
        for(int32 I=0;I<6;++I){
            const FString AssetName99=FString::Printf(TEXT("SK_Tailored99_%d"),I+1);
            const FString Package99=FString(TEXT("/Game/Thames/Traveller88/"))+AssetName99;
            if(!FPackageName::DoesPackageExist(Package99))continue;
            Looks99[I]=TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(Package99+TEXT(".")+AssetName99));
            Models.Add(Looks99[I].ToSoftObjectPath());
        }
    }else if(!Settings->Profile102.Person.Modern104()){
        Rig.Whole.Queue(Settings->Profile102.Person);
        Rig.Hands.Queue(Settings->Profile102.Person,true);
    }
    Rig.Bike.Request(Models);
    WardrobeTicket=UAssetManager::GetStreamableManager().RequestAsyncLoad(Models,FStreamableDelegate(),FStreamableManager::AsyncLoadHighPriority);
    TMap<FString,int> BatchIndex;
    TMap<int,FTransform> RestPoses;
    for(auto& Val:Life->GetArrayField(TEXT("instances")))
    {
        const auto& Item=Val->AsObject();
        const FString Id=Item->GetStringField(TEXT("id"));
        const FString Family=Item->GetStringField(TEXT("family"));
        const FString Role=Item->GetStringField(TEXT("role"));
        const FString Index=Id+Family+Role;
        if(!BatchIndex.Contains(Index))
        {
            int K=Companies.AddDefaulted();BatchIndex.Add(Index,K);
            auto& G=Companies[K];
            G.Id=Id;G.Model=Assets.FindRef(Id);G.bEye=Role!=TEXT("follow");
            G.bCrowd=Family==TEXT("74")||Family==TEXT("75")||Family==TEXT("76");
            G.bWater=Family==TEXT("71")||Family==TEXT("10b");
            G.bGull=Family==TEXT("78");G.bRail=Family==TEXT("70r");G.bVehicle=Family==TEXT("72")||Family==TEXT("73")||Family==TEXT("70r");
            if(G.Model.IsNull()){UE_LOG(LogTemp,Error,TEXT("THAMES missing motion model %s"),*Id);return false;}
        }
        auto& G=Companies[BatchIndex.FindChecked(Index)];
        const auto& T=Item->GetArrayField(TEXT("at"));
        auto& I=G.Members.AddDefaulted_GetRef();
        I.At=FTransform(FS::Q(T,3),FS::V(T),FS::V(T,7));I.Pivot=FS::V(Item->GetArrayField(TEXT("pivot")));
        I.Eye=Role==TEXT("rotor")?1:Role==TEXT("level")?2:0;
        if(Role==TEXT("swiss"))I.Dial=static_cast<uint8>(Item->GetIntegerField(TEXT("part")));
        I.Track=Item->GetIntegerField(TEXT("track"));
        Item->TryGetBoolField(TEXT("offstage"),I.bOffstage);
        if(Item->HasField(TEXT("passenger")))I.PassengerSeed=Item->GetIntegerField(TEXT("passenger"));
        if(Item->HasField(TEXT("greenFleet")))
        {
            I.FleetSide=static_cast<int8>(Item->GetIntegerField(TEXT("greenFleet")));
            I.FleetRoot=Item->GetIntegerField(TEXT("vehicleRoot"));
            // Archive replay predates park-and-depart tracks (family 73).
            // Its parked entries use their surveyed static transform below.
            if(bReplay&&Family==TEXT("73"))I.FleetRoot=INDEX_NONE;
            else if(!Tracks.IsValidIndex(I.FleetRoot))return false;
        }
        if(Family==TEXT("green"))
        {
            I.Local=Item->GetIntegerField(TEXT("local"));
            IndexLocal(I);
        }
        I.Far=Item->GetNumberField(TEXT("distance"))*100;
        if(I.Eye==2&&I.Far>50000.)Pods.AddUnique(I.Pivot);
        if(I.Local>=615&&I.Local<=617)G.bWater=true;
        if(bReplay&&Family==TEXT("73"))I.Track=-1;
        if(I.Track>=Tracks.Num())return false;
        if(I.Track>=0&&!(I.Track==LaunchBody102&&I.PassengerSeed!=0))RestPoses.Add(I.Track,I.At);
        if(!bReplay&&I.bOffstage&&Clips.IsValidIndex(I.Track)&&Clips[I.Track].Kind==2)
            Crossers.Remove(Clips[I.Track].Parent);
    }
    Grips.Reset();
    if(Life->HasField(TEXT("umbrellaGrips")))
        for(const auto& Field:Life->GetObjectField(TEXT("umbrellaGrips"))->Values)
            Grips.Add(FCString::Atoi(*Field.Key),FS::V(Field.Value->AsArray()));
    if(!bArchitectureOnly && LondonBank::WalkerLanes>0 && Life->HasField(TEXT("streetPopulation")) && !FParse::Param(Args,TEXT("THNoPavements")) &&
       !OpenPavements(Life->GetIntegerField(TEXT("streetPopulation"))))
    {
        UE_LOG(LogTemp,Error,TEXT("THAMES: pedestrian path catalogue is stale or malformed"));return false;
    }
    if(!OpenStreet95(Life,Assets))return false;
    // Light is inside the open clock, not on the painted outer drum.
    for(const auto& G:Companies)for(const auto& Part:G.Members)if(Part.Dial==4)
    {
        for(int32 Id=0;Id<9;++Id)
        {
            const double A=UE_DOUBLE_TWO_PI*Id/9.;
            FPractical L;
            L.Base=FTransform(Part.At.GetLocation()+FVector(142.*FMath::Cos(A),142.*FMath::Sin(A),52.));
            L.Radius=6.7f;L.Power=103.f;L.bShow=true;
            L.Colour=FLinearColor(1.f,.81f,.566f);
            Lamps.Add(L);
        }
    }
    const auto Lighting=FS::Read(TEXT("Lights.json"));if(!Lighting)return false;
    const TArray<TSharedPtr<FJsonValue>>* Planes=nullptr;
    if(Lighting->TryGetArrayField(TEXT("displays"),Planes))
    {
        for(const auto& Val:*Planes)
        {
            const auto& V=Val->AsArray();
            if(V.Num()!=7)continue;
            FShopPlane D;
            D.Where=FVector(V[0]->AsNumber(),V[1]->AsNumber(),V[2]->AsNumber());
            D.Normal=FVector(V[3]->AsNumber(),V[4]->AsNumber(),0.).GetSafeNormal();
            D.HalfWidth=V[5]->AsNumber();
            D.Id=V[6]->AsNumber();
            if(D.HalfWidth>16. && !D.Normal.ContainsNaN() && !D.Where.ContainsNaN())Displays.Add(D);
        }
        PlateTarget=LoadObject<UTextureRenderTarget2D>(nullptr,TEXT("/Game/Thames/Surfaces/RT_ShopWindow.RT_ShopWindow"));
        UE_LOG(LogTemp,Display,TEXT("THAMES_GLAZING panels=%d renderTarget=%d"),Displays.Num(),int32(PlateTarget.IsValid()));
    }
    for(const auto& Val:Lighting->GetArrayField(TEXT("fixtures")))
    {
        auto& Item=Val->AsObject();FPractical P;
        const FString Mode=Item->GetStringField(TEXT("kind"));
        P.Type=(Mode==TEXT("AREA"))?1:(Mode==TEXT("SPOT"))?2:0;
        auto C=FS::V(Item->GetArrayField(TEXT("color")));P.Colour=FLinearColor(C.X,C.Y,C.Z);
        P.Power=Item->GetNumberField(TEXT("watts"));P.bEvening=Item->GetBoolField(TEXT("night"));
        const FString Fixture=Item->GetStringField(TEXT("name"));
        P.bConcourse=Fixture.StartsWith(TEXT("Concourse | "));
        P.bShop=Fixture.StartsWith(TEXT("Hospitality"))||Fixture.StartsWith(TEXT("Café"))||Fixture.StartsWith(TEXT("Saloon"));
        P.bStreet=Fixture.StartsWith(TEXT("Lamp • "))||Fixture.StartsWith(TEXT("Pavement"))||Fixture.StartsWith(TEXT("Sturgeon"))||Fixture.StartsWith(TEXT("Pier light"));
        P.bBridge=Fixture.StartsWith(TEXT("Arch "));
        P.bFascia=Fixture.Contains(TEXT("Red Lion"))||Fixture.Contains(TEXT("fascia"));
        P.bSconce=Fixture.Contains(TEXT("Pub • wall"))||Fixture.Contains(TEXT("Pub • threshold"));
        P.bArcade=P.bShop&&Fixture.Contains(TEXT("Bridge Street •"));
        P.bLibrary=P.bShop&&!P.bArcade&&Fixture.Contains(TEXT("Bridge Street"));
        P.bCanopy=P.bShop&&Fixture.Contains(TEXT("Arcade"));
        P.bDisplay=P.bShop&&Fixture.Contains(TEXT("display"));
        P.bDeepCase=P.bDisplay&&Fixture.StartsWith(TEXT("Hospitality | Embankment display |"));
        P.bCrown=P.bShop&&Fixture.Contains(TEXT("fascia"));
        P.bClock=Fixture.StartsWith(TEXT("Clock chamber"))||Fixture.StartsWith(TEXT("Clock & Palace"));
        P.bPalace=P.bClock||Fixture.StartsWith(TEXT("Flood • Victoria"))||Fixture.StartsWith(TEXT("Terrace • warm"));
        P.bWash=!P.bShop&&P.Type==1&&(P.Power>980||Fixture.Contains(TEXT("Flood"))||Fixture.StartsWith(TEXT("Façade")));
        P.Radius=Item->GetNumberField(TEXT("radius"));P.Width=Item->GetNumberField(TEXT("w"));P.Height=Item->GetNumberField(TEXT("h"));P.Cone=Item->GetNumberField(TEXT("cone"));
        const FVector Direction=FS::V(Item->GetArrayField(TEXT("forward")));
        const FVector Up=FS::V(Item->GetArrayField(TEXT("up")));
        P.Base=FTransform(FRotationMatrix::MakeFromXZ(Direction,Up).ToQuat(),FS::V(Item->GetArrayField(TEXT("at"))));
        P.Track=Item->GetIntegerField(TEXT("track"));
        // Fixtures are authored in frame-one world space. The runtime clip might
        // already be part-way through its loop, or follow a corrected lane.
        if(const FTransform* Rest=RestPoses.Find(P.Track))P.Mount=P.Base.GetRelativeTransform(*Rest);
        else P.Track=-1;
        Lamps.Add(MoveTemp(P));
    }
    if(!FParse::Param(Args,TEXT("THNoSignals105"))){
        Junctions105=MakeShared<FThamesJunction105>();
        if(!Junctions105->Open(*this)){
            THAMES_EVENT96(Warning,TEXT("SITES105 missing chart or fixtures, keeping the existing street equipment"));
            Junctions105->Close();Junctions105.Reset();
        }
    }
    BuildLightIndex94();
    bFrozen=FParse::Param(FCommandLine::Get(),TEXT("THStill"));
    FParse::Value(FCommandLine::Get(),TEXT("THTime="),Seconds);
    if(bArchitectureOnly)
    {
        UE_LOG(LogTemp,Display,TEXT("THAMES_QUIET drivers=%d birds=%d launch=%d shops=%d pods=%d tracks=%d"),Drivers.Num(),Flock.Num(),int32(bAlongside),Shops.Num(),Pods.Num(),Tracks.Num());
    }
    UE_LOG(LogTemp,Display,TEXT("THAMES_LIFE tracks=%d groups=%d lamps=%d catalogue=%d sky=%d sun=%d MPC=%d"),Tracks.Num(),Companies.Num(),Lamps.Num(),Assets.Num(),Sky.IsValid(),Sun.IsValid(),MPC.IsValid());
    if(bStreet95&&!O.bNoLife){
        Quarter104=MakeShared<FThamesQuarter104>();
        Quarter104->Open(*this);
        if(!FParse::Param(FCommandLine::Get(),TEXT("THNoNature104"))){
            Habitat104=MakeShared<FThamesHabitat104>();
            if(!Habitat104->Open(*this)){
                THAMES_EVENT96(Warning,TEXT("HABITAT104 missing or incorrect file. Original timetable retained."));
                Habitat104.Reset();
            }
        }
    }
    bReady=true;SetWeather(true);
    return true;
}
bool FThamesLife::OpenClips(int32 Expected)
{
    const FString File=FThamesSurvey::Asset(TEXT("Circulation.bin"));
    if(!FFileHelper::LoadFileToArray(Keys,*File)||Keys.Num()<8||FMemory::Memcmp(Keys.GetData(),"TCL2",4)!=0)return false;
    int32 Count=0;
    FMemory::Memcpy(&Count,Keys.GetData()+4,4);
    if(Count!=Expected||Count<1||Count>100000)return false;
    static_assert(sizeof(FClip)==20);
    KeyBase=8+Count*sizeof(FClip);
    if(Keys.Num()<=KeyBase)return false;
    Clips.SetNumUninitialized(Count);
    FMemory::Memcpy(Clips.GetData(),Keys.GetData()+8,Count*sizeof(FClip));
    int64 Samples=0;
    for(const FClip& C:Clips)
    {
        if(C.Count<2||C.Offset!=Samples||C.Parent<0||C.Parent>=Count||!FMath::IsFinite(C.Period)||C.Period<1)return false;
        Samples+=C.Count;
    }
    if(Samples*40+KeyBase!=Keys.Num())return false;
    Tracks.SetNum(Count);
    UE_LOG(LogTemp,Display,TEXT("THAMES_CIRCULATION tracks=%d keys=%lld memory=%.2fMiB"),Count,Samples,Keys.Num()/1048576.);
    return true;
}
void FThamesLife::SampleTracks(const FVector* Focus104)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_Transit);
    if(!NumFrames)return;
    if(!bReplay)
    {
        const float* Data=reinterpret_cast<const float*>(Keys.GetData()+KeyBase);
        for(int i=0;i<Clips.Num();++i)
        {
            const auto& Segment=Clips[i];
            if(bArchitectureOnly&&Focus104&&Segment.Kind==0){
                // The packed bank contains eight timepiece mechanisms plus the
                // passenger launch. Far clock faces retain their last silhouette.
                const bool Ship104=bAlongside&&LaunchTracks.Contains(i);
                const FVector Centre=Ship104?LaunchOrigin.GetLocation():Tracks[i].GetLocation();
                if(!(Ship104&&bSailing)&&FVector::DistSquared(Centre,*Focus104)>
                   FMath::Square(Ship104?54200.:97500.))continue;
            }
            if(Clips.Num()==UE_ARRAY_COUNT(LondonBank::Motion)&&LondonBank::Motion[i]==0)
            {
                // Keep an unambiguously off-map root. Never draw a stale pose.
                Tracks[i]=FTransform(FQuat::Identity,FVector(-900000.,-900000.,0.),FVector::ZeroVector);
                continue;
            }
            double TimeInClip=Seconds;
            if(Segment.Kind==4&&!DriverByRoot.IsEmpty())
            {
                const int Slot=DriverByRoot[Segment.Parent];
                if(Slot>=0)TimeInClip-=Drivers[Slot].Lag;
            }
            const double Time=TimeInClip/Segment.Period;
            const double Coord=(Time-FMath::FloorToDouble(Time))*Segment.Count;
            const uint32 A=FMath::Min(uint32(Coord),Segment.Count-1);
            const uint32 B=(A+1)==Segment.Count?0:A+1;
            auto At=[&](uint32 Index)
            {
                const float* P=Data+10*(Segment.Offset+Index);
                return FTransform(FQuat(P[3],P[4],P[5],P[6]).GetNormalized(),FVector(P[0],P[1],P[2]),FVector(P[7],P[8],P[9]));
            };
            FVector Before=Tracks[i].GetLocation();
            if(bCheckMotion&&Segment.Kind==2&&bVisitor)Before-=Deflection[Segment.Parent];
            Tracks[i].Blend(At(A),At(B),float(Coord-A));
            if(bCheckMotion&&bReady&&Segment.Parent==i)
            {
                ++SamplesChecked;
                const double Distance=FVector::Distance(Before,Tracks[i].GetLocation());
                if(Distance>MaximumMove){MaximumMove=Distance;MaximumId=i;}
            }
        }
        return;
    }
    double Sample=FMath::Fmod(Seconds*TickRate,double(NumFrames));
    int j=FMath::Clamp(int(Sample),0,NumFrames-1),k=FMath::Min(j+1,NumFrames-1);
    float Weight=float(Sample-j);
    const float* Data=reinterpret_cast<const float*>(Keys.GetData());
    for(int i=0;i<Tracks.Num();++i)
    {
        auto Read=[](const float* M)
        {
            return FTransform(FQuat(M[3],M[4],M[5],M[6]).GetNormalized(),FVector(M[0],M[1],M[2]),FVector(M[7],M[8],M[9]));
        };
        const float* Row=Data+i*NumFrames*10;
        Tracks[i].Blend(Read(Row+j*10),Read(Row+k*10),Weight);
    }
}
void FThamesLife::MakeRoom(const FVector& P,FVector Heading,FVector& Prev,float Delta)
{
    FCollisionQueryParams Query(SCENE_QUERY_STAT(Thames_PersonalSpace),true);
    FVector Local=VisitorPoint104(P)-P;
    // See a fast bicycle early. Pick a safe side on the existing footway,
    // never replace the physical contact test with an avoidance hint.
    if(BikeHere104()&&Rig.Bike.Speed>104.){
        const double Lead=FMath::Clamp(Rig.Bike.Speed*.58,164.,1510.);
        const double Ahead=FVector::DotProduct(P-Visitor,BikeAxis104);
        if(Ahead>0.&&Ahead<Lead+295.){
            Local=Visitor+BikeAxis104*FMath::Min(Ahead,Lead)-P;
            Heading=BikeAxis104;
        }
    }
    // A cyclist turning into a shared path can be a full lane away from
    // the straight-ahead extrapolation. Give the walker time to sidestep.
    // A route on a deck above a person does not displace them below.
    if(AheadCount104&&FVector::DistSquared2D(P,Visitor)<FMath::Square(1900.)){
        // Once a signed bend is available its swept centreline owns the
        // side decision, including a safe distance outside the lane. Picking
        // the *smaller* of tangent and route distances can flip the side on
        // the approach and guide a walker into the front wheel. Use the same
        // local search radius as below. Free riding still uses the tangent.
        double Best104=FMath::Square(470.);
        FVector Prev104=Visitor;
        for(int32 J104=0;J104<AheadCount104;++J104){
            const FVector Next104=CourseAhead104[J104];
            const FVector AB104=Next104-Prev104;
            const double DD104=AB104.SizeSquared2D();
            if(DD104>4.&&DD104<FMath::Square(431.)){
                const FVector VP104=P-Prev104;
                const double U104=FMath::Clamp((VP104.X*AB104.X+VP104.Y*AB104.Y)/DD104,0.,1.);
                const FVector To104=AB104*U104-VP104;
                if(To104.SizeSquared2D()<Best104&&FMath::Abs(To104.Z)<109.&&(AB104|BikeAxis104)>0.){
                    Best104=To104.SizeSquared2D();
                    Local=To104;
                    Heading=AB104.GetSafeNormal2D();
                }
            }
            Prev104=Next104;
        }
    }
    if(Local.SizeSquared2D()>470.*470.||FMath::Abs(Local.Z)>112){Prev=FVector::ZeroVector;return;}
    FVector Side=FVector::CrossProduct(FVector::UpVector,Heading);
    double Along=FVector::DotProduct(Local,Heading);
    double Across=FVector::DotProduct(Local,Side);
    const double Overtake=1.-FMath::SmoothStep(62.,Along<0?191.:286.,FMath::Abs(Along));
    double Clearance=FMath::Clamp(89.-FMath::Abs(Across),0.,85.);
    if(Clearance*Overtake<.01&&Prev.IsNearlyZero(.5)){Prev=FVector::ZeroVector;return;}
    const double Direction=FMath::Abs(Across)<16&&Prev.Size2D()>8?FMath::Sign(FVector::DotProduct(Prev,Side)):Across>0?-1.:1.;
    // Commit to the same kerb while crossing a marked course. When the
    // bicycle brakes, avoid immediately stepping back under the front tyre.
    const double CourseSide104=FVector::DotProduct(Prev,Side);
    const bool Hold104=AheadCount104&&FMath::Abs(Across)<53.&&FMath::Abs(CourseSide104)>15.;
    const double StepSide104=Hold104?FMath::Sign(CourseSide104):Direction;
    if(AheadCount104)Clearance=FMath::Clamp(105.+Across*StepSide104,0.,128.);
    auto Test=[&](const FVector Push,FVector& Safe)
    {
        const FVector Q=P+Push;
        FHitResult Hit;
        if(World->LineTraceSingleByChannel(Hit,P+FVector(0,0,91),Q+Push.GetSafeNormal2D()*22+FVector(0,0,91),ECC_Visibility,Query))return false;
        if(!World->LineTraceSingleByChannel(Hit,Q+FVector(0,0,21),Q-FVector(0,0,24),ECC_Visibility,Query))return false;
        if(FMath::Abs(Hit.ImpactNormal.Z)<.7)return false;
        Safe=Hit.ImpactPoint-P;return true;
    };
    FVector Goal=FVector::ZeroVector;
    if(Clearance*Overtake>0)
    {
        const FVector Wanted=Side*StepSide104*Clearance*Overtake;
        if(!Test(Wanted,Goal)&&!Test(Wanted*.60,Goal))Test(Wanted*(-1.06),Goal);
    }
    Prev=BikeHere104()?FMath::VInterpConstantTo(Prev,Goal,Delta,198.f):FMath::VInterpTo(Prev,Goal,Delta,6.4f);
}
void FThamesLife::Passersby(float Delta,const FVector& Camera)
{
    // Offset the root and the umbrella together. Never drive a passerby through
    // a tested wall, over the edge of the embankment, or up a large step.
    if(bReplay||!bVisitor||!World)return;
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_PersonalSpace);
    for(int i=0;i<Clips.Num();++i)
    {
        if(Clips[i].Kind!=2||Clips[i].Parent!=i)continue;
        const FVector P=Tracks[i].GetLocation();
        if(!WithinGreen(P)){Deflection[i]=FVector::ZeroVector;continue;}
        MakeRoom(P,Tracks[i].GetUnitAxis(EAxis::Y).GetSafeNormal2D(),Deflection[i],Delta);
    }
    for(int i=0;i<Clips.Num();++i)
        if(Clips[i].Kind==2)Tracks[i].AddToTranslation(Deflection[Clips[i].Parent]);
}
FVector FThamesLife::SeatOffset(const FVector& P) const
{
    return EyeCentre+WheelRotation.RotateVector(P-EyeCentre)-P;
}
void FThamesLife::SetSky(UTextureCube* Cube)
{
    if(!Cube)return;
    if(Sky.IsValid())Sky->SetTextureParameterValue(TEXT("SkySource"),Cube);
    if(Dome.IsValid())Dome->GetLightComponent()->SetCubemap(Cube);
}
// Keep the current sky and lighting coherent while the next weather probe streams.
// Only the selected sky and one in-flight request need to remain resident here.
bool FThamesLife::PrepareWeather(int Requested)
{
    if(!Host.IsValid()||!Host->WeatherSkies.IsValidIndex(Requested-1))return true;
    if(RequestedSky!=Requested)
    {
        if(SkyRequest){SkyRequest->CancelHandle();SkyRequest.Reset();}
        RequestedSky=Requested;
    }
    auto& Probe=Host->WeatherSkies[Requested-1];
    if(Probe.IsValid()&&(!SkyRequest||SkyRequest->HasLoadCompleted()))return true;
    if(!SkyRequest)
    {
        SkyRequest=UAssetManager::GetStreamableManager().RequestAsyncLoad(Probe.ToSoftObjectPath(),FStreamableDelegate(),FStreamableManager::AsyncLoadHighPriority);
    }
    return !SkyRequest||SkyRequest->HasLoadCompleted()||SkyRequest->WasCanceled();
}

void FThamesLife::SetWeather(bool bForce)
{
    using namespace ThamesAtmos;
    if(!Settings||!Host.IsValid())return;
    const int W=Settings->Weather;
    using P105=FThamesVisual105;
    const auto T=Settings->Visual105();
    const int32 Key=T[P105::Sun]+4*(T[P105::Contact]+4*(T[P105::Mist]+5*(T[P105::Glow]+5*T[P105::Glass])));
    const bool Fixtures=LastWeather!=W||LastLamps105!=T[P105::Lamps]||LastQuality!=Settings->Quality;
    const bool Changed=Fixtures||Key!=LastLighting105;
    if(!bForce&&!Changed)return;
    const FSky& ConditionsNow=Conditions[W-1];const auto& C=ConditionsNow;
    // The Cycles reference is AgX medium-high contrast. Compensate the different
    // view transform and hemispherical weighting of UE's dynamic sky.
    const bool Night=W==4||W==5;
    const bool Day=W==1;
    const float Offsets[]={-.278f,-.218f,-.188f,-.237f,-.33f,-.026f};
    const float SkyGain[]={.94f,.913f,.958f,.899f,.85f,.892f};
    constexpr float SkyFill[]={.92f,.86f,.88f,1.41f,1.78f,2.12f};
    const float Ambient=SkyFill[W-1]*(Settings->Quality?1.05f:1.f);
    const float Bias=C.EV+Offsets[W-1]+Exposure.GetValueOnGameThread();
    const float Strength=(Settings->Quality?.67f:.896f)*Occlusion.GetValueOnGameThread();
    if(Host->WeatherSkies.IsValidIndex(W-1))SetSky(Host->WeatherSkies[W-1].LoadSynchronous());
    if(SkyRequest&&RequestedSky==W){SkyRequest->ReleaseHandle();SkyRequest.Reset();}
    if(Sun.IsValid())
    {
        auto* L=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
        Sun->SetActorRotation(FRotator(-C.Elevation,-C.Azimuth,0));
        L->SetLightColor(C.Sun,false);
        L->SetIntensity(C.Power*Direct.GetValueOnGameThread());
        L->SetLightSourceAngle(C.Angle);
        L->SetCastShadows(!Settings->bAuditShadows);
        L->SetShadowAmount(1.f);
        // World centimetres. Let VSM do the silhouettes; this is only for
        // the last part of the gap under shoes, fence feet and paving kerbs.
        L->ContactShadowLengthInWS=true;
        constexpr float ContactScale[]={.48f,.78f,1.f,1.24f};
        const float Cast105=(!Settings->Tune105.Use105&&Settings->Tune105.Stored[P105::Contact]<0)?1.f:ContactScale[T[P105::Contact]];
        L->ContactShadowLength=Cast105*(W==6?14.f:W==3?12.f:8.f);
        L->ContactShadowCastingIntensity=W==5?.28f:W==1?.41f:.61f;
        L->ContactShadowNonCastingIntensity=0.f;
        L->SetVolumetricScatteringIntensity(W==2?1.24f:W==3?.9f:W==6?.44f:.75f);
        L->MarkRenderStateDirty();
        L->SetDynamicShadowDistanceMovableLight(T[P105::Sun]==3?31600.f:18700.f);
        L->SetVisibility(C.Power>0);
    }
    if(Dome.IsValid())
    {
        auto* L=Dome->GetLightComponent();
        FirstDome=Ambient*AmbientScale.GetValueOnGameThread();
        L->SetIntensity(FirstDome);
    }
    if(Air.IsValid())
    {
        auto* L=Air->GetComponent();
        L->SetFogDensity(C.Density*14.427f*Fog.GetValueOnGameThread()*(Day?1.083f:W==4?.794f:.935f));
        L->SetFogInscatteringColor(W==4?FLinearColor(.062f,.114f,.183f):C.Air);
        L->SetVolumetricFog(T[P105::Mist]>0);L->SetVolumetricFogDistance(T[P105::Mist]>=4?21800.f:12600.f);
        L->SetVolumetricFogExtinctionScale(.882f);
    }
    if(Grade.IsValid())
    {
        auto& PP=Grade->Settings;
        PP.bOverride_AutoExposureBias=true;
        BaseExposure=Bias;PP.AutoExposureBias=BaseExposure;
        PP.bOverride_BloomIntensity=true;
        constexpr float Glow105[]={0.f,.55f,.79f,1.f,1.145f};
        const float Gain105=(!Settings->Tune105.Use105&&Settings->Tune105.Stored[P105::Glow]<0)?1.f:Glow105[T[P105::Glow]];
        PP.BloomIntensity=Gain105*(W==5?.416f:W==4?.348f:.168f);
        PP.bOverride_FilmToe=true;PP.FilmToe=Night?.493f:.529f;
        PP.bOverride_FilmShoulder=true;PP.FilmShoulder=.288f;
        PP.bOverride_ColorSaturation=true;
        PP.ColorSaturation=FVector4(1.f,1.f,1.f,Night?.82f:.954f);
        PP.bOverride_ColorGain=true;
        PP.ColorGain=W==4?FVector4(.976f,1.f,.993f,1.f):Night?FVector4(1.012f,1.f,.989f,1.f):FVector4(1.014f,1.f,.974f,1.f);
        PP.bOverride_ScreenSpaceReflectionIntensity=true;
        PP.ScreenSpaceReflectionIntensity=100.f;
        PP.bOverride_ScreenSpaceReflectionMaxRoughness=true;
        PP.ScreenSpaceReflectionMaxRoughness=.582f;
        PP.bOverride_ScreenSpaceReflectionQuality=true;
        PP.ScreenSpaceReflectionQuality=T[P105::Glass]==3?99:78;
    }
    if(MPC.IsValid())
    {
        FirstResponse=FLinearColor(Emission.GetValueOnGameThread()*(Night?1.64f:1.312f),DomeScale.GetValueOnGameThread()*SkyGain[W-1],Strength,W==5?1.38f:1.f);
        MPC->SetVectorParameterValue(TEXT("Response"),FirstResponse);
        MPC->SetVectorParameterValue(TEXT("Current"),FLinearColor(Choppy.GetValueOnGameThread()*(Night?1.04f:1.06f),Swell.GetValueOnGameThread()*.37f,Surface.GetValueOnGameThread()*1.10f,Tidal.GetValueOnGameThread()*(W==4?.87f:.96f)));
        const float Sparkle[]={.019f,.011f,.061f,.118f,.138f,.0033f};
        MPC->SetVectorParameterValue(TEXT("Lustre"),FLinearColor(Glints.GetValueOnGameThread()*Sparkle[W-1]*StreetScale.GetValueOnGameThread(),Spread.GetValueOnGameThread()*.56f,1.f,1.f));
        MPC->SetVectorParameterValue(TEXT("Glazing"),FLinearColor(Enclosure.GetValueOnGameThread()*(Settings->Quality?1.047f:.855f),Plate.GetValueOnGameThread()*1.269f,Trim.GetValueOnGameThread()*(Settings->Quality?1.12f:1.30f),Contact.GetValueOnGameThread()));
        FirstPigment=FLinearColor(Damp.GetValueOnGameThread()*.948f,Mortar.GetValueOnGameThread(),Court.GetValueOnGameThread()*(Night?.654f:W==3?.78f:1.f)*(Settings->Quality?1.f:1.14f),Vestibule.GetValueOnGameThread()*(Night?.67f:1.f));
        MPC->SetVectorParameterValue(TEXT("Pigment"),FirstPigment);
        MPC->SetVectorParameterValue(TEXT("Air"),FLinearColor(C.Air.R,C.Air.G,C.Air.B,C.Density));
    }
    if(Fixtures){
    ResetPools105();
    for(int L:ActiveLights)
    {
        if(Lamps[L].Light.IsValid())Lamps[L].Light->DestroyComponent();
        Lamps[L].Light.Reset();
    }
    ActiveLights.Reset();LightTime=-1;ShowersTime=-1;
    }
    LastLighting105=Key;LastLamps105=T[P105::Lamps];
    LastLightArea=-1.f;LastWaterfront=-1.f;
    LastWeather=W;LastQuality=Settings->Quality;
    UpdateRain();
    UE_LOG(LogTemp,Display,TEXT("THAMES_SKY %d exposure=%.3f"),W,Bias);
}

void FThamesLife::RefreshRiverMirror(const FVector& View)
{
    using namespace ThamesAtmos;
    const int Mode=Mirror.GetValueOnGameThread();
    const bool bNear=FMath::Abs(View.X+19000.)<98000&&FMath::Abs(View.Y-1200.)<(RiverMirror.IsValid()?38500:33000);
    const bool bDiffuseLumen=Settings->Lumen<0?Settings->Quality==1:Settings->Lumen>0;
    const bool bEnable=Mode>0&&!bDiffuseLumen&&bNear;
    if(!bEnable)
    {
        if(RiverMirror.IsValid()){RiverMirror->DestroyComponent();RiverMirror.Reset();}
        return;
    }
    if(RiverMirror.IsValid())return;
    const auto* Clip=IConsoleManager::Get().FindConsoleVariable(TEXT("r.AllowGlobalClipPlane"));
    if(!Clip||!Clip->GetInt())return;
    auto* M=NewObject<UPlanarReflectionComponent>(Host.Get(),NAME_None,RF_Transient);
    M->SetMobility(EComponentMobility::Movable);
    M->SetCanEverAffectNavigation(false);
    M->bShowPreviewPlane=false;
    M->ScreenPercentage=FMath::Clamp(MirrorPixels.GetValueOnGameThread(),25,100);
    M->PrefilterRoughness=RiverBlur.GetValueOnGameThread();
    M->PrefilterRoughnessDistance=13500.f;
    M->NormalDistortionStrength=Refraction.GetValueOnGameThread();
    M->ExtraFOV=3.75f;
    M->DistanceFromPlaneFadeoutStart=22.f;
    M->DistanceFromPlaneFadeoutEnd=35.f;
    M->AngleFromPlaneFadeStart=22.f;
    M->AngleFromPlaneFadeEnd=32.f;
    M->bRenderSceneTwoSided=false;
    M->ShowFlags.SetMotionBlur(false);
    M->ShowFlags.SetAmbientOcclusion(false);
    M->ShowFlags.SetContactShadows(false);
    M->ShowFlags.SetLightShafts(false);
    M->ShowFlags.SetDepthOfField(false);
    M->ShowFlags.SetTemporalAA(false);
    M->LODDistanceFactor=1.55f;
    M->SetupAttachment(Host->GetRootComponent());
    // Mean tide is 122 cm with 9.5 cm maximum wind displacement. Place the
    // clip plane just above the crests to keep water out of its own capture.
    M->SetWorldTransform(FTransform(FRotator::ZeroRotator,FVector(-18000.,2800.,131.8),FVector(39.,18.,1.)));
    M->RegisterComponent();
    RiverMirror=M;
    UE_LOG(LogTemp,Display,TEXT("THAMES_RIVER planar=%d distortion=%.1f prefilter=%.4f"),M->ScreenPercentage,M->NormalDistortionStrength,M->PrefilterRoughness);
}
void FThamesLife::StepPopulation(const FVector& Eye,float Delta)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_Timetables);
    NumLive=0;Pending=0;NumGroups=0;
    Bodies104.Reset();
    WalkMax104=RoleMax104=NatureMax104=BirdMax104=0.;
    if(Settings->bNoLife)return;
    for(auto& C:Companies)
    {
        C.Selection.Reset();C.Current.Reset();
        C.PavementNearest=DBL_MAX;C.bPavement=false;
    }
    OnPavement=0;
    if(!ClosedRoad96&&(!bArchitectureOnly || (bStreet95&&Settings->Shows95(0)))&&!Settings->bIsolatePeople)
        StepPavements(Eye,bFrozen?0.f:Delta);
    if(bStreet95)StepStreet95(Eye,bFrozen?0.:double(Delta));
    StepLocal(bFrozen?0.:double(Delta),Eye);
    if(Quarter104){Quarter104->Tick(*this,Eye,bFrozen?0.:double(Delta));NumLive+=Quarter104->Playing;}
    if(Habitat104)Habitat104->Tick(*this,Eye,bFrozen?0.:double(Delta));
    if(bRange104&&Elapsed>=PeopleDue104){
        PeopleDue104=Elapsed+.4;
        double Longest=0.,Car=0.,Bus=0.,Boat=0.;int32 Driven=0,Breach=0;
        for(int32 Run:Active104){
            const auto& R=Runs95[Run];
            if(!R.bAwake104)continue;
            ++Driven;
            const double Dist=FVector::Distance(Eye,R.Body.GetLocation());
            if(Dist>R.Limit104()+.001)++Breach;
            Longest=FMath::Max(Longest,Dist/R.Limit104());
            if(R.Tag==3)Boat=FMath::Max(Boat,Dist);
            else if(R.Length>500.)Bus=FMath::Max(Bus,Dist);
            else Car=FMath::Max(Car,Dist);
        }
        THAMES_EVENT96(Display,TEXT("RANGE104 t=%.3f pos=%.2f,%.2f,%.2f total=%d active=%d probes=%d visible=%d car=%.1f bus=%.1f boat=%.1f ratio=%.5f leak=%d walkers=%d roles=%d touch=%d walk=%.1f role=%.1f nature=%.1f bird=%.1f"),
            Seconds,Eye.X,Eye.Y,Eye.Z,Runs95.Num(),Driven,Probes104,TrafficView104.Num(),Car,Bus,Boat,Longest,Breach,OnPavement,Quarter104?Quarter104->Playing:0,Bodies104.Num(),FMath::Sqrt(WalkMax104),FMath::Sqrt(RoleMax104),FMath::Sqrt(NatureMax104),FMath::Sqrt(BirdMax104));
    }
    for(auto& C:Companies)
    {
        // Do not just skip the update. The previous visible batch would then
        // remain frozen in the world (and reachable by the acoustic sampler).
        if(ClosedRoad96&&(C.bCrowd||(C.bVehicle&&!C.bRail))){
            if(!C.Last.IsEmpty()){
                if(auto* Group=C.Group.Get())Group->ClearInstances();
                C.Last.Reset();C.Previous.Reset();C.Next=0.;
            }
            continue;
        }
        if((Settings->bIsolateCars&&C.bVehicle&&!C.bRail)||
           (Settings->bIsolatePeople&&C.bCrowd)||
           (Settings->bIsolateWheel&&C.bEye))continue;
        bool bWanted=C.bPavement;
        double Nearest=C.PavementNearest;
        for(int i=0;i<C.Members.Num();i++)
        {
            auto& Item=C.Members[i];
            // Apply the same actor-level gate to the travelling body, riders, glass and wheels.
            // A passenger never inherits the landmark's skyline range.
            if(ClosedRoad96&&(Item.PassengerSeed||Item.FleetRoot>=0)){Item.bVisible=false;continue;}
            if(Item.PassengerSeed&&((Item.Eye&&FVector::DistSquared(Eye,EyeCentre)>FMath::Square(23700.))||
                (!Item.Eye&&Item.Track==LaunchBody102&&FVector::DistSquared(Eye,Launch.GetLocation())>FMath::Square(18500.)))){
                Item.bVisible=false;continue;
            }
            if(Item.bOffstage||((C.bVehicle||C.bCrowd||C.bGull||C.bWater)&&QuietTrack(Item.Track))){Item.bVisible=false;continue;}
            FTransform T=Item.Track>=0?Tracks[Item.Track]:Item.At;
            if(Item.Track>=0&&T.GetScale3D().GetAbsMax()<.004){Item.bVisible=false;continue;}
            // Decide once in parent space. The two bogies, glazing and body
            // stay on the same side of the boundary, also in the archive replay.
            if(Item.FleetSide)
            {
                const FVector Root=Item.Track>=0?Tracks[Item.FleetRoot].GetLocation():T.GetLocation();
                if(FVector::DistSquared(Eye,Root)<FMath::Square(Item.Far+16700.))bWanted=true;
                if(GreenTraffic(Root)!=(Item.FleetSide>0)){Item.bVisible=false;continue;}
            }
            if(Item.Local>=800&&Item.Local<800+2*Shops.Num()&&FVector::DistSquared(Eye,T.GetLocation())>FMath::Square(Item.Far+8300.)){
                Item.bVisible=false;continue;
            }
            if(Item.Local!=INDEX_NONE&&!PlaceLocal(Item,T,Eye)){Item.bVisible=false;continue;}
            if(Item.Eye==1)
            {
                T.SetLocation(EyeCentre+WheelRotation.RotateVector(T.GetLocation()-EyeCentre));
                T.SetRotation((WheelRotation*T.GetRotation()).GetNormalized());
            }
            else if(Item.Eye==2)
            {
                T.AddToTranslation(SeatOffset(Item.Pivot));
                if(Item.PassengerSeed&&FVector::DistSquared(Eye,T.GetLocation())<FMath::Square(14200.))
                {
                    const double Seed=Item.PassengerSeed*1.75313;
                    const double Clock=Seconds*(.84+.18*FMath::Cos(Seed));
                    const double Gaze=.117*FMath::Sin(Clock*.77+Seed)+.072*FMath::Sin(Clock*.234+Seed*2.);
                    const double Lean=.0095*FMath::Sin(Clock*1.53+Seed);
                    T.SetRotation((T.GetRotation()*FQuat(FVector::UpVector,Gaze)*FQuat(FVector::ForwardVector,Lean)).GetNormalized());
                }
            }
            // A standing passenger has a transform local to the moving boat.
            // A shared heading is applied before the wave motion. The foot anchor
            // is invariant and the rocking deck follows the same track as the avatar.
            if(Item.Track==LaunchBody102&&Item.PassengerSeed!=0&&Item.Eye==0)
            {
                FTransform LocalPassenger=Item.At;
                const double Phase=double(Item.PassengerSeed)*.8135;
                const double Clock=Seconds*(.731+.119*FMath::Sin(Phase));
                const double Gaze=.091*FMath::Sin(.873*Clock+Phase)+.058*FMath::Sin(Clock*.29+Phase*1.94);
                const double Lean=.0055*FMath::Cos(Clock*1.14+Phase);
                LocalPassenger.SetRotation((LocalPassenger.GetRotation()*FQuat(FVector::UpVector,Gaze)*FQuat(FVector::ForwardVector,Lean)).GetNormalized());
                LocalPassenger.SetScale3D(FVector(1.,1.,1.+.0013*FMath::Sin(Clock*1.72+Phase)));
                T=LocalPassenger*T;
            }
            // Two Swiss dials. Documentary daytime cycle, starting at 16:59:42,
            // shared by all cameras and reloads of this streaming cell.
            if(Item.Dial&&FVector::DistSquared(Eye,T.GetLocation())<FMath::Square(97500.))
            {
                const double Local=FMath::Fmod(61182.+Seconds,86400.);
                const double Within=FMath::Fmod(Local,3600.);
                const int32 Hour=FMath::FloorToInt(Local/3600.);
                const bool Plays=Hour==12||(Hour>=17&&Hour<=20);
                if(Item.Dial<=3)
                {
                    // Smith of Derby's two-minute hold over the hour.
                    double Turn=Item.Dial==1 ? Local/43200. :
                        Item.Dial==2 ? (Within<120. ? 0. : FMath::FloorToDouble(Within/60.)/60.) : FMath::Fmod(Local,60.)/60.;
                    T.SetRotation((T.GetRotation()*FQuat(FVector(-1,0,0),UE_DOUBLE_TWO_PI*Turn)).GetNormalized());
                }
                else if(Item.Dial==4)
                {
                    const double Perform=Plays ? FMath::Min(Within,300.) : 0.;
                    T.SetRotation((T.GetRotation()*FQuat(FVector::UpVector,-UE_DOUBLE_TWO_PI*Perform/60.)).GetNormalized());
                }
                else if(Item.Dial==5)
                {
                    const double F=Plays ? FMath::Clamp(FMath::Min(Within/5.,(300.-Within)/5.),0.,1.) : 0.;
                    T.AddToTranslation(FVector(0,0,-83.*F*F*(3.-2.*F)));
                }
            }
            // Only other visitors in the current capsule can obstruct the player's boom.
            // Use a small hysteresis band to keep a stepped turn from flashing the same figure.
            if(bRidingCabin && C.bCrowd && Item.Eye==2 && Item.Pivot.Equals(ActivePivot,.1))
            {
                const FVector Body=T.GetLocation();
                const FVector Ray=FVector(Eye.X-Visitor.X,Eye.Y-Visitor.Y,0.);
                const FVector Offset=FVector(Body.X-Visitor.X,Body.Y-Visitor.Y,0.);
                const double Along=FMath::Clamp(FVector::DotProduct(Offset,Ray)/FMath::Max(1.,Ray.SizeSquared()),0.,1.);
                const double Gap=Item.bVisible?0.:16.;
                if((Offset-Ray*Along).SizeSquared()<FMath::Square(63.+Gap) ||
                   FVector::DistSquared2D(Eye,Body)<FMath::Square(93.+Gap))
                {
                    Item.bVisible=false;continue;
                }
            }
            if(C.bCrowd&&bVisitor&&!Item.Eye)
            {
                FVector Body=Item.Track>=0&&!bReplay?Tracks[Clips[Item.Track].Parent].GetLocation():T.GetLocation();
                if(FVector::DistSquared2D(Eye,Body)<FMath::Square(36.)&&Eye.Z>Body.Z-10&&Eye.Z<Body.Z+206)
                {
                    Item.bVisible=false;continue;
                }
            }
            const double D=FVector::DistSquared(Eye,T.GetLocation());
            double Range=Item.Far;
            if(Settings->Quality && C.bCrowd)Range*=1.48;
            if(C.bCrowd||Item.PassengerSeed)Range=FMath::Min(Range,14400.);
            if(D<FMath::Square(Range+(C.bVehicle?14500.:6900.)))bWanted=true;
            if(D>FMath::Square(Range+(Item.bVisible?2160.:0.))){Item.bVisible=false;continue;}
            Item.bVisible=true;
            C.Selection.Add(i);
            C.Current.Add(T);
            if(C.bCrowd&&Item.Eye==0&&!Item.PassengerSeed&&C.Model.IsValid())
                RegisterStreet104(T.GetLocation(),24.,173.,3000000+i);
            Nearest=FMath::Min(D,Nearest);
        }
        if(bWanted)C.Seen=Elapsed;
        if(!bWanted&&Elapsed-C.Seen>6)
        {
            if(auto* Group=C.Group.Get()){Group->DestroyComponent();C.Group.Reset();}
            if(C.Ticket){C.Ticket->ReleaseHandle();C.Ticket.Reset();}
            C.Last.Reset();C.Previous.Reset();continue;
        }
        if(!C.Group.IsValid()&&!C.Ticket&&!C.Model.IsValid())
        {
            if(bWanted)C.Ticket=UAssetManager::GetStreamableManager().RequestAsyncLoad(C.Model.ToSoftObjectPath(),FStreamableDelegate(),FStreamableManager::AsyncLoadHighPriority);
        }
        if(C.Selection.IsEmpty())
        {
            if(C.Group.IsValid()&&!C.Last.IsEmpty())
            {
                C.Group->ClearInstances();C.Last.Reset();C.Previous.Reset();
            }
            continue;
        }
        if(!C.Group.IsValid())
        {
            auto* Mesh=C.Model.Get();
            if(!Mesh)
            {
                if(!C.Ticket||!C.Ticket->HasLoadCompleted())Pending++;
                else if(C.Next<=Elapsed)
                {
                    THAMES_EVENT96(Warning,TEXT("THAMES Missing streamed mesh %s"),*C.Id);C.Next=Elapsed+300;
                }
                continue;
            }
            auto* Group=NewObject<UInstancedStaticMeshComponent>(Host.Get(),NAME_None,RF_Transient);
            C.Group=Group;Group->SetStaticMesh(Mesh);
            Group->SetMobility(EComponentMobility::Movable);
            Group->SetCanEverAffectNavigation(false);
            Group->SetGenerateOverlapEvents(false);Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Group->SetCastShadow(!Settings->bAuditShadows&&!C.bGull&&!C.bWater);
            Group->SetAffectDistanceFieldLighting(false);
            Group->SetHasPerInstancePrevTransforms(true);
            if(C.bCrowd)Group->SetNumCustomDataFloats(1);
            Group->SetBoundsScale(C.bCrowd?1.25f:1.033f);
            Group->SetupAttachment(Host->GetRootComponent());
            Group->RegisterComponent();
            C.Last.Reset();
        }
        NumLive+=C.Selection.Num();NumGroups++;
        const bool Changed=C.Selection!=C.Last;
        if(!Changed&&(C.Next>Elapsed||bFrozen))continue;
        auto* Group=C.Group.Get();
        if(Changed)
        {
            Group->ClearInstances();
            Group->AddInstances(C.Current,false,false,false);
            if(C.bCrowd)
            {
                // Slot zero stays zero on Blender's authored extras. Identity travels
                // with this particular passer-by, independent of stream / sort order.
                for(int32 J=0;J<C.Selection.Num();++J)
                {
                    const uint32 Member=uint32(C.Selection[J]);
                    if(Member>=1000000u && Member<2000000u)
                    {
                        uint32 V=Member*0x9e3779b9u;
                        V^=V>>16u;V*=0x7feb352du;V^=V>>15u;
                        Group->SetCustomDataValue(J,0,float(1u+(V%2027u)),false);
                    }
                }
                Group->MarkRenderStateDirty();
            }
            Group->SetHasPerInstancePrevTransforms(true);
            C.Previous=C.Current;C.Last=C.Selection;
        }
        else
        {
            for(int j=0;j<C.Previous.Num();j++)
            {
                if(FVector::DistSquared(C.Previous[j].GetLocation(),C.Current[j].GetLocation())>1000000.)C.Previous[j]=C.Current[j];
            }
            Group->BatchUpdateInstancesTransforms(0,C.Current,C.Previous,false,false,true);
            C.Previous=C.Current;
        }
        C.Next=Elapsed+((Settings->Quality||Nearest<8100.*8100.||C.bEye)?0.:Nearest<19000.*19000.?.027:.052);
    }
}
void FThamesLife::StepLights(const FVector& Eye)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_PracticalLights);
    if(Settings->bNoLights)return;
    using namespace ThamesAtmos;
    const double LocalClock=FMath::Fmod(61182.+Seconds,86400.);
    const int32 OnHour=FMath::FloorToInt(LocalClock/3600.);
    const double AtHour=FMath::Fmod(LocalClock,3600.);
    const float Bells=(OnHour==12||(OnHour>=17&&OnHour<=20)) ?
        FMath::SmoothStep(.01f,4.99f,float(FMath::Min(AtHour,300.-AtHour))) : 0.f;
    if(LightTime<=Elapsed)
    {
        // Distance + hysteresis. Only local fixtures are created, remote lights remain visible through emissive geometry.
        LightTime=Elapsed+.148;
        const FSky& Day=Conditions[Settings->Weather-1];
        TArray<int,TInlineAllocator<128>> Candidates;
        int Limit=MaxLightCount.GetValueOnGameThread();
        const bool Evening=Settings->Weather==4||Settings->Weather==5||Settings->Weather==3;
        const int LampGrade=Settings->Visual105()[FThamesVisual105::Lamps];
        const bool Extra=LampGrade==3;
        if(Limit<=0)Limit=Extra?(Evening?138:88):LampGrade==0?(Evening?48:24):
            LampGrade==1?(Evening?68:34):(Evening?81:43);
        if(Settings->TrialLampLimit>0)Limit=FMath::Clamp(Settings->TrialLampLimit,1,160);
        FindPracticalLights94(Eye);
        for(int i:LocalLights94)
        {
            auto& L=Lamps[i];
            if(L.Track>=0&&Tracks[L.Track].GetScale3D().GetAbsMax()<.004)continue;
            FTransform T=L.Track>=0?L.Mount*Tracks[L.Track]:L.Base;
            float D=float(FVector::Distance(Eye,T.GetLocation()));
            float Watt=L.Power*(L.bConcourse?(L.bEvening?(.108f+.381f*Day.Evening):(.646f-.328f*Day.Evening)):(L.bEvening?Day.Evening:Day.Lights));
            float Range=FMath::Clamp(4600.f+FMath::Sqrt(Watt)*575.f+(L.Type==1?L.Width*.6f:0.f),4650.f,30700.f);
            Range*=Extra?1.42f:.90f;
            if(L.bWash && Evening)Range=Extra?83900.f:71900.f;
            if(L.bPalace&&Evening)Range=114000.f;
            if(L.bBridge && Evening)Range=49200.f;
            if(L.bShow){if(Bells<=.001f)continue;Range=3970.f;}
            if(L.bStreet && Evening)Range=Extra?19000.f:13300.f;
            if(L.Track>=0)Range=FMath::Min(Range,6900.f);
            // Local pools under station ceilings. Keep just the landing lit from the street.
            if(L.bConcourse)Range=Eye.Z>T.GetLocation().Z+86.0 ? 715.f : (Extra?2180.f:1660.f);
            if(L.bPool94)
            {
                // No day cut in a covered space. The two fluxes are authored independently.
                Watt=FMath::Lerp(L.Power,L.Width,Day.Evening);
                Range=Extra?2850.f:2140.f;
                if(D>810.f&&FMath::Abs(Eye.Z-T.GetLocation().Z)>650.)continue;
            }
            if(Watt>.054f&&D<Range+(L.Light.IsValid()?(L.bConcourse?290.f:1470.f):0.f))
            {
                L.Score=D/FMath::Clamp(FMath::Sqrt(FMath::Sqrt(Watt)),.75f,3.5f)*(L.Light.IsValid()?.764f:1.f);
                if(L.bWash&&Evening)L.Score*=L.bPalace?.06f:.215f;
                if(L.bBridge&&Evening)L.Score*=.43f;
                if(L.bShow)L.Score*=.243f;
                Candidates.Add(i);
            }
        }
        Candidates.Sort([&](int a,int b){return Lamps[a].Score<Lamps[b].Score;});
        if(Candidates.Num()>Limit)Candidates.SetNum(Limit,EAllowShrinking::No);
        for(int Prev:ActiveLights)
        {
            if(Candidates.Contains(Prev))continue;
            auto& L=Lamps[Prev];
            if(auto* Light=L.Light.Get())Light->DestroyComponent();
            L.Light.Reset();
        }
        ActiveLights.Reset();
        for(int i:Candidates)
        {
            auto& L=Lamps[i];
            ActiveLights.Add(i);
            if(L.Light.IsValid())continue;
            ULocalLightComponent* Lamp=nullptr;
            auto* Owner=Host.Get();
            if(L.Type==1)
            {
                auto* Rect=NewObject<URectLightComponent>(Owner,NAME_None,RF_Transient);
                Rect->SetSourceWidth(FMath::Max(8.f,L.Width));Rect->SetSourceHeight(FMath::Max(8.f,L.Height));
                Lamp=Rect;
            }
            else if(L.Type==2)
            {
                auto* Spot=NewObject<USpotLightComponent>(Owner,NAME_None,RF_Transient);
                Spot->SetOuterConeAngle(FMath::Clamp(L.Cone,4.f,84.f));Spot->SetInnerConeAngle(FMath::Clamp(L.Cone*.62f,2.f,63.f));
                Lamp=Spot;
            }
            else
            {
                auto* Point=NewObject<UPointLightComponent>(Owner,NAME_None,RF_Transient);
                Point->SetSourceRadius(FMath::Clamp(L.Radius,1.f,140.f));Lamp=Point;
            }
            L.Light=Lamp;
            Lamp->SetMobility(EComponentMobility::Movable);
            Lamp->SetIntensityUnits(ELightUnits::Lumens);
            const float Watt=L.Power*(L.bConcourse?(L.bEvening?(.108f+.381f*Day.Evening):(.646f-.328f*Day.Evening)):(L.bEvening?Day.Evening:Day.Lights))*Bulbs.GetValueOnGameThread();
            L.Gain=L.Type==2?.374f:.31f;
            if(L.bShop)L.Gain=PubScale.GetValueOnGameThread()*(L.bFascia?(Evening?.09f:.132f):L.bSconce?(Evening?.576f:.292f)*Wall.GetValueOnGameThread()*.62f:Evening?.095f:.106f);
            if(L.bCanopy)L.Gain*=ArcadeScale.GetValueOnGameThread()*(Evening?4.54f:3.41f);
            if(L.bArcade)L.Gain*=ArcadeScale.GetValueOnGameThread()*(Evening?2.19f:2.88f);
            if(L.bLibrary)L.Gain*=Evening?.177f:2.f;
            if(L.bDisplay)L.Gain*=DisplayScale.GetValueOnGameThread()*(Evening?3.614f:2.08f);
            // The shallow Embankment cases have paired tracks with rear-facing cones.
            // Keep the lift in day shade but protect the white shelving after dusk.
            if(L.bDeepCase&&Evening)L.Gain*=.388f;
            if(L.bCrown)L.Gain*=CrownScale.GetValueOnGameThread()*(Evening?8.16f:2.61f);
            if(L.bStreet)L.Gain=StreetScale.GetValueOnGameThread()*(Evening?2.52f:1.14f);
            if(L.bBridge)L.Gain=FacadeScale.GetValueOnGameThread()*(Evening?.372f:.193f);
            if(L.bWash)L.Gain=FacadeScale.GetValueOnGameThread()*(Evening?(L.bClock?.412f:L.bPalace?.53f:.382f):.173f);
            L.Target=L.bShow?(Evening?9.6f:15.31f):Watt*L.Gain;
            L.Start=float(Elapsed);
            Lamp->SetIntensity(.025f*L.Target);
            Lamp->SetLightColor(L.bPalace?L.Colour*FLinearColor(1,1.08f,1.01f):L.Colour,false);
            const float Dimension=L.Type==1?.66f*FMath::Max(L.Width,L.Height):0.f;
            const float RadiusScale=L.bStreet?158.f:L.bWash?197.f:L.bSconce?98.f:L.bShop?64.f:110.f;
            Lamp->SetAttenuationRadius(L.bConcourse?(L.bEvening?816.f:509.f):L.bShow?108.f:FMath::Clamp(Dimension+FMath::Sqrt(FMath::Max(0.f,Watt))*RadiusScale,303.f,L.Type==1?7600.f:2200.f));
            Lamp->SetCastShadows(L.bFascia&&L.Type==1&&Extra);
            if(L.bPool94)
            {
                L.Target=FMath::Lerp(L.Power,L.Width,Day.Evening)*Bulbs.GetValueOnGameThread();
                Lamp->SetIntensity(.025f*L.Target);
                Lamp->SetAttenuationRadius(L.Radius);
                Lamp->SetAffectTranslucentLighting(false);
                Lamp->SetSpecularScale(.41f);
            }
            Lamp->SetVolumetricScatteringIntensity(L.bPool94?0.f:.271f);
            Lamp->SetupAttachment(Owner->GetRootComponent());
            Lamp->SetRelativeTransform(L.Track>=0?L.Mount*Tracks[L.Track]:L.Base);
            Lamp->RegisterComponent();
        }
    }
    for(int Idx:ActiveLights)
    {
        auto& L=Lamps[Idx];
        if(L.bShow&&L.Light.IsValid())
        {
            if(L.Start>=0 || Bells<1.f)
            {
                const float Fade=L.Start<0?1.f:FMath::SmoothStep(0.f,.29f,float(Elapsed)-L.Start);
                L.Light->SetIntensity(L.Target*Fade*Bells);
                if(Fade>=1.f && Bells>=1.f)L.Start=-1;
            }
        }
        else if(L.Light.IsValid()&&L.Start>=0)
        {
            const float Fade=FMath::SmoothStep(0.f,.37f,float(Elapsed)-L.Start);
            L.Light->SetIntensity(L.Target*(.025f+.975f*Fade));
            if(Fade>=1)L.Start=-1;
        }
        if(L.Track>=0&&L.Light.IsValid())L.Light->SetWorldTransform(L.Mount*Tracks[L.Track]);
    }
    if(Settings->Weather>=3&&Settings->Weather<=5&&!Settings->bAuditShadows)StepPools105(Eye);
}
void FThamesLife::UpdateRain()
{
    if(Elapsed<ShowersTime)return;
    ShowersTime=Elapsed+.37;
    for(TActorIterator<AThamesDistrict> It(World);It;++It)
    {
        if(It->Layer==TEXT("Drops") && It->IsHidden()==(Settings->Weather==5))It->SetActorHiddenInGame(Settings->Weather!=5);
        if(Settings->bNoTrees&&It->Layer==TEXT("Foliage")&&!It->IsHidden())It->SetActorHiddenInGame(true);
    }
}
bool FThamesLife::TravellerReady() const
{
    if(bClassic103)return TravellerSkin.IsValid()&&HandProp.IsValid();
    return bResident104||(Rig.Whole.Ready()&&Rig.Hands.Ready());
}
void FThamesLife::ClassicAvatar103(const FVector& Feet,float Yaw,float Speed,float Delta,bool bVisible)
{
    if(!Host.IsValid()||!bReady)return;
    bTravellerShown=false;
    const bool bHand=TravellerLook==ETravellerLook::FirstPerson;
    if(!bVisible||bHands102||bHand||!TravellerSkin.IsValid())
    {
        Rig.Hide();
        if(FaceBounce.IsValid()&&FaceBounce->IsVisible())FaceBounce->SetVisibility(false);
        if(!bVisible||!bHand||!HandProp.IsValid())
        {
            if(Avatar.IsValid()&&Avatar->IsVisible())Avatar->SetVisibility(false);
            return;
        }
        if(!Avatar.IsValid())
        {
            auto* Prop=NewObject<UStaticMeshComponent>(Host.Get(),NAME_None,RF_Transient);
            Prop->SetMobility(EComponentMobility::Movable);Prop->SetStaticMesh(HandProp.Get());
            Prop->SetCanEverAffectNavigation(false);Prop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Prop->SetGenerateOverlapEvents(false);Prop->SetCastShadow(false);Prop->SetBoundsScale(1.3f);
            Prop->SetupAttachment(Host->GetRootComponent());Prop->RegisterComponent();Avatar=Prop;
        }
        Avatar->SetWorldLocationAndRotation(Feet,FRotator(0,Yaw-90.,0));
        Avatar->SetVisibility(true);bTravellerShown=true;
        return;
    }
    if(Avatar.IsValid()&&Avatar->IsVisible())Avatar->SetVisibility(false);
    if(!Rig.Body.IsValid())
    {
        auto* Person=NewObject<UPoseableMeshComponent>(Host.Get(),NAME_None,RF_Transient);
        Person->SetMobility(EComponentMobility::Movable);
        Person->SetCanEverAffectNavigation(false);Person->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Person->SetGenerateOverlapEvents(false);Person->SetCastShadow(true);
        Person->SetSkinnedAssetAndUpdate(TravellerSkin.Get());
        Person->SetLightingChannels(true,false,true);
        Person->SetRelativeScale3D(FVector(.961,.965,1.));
        Person->SetVisibility(false);
        Person->SetupAttachment(Host->GetRootComponent());Person->RegisterComponent();
        Person->SetComponentTickEnabled(false);
        Rig.Body=Person;
        Worn96=INDEX_NONE;
        auto* Bounce=NewObject<UPointLightComponent>(Host.Get(),NAME_None,RF_Transient);
        Bounce->SetMobility(EComponentMobility::Movable);
        Bounce->SetupAttachment(Person,FName(TEXT("Head")));
        Bounce->SetRelativeLocation(FVector(-17.,34.,18.));
        Bounce->SetLightingChannels(false,false,true);
        Bounce->SetCastShadows(false);
        Bounce->SetIntensityUnits(ELightUnits::Candelas);
        Bounce->SetLightColor(FLinearColor(1.f,.944f,.874f),false);
        Bounce->SetIntensity(.013f);
        Bounce->SetAttenuationRadius(60.f);
        Bounce->SetSourceRadius(8.f);
        Bounce->SetVolumetricScatteringIntensity(0.f);
        Bounce->RegisterComponent();
        FaceBounce=Bounce;
    }
    if(Worn96!=Settings->Coat96){
        const int Choice99=FMath::Clamp(Settings->Coat96,0,6);
        USkeletalMesh* Outfit99=Choice99==0?TravellerSkin.Get():Looks99[Choice99-1].Get();
        if(Outfit99){
            if(Rig.Body->GetSkinnedAsset()!=Outfit99){
                Rig.Body->SetSkinnedAssetAndUpdate(Outfit99);
                Rig.Body->EmptyOverrideMaterials();
                Rig.bWasVisible=false;
            }

            Worn96=Choice99;
            THAMES_EVENT96(Display,TEXT("R99 worn=%d mesh=%s joints=%d"),Choice99,*Outfit99->GetName(),Rig.Body->BoneSpaceTransforms.Num());
        }
    }
    bTravellerShown=Rig.Classic103(Feet,Yaw,Speed,Delta,FloatPose,LandPose,TravellerLook==ETravellerLook::Umbrella);
    if(auto* Bounce=FaceBounce.Get())
    {
        if(Bounce->IsVisible()!=bTravellerShown)Bounce->SetVisibility(bTravellerShown);
        Bounce->SetIntensity(bMirror96?(Settings->Weather==5?.016f:.052f):(Settings->Weather==5?.00175f:Settings->Weather==4?.005f:.013f));
    }
}
void FThamesLife::AnimateAvatar(const FVector& Feet,float Yaw,float Speed,float Delta,bool bVisible)
{
    if(!Host.IsValid()||!bReady||!Settings)return;
    bTravellerShown=false;
    if(bClassic103){ClassicAvatar103(Feet,Yaw,Speed,Delta,bVisible);return;}
    const auto& Look=Settings->Profile102.Person;
    const auto Ready=Rig.Whole.Fit(Host.Get(),Look);
    const auto HandsReady=Rig.Hands.Fit(Host.Get(),Look,true);
    if(!Ready||!HandsReady||!bVisible){
        Rig.Hide();if(FaceBounce.IsValid())FaceBounce->SetVisibility(false);return;
    }
    const bool Near=bHands102;
    Worn96=Look[ThamesAtelier102::Wardrobe];
    if(!FaceBounce.IsValid()){
        auto* Person=Rig.Whole.Leader();
        auto* Bounce=NewObject<UPointLightComponent>(Host.Get(),NAME_None,RF_Transient);
        Bounce->SetMobility(EComponentMobility::Movable);
        Bounce->SetupAttachment(Person,FName(TEXT("Head")));
        Bounce->SetRelativeLocation(FVector(-17.,34.,18.));
        Bounce->SetLightingChannels(false,false,true);
        Bounce->SetCastShadows(false);
        Bounce->SetIntensityUnits(ELightUnits::Candelas);
        Bounce->SetLightColor(FLinearColor(1.f,.944f,.874f),false);
        Bounce->SetIntensity(.013f);
        Bounce->SetAttenuationRadius(60.f);
        Bounce->SetSourceRadius(8.f);
        Bounce->SetVolumetricScatteringIntensity(0.f);
        Bounce->RegisterComponent();
        FaceBounce=Bounce;
    }
    if(Near)Rig.Whole.Show(false);else Rig.Hands.Show(false);
    auto& Model=Near?Rig.Hands:Rig.Whole;
    bTravellerShown=Rig.Present(Model,Feet,Yaw,Speed,Delta,FloatPose,LandPose,Rain102);
    if(ThamesEvents96::Active()&&bTravellerShown&&Rig.LoggedKey!=Model.MeshKey){
        Rig.LoggedKey=Model.MeshKey;
        THAMES_EVENT96(Display,TEXT("C102 live key=%08X mesh=%s joints=%d eye=%d tri=%d sex=%d"),Model.Last.Key(),*Model.Current[0],Model.Leader()->GetNumBones(),int(Near),Model.Triangles(),int(Look.Female()));
    }
    if(auto* Bounce=FaceBounce.Get())
    {
        if(Bounce->IsVisible()!=(!Near&&bTravellerShown))Bounce->SetVisibility(!Near&&bTravellerShown);
        Bounce->SetIntensity(bMirror96?(Settings->Weather==5?.016f:.052f):(Settings->Weather==5?.00175f:Settings->Weather==4?.005f:.013f));
    }
}
void FThamesLife::Update(double Delta,const FVector& Camera)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_Life);
    if(!Host.IsValid()||!bReady)return;
    SetWeather();
    FirstLight(Camera);
    if(!ClosedRoad96&&!bArchitectureOnly)Passersby(float(Delta),Camera);
    if(MPC.IsValid())
    {
        auto& D=ThamesAtmos::Conditions[Settings->Weather-1];
        FLinearColor State(float(Seconds),float(Settings->Weather),D.Dry,D.Windows);
        const FLinearColor Gait(0,0,0,0);
        // Ground water has its own time response. This is intentionally independent
        // from the fast sky switch so puddles survive until the pavement drains.
        const bool bShowers=Settings->Weather==5;
        constexpr float Storage[6]={.764f,.287f,.157f,.463f,1.f,0.f};
        const float Target=Storage[FMath::Clamp(Settings->Weather,1,6)-1];
        const float Step=bFrozen?0.f:FMath::Clamp(float(Delta),0.f,.24f);
        if(PooledWater<0.f || bReplay)
        {
            PooledWater=Target;
            DropActivity=bShowers?1.f:0.f;
        }
        else
        {
            const float Time=Target>PooledWater?(bShowers?4.12f:5.97f):19.7f;
            PooledWater=FMath::Lerp(PooledWater,Target,1.f-FMath::Exp(-Step/Time));
            DropActivity=FMath::FInterpConstantTo(DropActivity,bShowers?1.f:0.f,Step,1.6f);
        }
        MPC->SetVectorParameterValue(TEXT("Ponding"),FLinearColor(PooledWater,DropActivity,0.f,0.f));
        if(PreviousState.G==0)PreviousState=State;
        MPC->SetVectorParameterValue(TEXT("PreviousState"),PreviousState);
        MPC->SetVectorParameterValue(TEXT("State"),State);
        MPC->SetVectorParameterValue(TEXT("PreviousLocomotion"),PreviousGait);
        MPC->SetVectorParameterValue(TEXT("Locomotion"),Gait);
        PreviousState=State;PreviousGait=Gait;
    }
    RefreshRiverMirror(Camera);
    RefreshShopReflection(Camera,Delta);
    const auto Tube104=Metro104.Pin();
    const FVector Centre104=Tube104&&Tube104->Ready&&Tube104->Active()&&Tube104->Below?Tube104->Eye:(bVisitor?Visitor:Camera);
    if(Junctions105)Junctions105->Tick(*this,Camera);
    StepPopulation(Centre104,float(Delta));
    if(Junctions105&&Junctions105->bAudit&&Seconds>=Junctions105->Audit){
        Junctions105->Audit=Seconds+.29;
        Junctions105->Report(*this);
    }
    StepLights(Camera);
    UpdateRain();
}
void FThamesLife::Close()
{
    if(SkyRequest){SkyRequest->CancelHandle();SkyRequest.Reset();}
    for(auto& G:Companies)
    {
        if(G.Group.IsValid())G.Group->DestroyComponent();
        if(G.Ticket){G.Ticket->ReleaseHandle();G.Ticket.Reset();}
    }
    ResetPools105();
    for(auto& L:Lamps)if(L.Light.IsValid())L.Light->DestroyComponent();
    if(RiverMirror.IsValid()){RiverMirror->DestroyComponent();RiverMirror.Reset();}
    if(PlateView.IsValid()){PlateView->DestroyComponent();PlateView.Reset();}
    if(MPC.IsValid())MPC->SetVectorParameterValue(TEXT("PaneAxis"),FLinearColor(0,0,0,0));
    UE_LOG(LogTemp,Display,TEXT("THAMES_GLAZING projected=%d"),NumCaptures);
    Displays.Reset();PlateTarget.Reset();
    if(FaceBounce.IsValid())FaceBounce->DestroyComponent();
    if(Avatar.IsValid())Avatar->DestroyComponent();
    if(bClassic103&&Rig.Body.IsValid())Rig.Body->DestroyComponent();
    Rig.Release();
    Rig.Bike.Hide(true);
    Rig=FThamesRig{};

    WardrobeTicket.Reset();
    bReady=false;
    if(bCheckMotion)UE_LOG(LogTemp,Display,TEXT("THAMES_MOTION samples=%lld largest_step_cm=%.2f track=%d time=%.3f"),SamplesChecked,MaximumMove,MaximumId,Seconds);
    if(bTrafficDebug)UE_LOG(LogTemp,Display,TEXT("THAMES_PRIORITY yields=%d following=%d contacts=%d failed=%d min_cm=%.1f headway_cm=%.1f stationary_s=%.3f"),YieldCount,FollowingEvents,VehicleBlocks,InsideVehicle,NearestCar,MinimumSpacing,StoppedTime);
    if(TrafficSamples>0)
        UE_LOG(LogTemp,Display,TEXT("THAMES_SERVICE samples=%d mean_drivers=%.1f mean_enabled_drivers=%.1f mean_walkers=%.1f distant_changes=%d"),
            TrafficSamples,GreenCarSum/TrafficSamples,ActiveCarSum/TrafficSamples,ActiveFootSum/TrafficSamples,TrafficSwitches);
    Drivers.Reset();DriverByRoot.Reset();Crossers.Reset();
    WalkLanes.Empty();Walkers.Empty();WalkGrid.Empty();NearbyLanes.Empty();Footfalls.Empty();
    bResident104=false;
    Habitat104.Reset();
    if(Junctions105){Junctions105->Close();Junctions105.Reset();}
    if(Quarter104){Quarter104->Close();Quarter104.Reset();}
    CloseStreet95();
    Companies.Reset();Lamps.Reset();Keys.Empty();Clips.Reset();Tracks.Reset();Deflection.Reset();
}

namespace ThamesDisplay
{
static TAutoConsoleVariable<int32> Capture(TEXT("th.ShopMirror"),-1,TEXT("Plate-glass reflection. -1 follows preset, 0 no capture, 1 enabled, 2 continuous."));
static TAutoConsoleVariable<float> Reflectance(TEXT("th.ShopReflectance"),1.f,TEXT("Linear energy of the reflected street."));
static TAutoConsoleVariable<float> Refresh(TEXT("th.ShopFrequency"),24.f,TEXT("Maximum refresh rate of the reflected scene."));
static TAutoConsoleVariable<float> Range(TEXT("th.ShopDistance"),16.f,TEXT("Capture distance for public-facing plate glass, metres."));
}
void FThamesLife::RefreshShopReflection(const FVector& Camera,double Delta)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_Windows);
    if(!MPC.IsValid()||!PlateTarget.IsValid()||!Displays.Num())return;
    const int32 Mode=ThamesDisplay::Capture.GetValueOnGameThread();
    const bool bUse=Mode>0||(Mode<0 && Settings->Quality==1);
    const double MaxRange=100.*FMath::Clamp(ThamesDisplay::Range.GetValueOnGameThread(),2.f,45.f);
    const double Max2=MaxRange*MaxRange;
    // Preserve adjacent panels, changing plane only when the visitor turns
    // the corner or a substantially better candidate enters the field.
    if(bUse && (NextPane<=Elapsed||FVector::DistSquared(Camera,LastPaneEye)>250.*250.))
    {
        int32 Best=INDEX_NONE;
        double Cheapest=1.e18;
        APlayerController* Owner=World->GetFirstPlayerController();
        const FVector Look=(Owner&&Owner->PlayerCameraManager)?Owner->PlayerCameraManager->GetCameraRotation().Vector():FVector::ZeroVector;
        for(int32 J=0;J<Displays.Num();++J)
        {
            const auto& V=Displays[J];
            FVector R=Camera-V.Where;
            if(FMath::Abs(R.Z)>780.||R.SizeSquared2D()>Max2+FMath::Square(double(V.HalfWidth))+2.*MaxRange*V.HalfWidth)continue;
            double A=R|V.Normal;
            if(A<12.||A>MaxRange)continue;
            const FVector Cross(-V.Normal.Y,V.Normal.X,0.);
            const double U=R|Cross;
            double L=FMath::Max(0.,FMath::Abs(U)-V.HalfWidth);
            const double Cost=A*A+L*L+R.Z*R.Z;
            if(Cost>Max2)continue;
            const double Forward=-(Look|V.Normal);
            if(Forward<-.074&&L<32.)continue;
            FVector Sight=V.Where+Cross*FMath::Clamp(U,-double(V.HalfWidth),double(V.HalfWidth))-Camera;
            if(L>39.&&(Look|Sight.GetSafeNormal())<.03)continue;
            const double Score=Cost*(1.39-FMath::Clamp(Forward,-.2,1.)*.58)*(J==Reflecting?.737:1.);
            if(Score<Cheapest){Best=J;Cheapest=Score;}
        }
        NextPane=Elapsed+.078;
        if(Reflecting!=Best)
        {
            if(Best!=INDEX_NONE)
            {
                if(Reflecting<0||(Displays[Best].Normal|Displays[Reflecting].Normal)<.977)GlassMix=0;
                Reflecting=Best;
                NextView=-1.;
            }
            else
            {
                Reflecting=INDEX_NONE;
                GlassMix=0;
                MPC->SetVectorParameterValue(TEXT("PaneAxis"),FLinearColor(0,0,0,0));
            }
        }
    }
    if(!bUse||Reflecting==INDEX_NONE)
    {
        if(!bUse&&GlassMix>0){MPC->SetVectorParameterValue(TEXT("PaneAxis"),FLinearColor(0,0,0,0));GlassMix=0;}
        // Manual capture never retains a view history while away.
        return;
    }
    auto& P=Displays[Reflecting];
    const FVector N=P.Normal;
    const double Offset=(Camera-P.Where)|N;
    if(Offset<3.)return;
    auto* M=PlateView.Get();
    if(!M)
    {
        M=NewObject<USceneCaptureComponent2D>(Host.Get(),NAME_None,RF_Transient);
        M->SetMobility(EComponentMobility::Movable);
        M->bCaptureEveryFrame=false;
        M->bCaptureOnMovement=false;
        M->bAlwaysPersistRenderingState=false;
        M->SetCanEverAffectNavigation(false);
        M->MaxViewDistanceOverride=98500.f;
        M->CaptureSource=SCS_SceneColorHDRNoAlpha;
        M->bEnableClipPlane=true;
        M->TextureTarget=PlateTarget.Get();
        M->FOVAngle=137.2f;
        M->ShowFlags.SetMotionBlur(false);
        M->ShowFlags.SetTranslucency(false);
        M->ShowFlags.SetTemporalAA(false);
        M->ShowFlags.SetScreenSpaceReflections(false);
        M->ShowFlags.SetAmbientOcclusion(false);
        M->ShowFlags.SetDynamicShadows(false);
        M->ShowFlags.SetContactShadows(false);
        M->ShowFlags.SetVolumetricFog(false);
        M->ShowFlags.SetDepthOfField(false);
        M->ShowFlags.SetBloom(false);
        M->ShowFlags.SetPostProcessing(false);
        M->RegisterComponentWithWorld(World);
        PlateView=M;
    }
    const double RangeWeight=1.-FMath::SmoothStep(MaxRange*.70,MaxRange,Offset);
    GlassMix=FMath::Min(1.f,GlassMix+float(Delta*6.1));
    const float Weight=float(RangeWeight)*GlassMix*ThamesDisplay::Reflectance.GetValueOnGameThread();
    MPC->SetVectorParameterValue(TEXT("PaneAxis"),FLinearColor(float(N.X),float(N.Y),.5f/FMath::Tan(FMath::DegreesToRadians(M->FOVAngle*.5f)),Weight));
    MPC->SetVectorParameterValue(TEXT("PanePoint"),FLinearColor(float(P.Where.X*.01),float(P.Where.Y*.01),float(P.Where.Z*.01),P.HalfWidth*.01f));
    if(NextView>Elapsed&&Mode<2&&FVector::DistSquared(LastPaneEye,Camera)<FMath::Square(24.))return;
    LastPaneEye=Camera;
    const FVector VirtualEye=Camera-2.*Offset*N;
    M->SetWorldLocationAndRotation(VirtualEye,N.Rotation());
    M->ClipPlaneBase=P.Where+N*34.;
    M->ClipPlaneNormal=N;
    M->CaptureScene();
    ++NumCaptures;
    if(NumCaptures==1)
    {
        UE_LOG(LogTemp,Display,TEXT("THAMES_PLATE live=1 pane=%d size=%dx%d mode=%d"),P.Id,M->TextureTarget->SizeX,M->TextureTarget->SizeY,Mode);
    }
    NextView=Elapsed+1./FMath::Clamp(ThamesDisplay::Refresh.GetValueOnGameThread(),6.f,240.f);
}
