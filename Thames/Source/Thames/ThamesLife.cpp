#include "ThamesLife.h"
#include "ThamesWalkLists.inl"
#include "ThamesDistrict.h"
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
#include "Misc/Crc.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Async/Async.h"

namespace ThamesAtmos
{
struct FSky
{
    float Power,Elevation,Azimuth,Angle,Density,Lights,EV,Windows,Evening,Dry;
    FLinearColor Sun,Air;
};
static const FSky Conditions[]={
    {.237f,16,-123,23,.000508f,.183f,.094f,.321f,.052f,.061f,{1,.936f,.847f},{.385f,.453f,.53f}},
    {.381f,10,91,11,.00216f,.108f,.11f,.21f,.034f,.277f,{1,.887f,.766f},{.521f,.472f,.423f}},
    {2.01f,9,-107,2.15f,.000667f,.34f,-.109f,.551f,.146f,.329f,{1,.582f,.277f},{.63f,.338f,.162f}},
    {.078f,6,-92,29,.000721f,.689f,.071f,.81f,.684f,.132f,{.594f,.702f,1},{.103f,.184f,.344f}},
    {0,7,0,27,.000788f,.847f,1.122f,1.106f,.942f,0,{.32f,.44f,1},{.007f,.013f,.034f}},
    {.108f,39,171,1.39f,.000279f,.04f,-.19f,.081f,.002f,.965f,{1,.98f,.932f},{.618f,.741f,.863f}}
};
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
    if(Host->Clock)MPC=World->GetParameterCollectionInstance(Host->Clock);
    TMap<FString,TSoftObjectPtr<UStaticMesh>> Assets;
    for(auto& Mesh:Host->Movables)Assets.Add(Mesh.ToSoftObjectPath().GetAssetName(),Mesh);
    using FS=FThamesSurvey;
    const bool bJsonLights=FParse::Param(FCommandLine::Get(),TEXT("THJsonLights"));
    auto LightingRead=Async(EAsyncExecution::ThreadPool, [bJsonLights] { return FThamesLighting::Load(bJsonLights); });
    const auto Life=FS::Read(TEXT("Population.json"));
    if(!Life)return false;
    NumFrames=Life->GetIntegerField(TEXT("frames"));TickRate=24.f/Life->GetNumberField(TEXT("stride"));
    if(NumFrames<=0)return false;
    const TCHAR* Args=FCommandLine::Get();
    bReplay=!Life->HasField(TEXT("streamCount"))||FParse::Param(Args,TEXT("THReplay"))||!IFileManager::Get().FileExists(*FS::Asset(TEXT("Circulation.bin")));
    bCheckMotion=FParse::Param(Args,TEXT("THMotionQA"));
    if(!bReplay)
    {
        if(!OpenClips(Life->GetIntegerField(TEXT("streamCount")))||!OpenDrivers())return false;
    }
    else
    {
        if(!FFileHelper::LoadFileToArray(Keys,*FS::Asset(TEXT("Life.bytes")))||!Keys.Num()||Keys.Num()%(NumFrames*sizeof(float)*10)!=0)return false;
        Tracks.SetNum(Keys.Num()/(NumFrames*sizeof(float)*10));
    }
    FParse::Value(Args,TEXT("THTime="),Seconds);
    Seconds=FMath::Max(0.,Seconds);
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
        if(CourseLength<1000.||Channel.Num()<4||!LaunchTracks.Contains(44))return false;
        LaunchOrigin=FTransform(Channel[0].Head.Rotation(),Channel[0].Pos);
        Launch=LaunchOrigin;bAlongside=true;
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
            Entry->TryGetStringField(TEXT("verified"),Unit.Verified);
            if(Unit.Width<78.||Unit.Height<198.)return false;
        }
        UE_LOG(LogTemp,Display,TEXT("THAMES_PREMISES %d"),Shops.Num());
    }
    // The original winter-coat scan still has its original stride in the pose atlas.
    AvatarMesh=Assets.FindRef(TEXT("M_6d95dcc1250d349681cdeb"));
    if(AvatarMesh.IsNull())AvatarMesh=Assets.FindRef(Life->GetStringField(TEXT("avatar")));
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
        if(I.Track>=0&&!(I.Track==44&&I.PassengerSeed!=0))RestPoses.Add(I.Track,I.At);
        if(!bReplay&&I.bOffstage&&Clips.IsValidIndex(I.Track)&&Clips[I.Track].Kind==2)
            Crossers.Remove(Clips[I.Track].Parent);
    }
    Grips.Reset();
    if(Life->HasField(TEXT("umbrellaGrips")))
        for(const auto& Field:Life->GetObjectField(TEXT("umbrellaGrips"))->Values)
            Grips.Add(FCString::Atoi(*Field.Key),FS::V(Field.Value->AsArray()));
    if(LondonBank::WalkerLanes>0 && Life->HasField(TEXT("streetPopulation")) && !FParse::Param(Args,TEXT("THNoPavements")) &&
       !OpenPavements(Life->GetIntegerField(TEXT("streetPopulation"))))
    {
        UE_LOG(LogTemp,Error,TEXT("THAMES: pedestrian path catalogue is stale or malformed"));return false;
    }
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
    const double WaitStart=FPlatformTime::Seconds();
    auto Lighting=LightingRead.Consume();
    if(!Lighting)return false;
    const double WaitMs=(FPlatformTime::Seconds()-WaitStart)*1000.;
    Displays=MoveTemp(Lighting->Displays);
    if(Lighting->bHasDisplays)
    {
        PlateTarget=LoadObject<UTextureRenderTarget2D>(nullptr,TEXT("/Game/Thames/Surfaces/RT_ShopWindow.RT_ShopWindow"));
        UE_LOG(LogTemp,Display,TEXT("THAMES_GLAZING panels=%d renderTarget=%d"),Displays.Num(),int32(PlateTarget.IsValid()));
    }
    Lamps.Reserve(Lamps.Num()+Lighting->Fixtures.Num());
    for(auto& Spec:Lighting->Fixtures)
    {
        auto& P=Lamps.AddDefaulted_GetRef();
        static_cast<FThamesLighting::FFixture&>(P)=MoveTemp(Spec);
        // Fixtures are authored in frame-one world space. The runtime clip might
        // already be part-way through its loop, or follow a corrected lane.
        if(const FTransform* Rest=RestPoses.Find(P.Track))P.Mount=P.Base.GetRelativeTransform(*Rest);
        else P.Track=-1;
    }
    UE_LOG(LogTemp,Display,TEXT("THAMES_LIGHT_LOAD source=%s worker_ms=%.3f wait_ms=%.3f fixtures=%d displays=%d"),
        Lighting->bFromCache?TEXT("binary"):TEXT("json"),Lighting->LoadMs,WaitMs,Lighting->Fixtures.Num(),Displays.Num());
    Lighting.Reset();
    bFrozen=FParse::Param(FCommandLine::Get(),TEXT("THStill"));
    FParse::Value(FCommandLine::Get(),TEXT("THTime="),Seconds);
    UE_LOG(LogTemp,Display,TEXT("THAMES_LIFE tracks=%d groups=%d lamps=%d catalogue=%d sky=%d sun=%d MPC=%d"),Tracks.Num(),Companies.Num(),Lamps.Num(),Assets.Num(),Sky.IsValid(),Sun.IsValid(),MPC.IsValid());
    bReady=true;SetWeather(true);
    return true;
}
bool FThamesLife::OpenClips(int32 Expected)
{
    const FString File=FThamesSurvey::Asset(TEXT("Circulation.bin"));
    if(Expected<1||Expected>100000)return false;
    const bool bBuffered=FParse::Param(FCommandLine::Get(),TEXT("THBufferedClips"));
    const bool bVerify=FParse::Param(FCommandLine::Get(),TEXT("THVerifyClips"));
    if(bBuffered&&bVerify)return false;
    // Leave mapped editor assets in their original layout.
#if WITH_EDITOR
    if(!bBuffered&&!bVerify)
    {
        auto Open=FPlatformFileManager::Get().GetPlatformFile().OpenMappedEx2(*File);
        if(Open.HasValue())
        {
            ClipFile=Open.StealValue();
            if(ClipFile->GetFileSize()>=8)ClipView.Reset(ClipFile->MapRegion());
            if(!ClipView)ClipFile.Reset();
        }
    }
#endif
    TUniquePtr<FArchive> Reader;
    TArray<uint8> Header;
    if(!ClipView)
    {
        if(bBuffered)
        {
            if(!FFileHelper::LoadFileToArray(Keys,*File))return false;
        }
        else
        {
            Reader.Reset(IFileManager::Get().CreateFileReader(*File));
            if(!Reader)return false;
            const int32 HeaderBytes=8+Expected*sizeof(FClip);
            if(Reader->TotalSize()<=HeaderBytes||Reader->TotalSize()>MAX_int32)return false;
            Header.SetNumUninitialized(HeaderBytes);
            Reader->Serialize(Header.GetData(),HeaderBytes);
            if(Reader->IsError())return false;
        }
    }
    const int64 Bytes=Reader?Reader->TotalSize():(ClipView?ClipView->GetMappedSize():Keys.Num());
    const uint8* Data=Reader?Header.GetData():ClipData();
    if(Bytes<8||!Data||FMemory::Memcmp(Data,"TCL2",4)!=0)return false;
    int32 Count=0;
    FMemory::Memcpy(&Count,Data+4,4);
    if(Count!=Expected||Count<1||Count>100000)return false;
    static_assert(sizeof(FClip)==20);
    KeyBase=8+Count*sizeof(FClip);
    if(Bytes<=KeyBase||Bytes>MAX_int32)return false;
    Clips.SetNumUninitialized(Count);
    FMemory::Memcpy(Clips.GetData(),Data+8,Count*sizeof(FClip));
    int64 Samples=0;
    for(const FClip& C:Clips)
    {
        if(C.Count<2||C.Offset!=Samples||C.Parent<0||C.Parent>=Count||!FMath::IsFinite(C.Period)||C.Period<1)return false;
        Samples+=C.Count;
    }
    if(Samples*40+KeyBase!=Bytes)return false;
    VerifiedKeys=0;
    ClipBytes=Bytes;
    if(Reader&&(!ReadCurves(*Reader,bVerify)||!Reader->Close()))return false;
    if(bVerify&&VerifiedKeys!=Samples)return false;
    Tracks.SetNum(Count);
    UE_LOG(LogTemp,Display,TEXT("THAMES_CIRCULATION tracks=%d keys=%lld memory=%.2fMiB mapped=%d compact=%d"),Count,Samples,ClipBytes/1048576.,int32(ClipView.IsValid()),int32(!Poses.IsEmpty()));
    return true;
}
bool FThamesLife::ReadCurves(FArchive& Reader,bool bVerify)
{
    TArray<float> Raw,Scratch;
    TMultiMap<uint32,int32> Index;
    Poses.Reserve(Clips.Num());
    Curves.Reserve(Clips.Num()*3);
    for(const FClip& Clip:Clips)
    {
        // The validated total byte count bounds all products below by MAX_int32.
        const int32 N=int32(Clip.Count);
        Raw.SetNumUninitialized(N*10,EAllowShrinking::No);
        Reader.Serialize(Raw.GetData(),Raw.Num()*sizeof(float));
        if(Reader.IsError())return false;
        auto Intern=[&](int32 Offset,int32 Width)->FCurve
        {
            const float* First=Raw.GetData()+Offset;
            const int32 Step=Width*sizeof(float);
            int32 I=1;
            while(I<N&&!FMemory::Memcmp(First,First+I*10,Step))++I;
            const bool Constant=I==N;
            const int32 Size=Constant?Width:N*Width;
            const int32 Stride=Constant?0:Width;
            Scratch.SetNumUninitialized(Size,EAllowShrinking::No);
            for(int32 J=0;J<Size/Width;++J)
                FMemory::Memcpy(Scratch.GetData()+J*Width,First+J*10,Step);
            const int32 Bytes=Size*sizeof(float);
            // A CRC only selects candidates. A collision cannot change a pose.
            const uint32 Hash=FCrc::MemCrc32(Scratch.GetData(),Bytes);
            for(auto It=Index.CreateConstKeyIterator(Hash);It;++It)
            {
                const auto& Block=Curves[It.Value()];
                if(Block.Num()==Size&&!FMemory::Memcmp(Scratch.GetData(),Block.GetData(),Bytes))
                    return {It.Value(),Stride};
            }
            const int32 Slot=Curves.Num();
            Curves.AddDefaulted_GetRef().Append(Scratch);
            Index.Add(Hash,Slot);
            return {Slot,Stride};
        };
        const FPose Pose={Intern(0,3),Intern(3,4),Intern(7,3)};
        Poses.Add(Pose);
        if(bVerify)
        {
            for(int32 I=0;I<N;++I)
            {
                const float* P=Raw.GetData()+I*10;
                if(FMemory::Memcmp(CurveAt(Pose.Position,I),P,3*sizeof(float))||
                   FMemory::Memcmp(CurveAt(Pose.Rotation,I),P+3,4*sizeof(float))||
                   FMemory::Memcmp(CurveAt(Pose.Scale,I),P+7,3*sizeof(float)))return false;
                ++VerifiedKeys;
            }
        }
    }
    ClipBytes=Curves.GetAllocatedSize()+Poses.GetAllocatedSize();
    for(const auto& Block:Curves)ClipBytes+=Block.GetAllocatedSize();
    return Reader.Tell()==Reader.TotalSize();
}
void FThamesLife::SampleTracks()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_Transit);
    if(!NumFrames)return;
    if(!bReplay)
    {
        const float* Data=Poses.IsEmpty()?reinterpret_cast<const float*>(ClipData()+KeyBase):nullptr;
        for(int i=0;i<Clips.Num();++i)
        {
            const auto& Segment=Clips[i];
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
                const float* P;
                const float* Q;
                const float* S;
                if(Data)
                {
                    P=Data+10*(Segment.Offset+Index);
                    Q=P+3;S=P+7;
                }
                else
                {
                    const auto& Pose=Poses[i];
                    P=CurveAt(Pose.Position,Index);
                    Q=CurveAt(Pose.Rotation,Index);
                    S=CurveAt(Pose.Scale,Index);
                }
                return FTransform(FQuat(Q[0],Q[1],Q[2],Q[3]).GetNormalized(),FVector(P[0],P[1],P[2]),FVector(S[0],S[1],S[2]));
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
    const FVector Local=Visitor-P;
    if(Local.SizeSquared2D()>470.*470.||FMath::Abs(Local.Z)>112){Prev=FVector::ZeroVector;return;}
    FVector Side=FVector::CrossProduct(FVector::UpVector,Heading);
    double Along=FVector::DotProduct(Local,Heading);
    double Across=FVector::DotProduct(Local,Side);
    const double Overtake=1.-FMath::SmoothStep(62.,Along<0?191.:286.,FMath::Abs(Along));
    double Clearance=FMath::Clamp(89.-FMath::Abs(Across),0.,85.);
    if(Clearance*Overtake<.01&&Prev.IsNearlyZero(.5)){Prev=FVector::ZeroVector;return;}
    const double Direction=FMath::Abs(Across)<16&&Prev.Size2D()>8?FMath::Sign(FVector::DotProduct(Prev,Side)):Across>0?-1.:1.;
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
        const FVector Wanted=Side*Direction*Clearance*Overtake;
        if(!Test(Wanted,Goal)&&!Test(Wanted*.60,Goal))Test(Wanted*(-1.06),Goal);
    }
    Prev=FMath::VInterpTo(Prev,Goal,Delta,6.4f);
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
    const bool Changed=LastWeather!=W || LastQuality!=Settings->Quality;
    if(!bForce&&!Changed)return;
    const FSky& ConditionsNow=Conditions[W-1];const auto& C=ConditionsNow;
    // The Cycles reference is AgX medium-high contrast. Compensate the different
    // view transform and hemispherical weighting of UE's dynamic sky.
    const bool Night=W==4||W==5;
    const bool Day=W==1;
    const float Offsets[]={-.278f,-.218f,-.188f,-.276f,-.33f,-.212f};
    const float SkyGain[]={.976f,.946f,.953f,.843f,.837f,.963f};
    const float Ambient=Settings->Quality?(Night?1.345f:1.084f):(Night?1.292f:1.017f);
    const float Bias=C.EV+Offsets[W-1]+Exposure.GetValueOnGameThread();
    const float Strength=(Settings->Quality?.67f:.896f)*Occlusion.GetValueOnGameThread();
    if(Host->WeatherSkies.IsValidIndex(W-1))SetSky(Host->WeatherSkies[W-1].LoadSynchronous());
    if(SkyRequest&&RequestedSky==W){SkyRequest->ReleaseHandle();SkyRequest.Reset();}
    if(Sun.IsValid())
    {
        auto* L=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
        Sun->SetActorRotation(FRotator(-C.Elevation,-C.Azimuth,0));
        L->SetLightColor(C.Sun,false);
        L->SetIntensity(C.Power*Direct.GetValueOnGameThread()*(Day?.864f:1.f));
        L->SetLightSourceAngle(FMath::Min(C.Angle,Settings->Quality?20.f:9.f));
        L->SetDynamicShadowDistanceMovableLight(Settings->Quality?31600.f:18700.f);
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
        L->SetVolumetricFog(true);L->SetVolumetricFogDistance(Settings->Quality?21800.f:12600.f);
        L->SetVolumetricFogExtinctionScale(.882f);
    }
    if(Grade.IsValid())
    {
        auto& PP=Grade->Settings;
        PP.bOverride_AutoExposureBias=true;
        BaseExposure=Bias;PP.AutoExposureBias=BaseExposure;
        PP.bOverride_BloomIntensity=true;
        PP.BloomIntensity=W==5?.416f:W==4?.348f:.168f;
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
        PP.ScreenSpaceReflectionQuality=Settings->Quality?99:78;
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
    for(int L:ActiveLights)
    {
        if(Lamps[L].Light.IsValid())Lamps[L].Light->DestroyComponent();
        Lamps[L].Light.Reset();
    }
    bLightIndexValid=false;
    ActiveLights.Reset();LightTime=-1;DistrictTime=-1;
    LastLightArea=-1.f;LastWaterfront=-1.f;
    LastWeather=W;LastQuality=Settings->Quality;
    UpdateDistricts();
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
    if(Settings->bNoLife){WestCars.Reset();return;}
    for(auto& C:Companies)
    {
        C.Selection.Reset();C.Current.Reset();
        C.PavementNearest=DBL_MAX;C.bPavement=false;
    }
    if(!Settings->bIsolatePeople)StepPavements(Eye,Delta);
    StepWestCars(Eye,bFrozen?0.f:Delta);
    StepLocal(bFrozen?0.:double(Delta),Eye);
    // A frame-local queue cannot retain stale UObject pointers after a teleport.
    struct FRequest { FCompany* Company; double DistanceSq; bool bVisible; };
    TArray<FRequest,TInlineAllocator<64>> Requests;
    int32 InFlight=0;
    for(auto& C:Companies)
    {
        if((Settings->bIsolateCars&&C.bVehicle&&!C.bRail)||
           (Settings->bIsolatePeople&&C.bCrowd)||
           (Settings->bIsolateWheel&&C.bEye))continue;
        bool bWanted=C.bPavement;
        double Nearest=C.PavementNearest;
        double PrefetchDistance=Nearest;
        for(int i=0;i<C.Members.Num();i++)
        {
            auto& Item=C.Members[i];
            // Apply the same actor-level gate to the travelling body, riders, glass and wheels.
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
            if(Item.Track==44&&Item.PassengerSeed!=0&&Item.Eye==0)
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
            if(Item.Dial)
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
            if(D<FMath::Square(Range+(C.bVehicle?14500.:6900.)))
            {
                bWanted=true;
                PrefetchDistance=FMath::Min(PrefetchDistance,D);
            }
            if(D>FMath::Square(Range+(Item.bVisible?2160.:0.))){Item.bVisible=false;continue;}
            Item.bVisible=true;
            C.Selection.Add(i);
            C.Current.Add(T);
            Nearest=FMath::Min(D,Nearest);
        }
        if(bWanted)C.Seen=Elapsed;
        if(!bWanted&&Elapsed-C.Seen>6)
        {
            if(auto* Group=C.Group.Get()){Group->DestroyComponent();C.Group.Reset();}
            if(C.Ticket){C.Ticket->CancelHandle();C.Ticket.Reset();}
            C.Last.Reset();C.Previous.Reset();continue;
        }
        if(!C.Group.IsValid()&&!C.Ticket&&!C.Model.IsValid())
        {
            if(bWanted)Requests.Add(FRequest{&C,PrefetchDistance,!C.Selection.IsEmpty()});
        }
        if(C.Ticket&&!C.Ticket->HasLoadCompleted())++InFlight;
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
                    UE_LOG(LogTemp,Warning,TEXT("THAMES Missing streamed mesh %s"),*C.Id);C.Next=Elapsed+300;
                }
                continue;
            }
            TRACE_CPUPROFILER_EVENT_SCOPE(Thames_RegisterGroup);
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
    Requests.Sort([](const FRequest& A,const FRequest& B)
    {
        if(A.bVisible!=B.bVisible)return A.bVisible;
        return A.DistanceSq<B.DistanceSq;
    });
    // Near/visible groups get priority; speculation cannot monopolise the next frame.
    int32 Issued=0;
    for(const FRequest& Request:Requests)
    {
        if(Issued>=12||(!Request.bVisible&&(Issued>=4||InFlight>=12)))break;
        auto& C=*Request.Company;
        C.Ticket=UAssetManager::GetStreamableManager().RequestAsyncLoad(
            C.Model.ToSoftObjectPath(),FStreamableDelegate(),
            Request.bVisible?FStreamableManager::AsyncLoadHighPriority:FStreamableManager::DefaultAsyncLoadPriority);
        ++Issued;++InFlight;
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
        if(Limit<=0)Limit=Settings->Quality?(Evening?138:88):(Evening?81:43);
        // Broad phase only. Preserve authored order and exact distance tests below.
        // A normal fixture reaches at most 30700 * 1.42 + 1470 cm. Keep long-range
        // exceptions and moving fixtures unconditionally, even across teleports.
        constexpr double Margin=6400.;
        if(!bLightIndexValid||FVector::DistSquared(Eye,LightAnchor)>Margin*Margin)
        {
            TRACE_CPUPROFILER_EVENT_SCOPE(Thames_LampBroadPhase);
            LightAnchor=Eye;
            NearbyLamps.Reset();
            const double Reach=30700.*(Settings->Quality?1.42:.90)+1471.+Margin;
            for(int32 Id=0;Id<Lamps.Num();++Id)
            {
                const auto& Fixture=Lamps[Id];
                if(Fixture.Track>=0||Fixture.bPalace||Fixture.bBridge||Fixture.bWash||
                   FVector::DistSquared(Eye,Fixture.Base.GetLocation())<=Reach*Reach)
                    NearbyLamps.Add(Id);
            }
            bLightIndexValid=true;
            UE_LOG(LogTemp,Display,TEXT("THAMES_LIGHT_INDEX candidates=%d total=%d"),NearbyLamps.Num(),Lamps.Num());
        }
        for(int i:NearbyLamps)
        {
            auto& L=Lamps[i];
            if(L.Track>=0&&Tracks[L.Track].GetScale3D().GetAbsMax()<.004)continue;
            FTransform T=L.Track>=0?L.Mount*Tracks[L.Track]:L.Base;
            float D=float(FVector::Distance(Eye,T.GetLocation()));
            float Watt=L.Power*(L.bEvening?Day.Evening:Day.Lights);
            float Range=FMath::Clamp(4600.f+FMath::Sqrt(Watt)*575.f+(L.Type==1?L.Width*.6f:0.f),4650.f,30700.f);
            Range*=Settings->Quality?1.42f:.90f;
            if(L.bWash && Evening)Range=Settings->Quality?83900.f:71900.f;
            if(L.bPalace&&Evening)Range=114000.f;
            if(L.bBridge && Evening)Range=49200.f;
            if(L.bShow){if(Bells<=.001f)continue;Range=3970.f;}
            if(L.bStreet && Evening)Range=Settings->Quality?19000.f:13300.f;
            if(L.Track>=0)Range=FMath::Min(Range,6900.f);
            if(Watt>.054f&&D<Range+(L.Light.IsValid()?1470.f:0.f))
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
            const float Watt=L.Power*(L.bEvening?Day.Evening:Day.Lights)*Bulbs.GetValueOnGameThread();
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
            Lamp->SetAttenuationRadius(L.bShow?108.f:FMath::Clamp(Dimension+FMath::Sqrt(FMath::Max(0.f,Watt))*RadiusScale,303.f,L.Type==1?7600.f:2200.f));
            Lamp->SetCastShadows(L.bFascia&&L.Type==1&&Settings->Quality>0);
            Lamp->SetVolumetricScatteringIntensity(.271f);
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
}
void FThamesLife::UpdateDistricts()
{
    if(Elapsed<DistrictTime)return;
    DistrictTime=Elapsed+.37;
    for(TActorIterator<AThamesDistrict> It(World);It;++It)
    {
        It->SetWalkVegetation(!Settings->Quality&&!Settings->bLegacyVegetation);
        if(It->Layer==TEXT("Drops") && It->IsHidden()==(Settings->Weather==5))It->SetActorHiddenInGame(Settings->Weather!=5);
        if(Settings->bNoTrees&&It->Layer==TEXT("Foliage")&&!It->IsHidden())It->SetActorHiddenInGame(true);
    }
}
void FThamesLife::AnimateAvatar(const FVector& Feet,float Yaw,ThamesBody::EView View)
{
    if(!Host.IsValid()||!bReady||bAvatarFailed)return;
    if(View==ThamesBody::EView::Hidden)
    {
        if(Avatar.IsValid()&&Avatar->IsVisible())Avatar->SetVisibility(false);
        if(FaceBounce.IsValid()&&FaceBounce->IsVisible())FaceBounce->SetVisibility(false);
        return;
    }
    if(!Avatar.IsValid())
    {
        // First person starts on foot by default. Never block its first frame
        // on the player's mesh or the material that owns the pose atlas.
        static const FSoftObjectPath Surface{FString(TEXT("/Game/Thames/Surfaces/M_Avatar.M_Avatar"))};
        if(!AvatarRequest&&!AvatarMesh.IsNull())
        {
            TArray<FSoftObjectPath> Paths{AvatarMesh.ToSoftObjectPath(),Surface};
            AvatarRequest=UAssetManager::GetStreamableManager().RequestAsyncLoad(
                MoveTemp(Paths),FStreamableDelegate(),FStreamableManager::AsyncLoadHighPriority);
        }
        if(AvatarRequest&&!AvatarRequest->HasLoadCompleted())return;
        auto* Model=AvatarMesh.Get();
        auto* Material=Cast<UMaterialInterface>(Surface.ResolveObject());
        if(!Model||!Material)
        {
            UE_LOG(LogTemp,Warning,TEXT("THAMES_AVATAR missing mesh or pose material"));
            AvatarRequest.Reset();bAvatarFailed=true;return;
        }
        auto* Person=NewObject<UStaticMeshComponent>(Host.Get(),NAME_None,RF_Transient);
        Person->SetMobility(EComponentMobility::Movable);Person->SetStaticMesh(Model);
        Person->SetCanEverAffectNavigation(false);Person->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Person->SetGenerateOverlapEvents(false);
        Person->SetMaterial(0,Material);
        Person->SetBoundsScale(1.3f);Person->SetupAttachment(Host->GetRootComponent());Person->RegisterComponent();
        Avatar=Person;
        AvatarRequest.Reset();
    }
    const bool bPortrait=View==ThamesBody::EView::Third;
    if(bPortrait&&!FaceBounce.IsValid())
    {
        // Gentle face-only sky bounce. The other pedestrians use the same scan,
        // so leave its source albedo, pose atlas and the street lighting unmodified.
        Avatar->SetLightingChannels(true,false,true);
        auto* Bounce=NewObject<UPointLightComponent>(Host.Get(),NAME_None,RF_Transient);
        Bounce->SetMobility(EComponentMobility::Movable);
        Bounce->SetupAttachment(Avatar.Get());
        Bounce->SetRelativeLocation(FVector(-17.,38.,179.));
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
    if(!Avatar->IsVisible())Avatar->SetVisibility(true);
    if(auto* Bounce=FaceBounce.Get())
    {
        if(Bounce->IsVisible()!=bPortrait)Bounce->SetVisibility(bPortrait);
        if(bPortrait)Bounce->SetIntensity(Settings->Weather==5?.00175f:Settings->Weather==4?.005f:.013f);
    }
    // Keep the feet on the mesh origin. Blend into the held stride in flight,
    // then absorb the last centimetres of motion as the legs take the weight.
    Avatar->SetRelativeScale3D(FVector(.961,.965,1.-.032*FloatPose-.042*LandPose));
    Avatar->SetWorldLocationAndRotation(Feet+FVector(0,0,PlayerGait.LiftCm()),FRotator(0,Yaw-90.f,-3.1f*FloatPose-2.6f*LandPose));
}
void FThamesLife::Update(double Delta,const FVector& Camera)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_Life);
    if(!Host.IsValid()||!bReady)return;
    SetWeather();
    FirstLight(Camera);
    Passersby(float(Delta),Camera);
    if(MPC.IsValid())
    {
        auto& D=ThamesAtmos::Conditions[Settings->Weather-1];
        FLinearColor State(float(Seconds),float(Settings->Weather),D.Dry,D.Windows);
        FLinearColor Locomotion(float(PlayerGait.Phase),PlayerGait.PoseWeight(),PlayerGait.Slide,PlayerGait.Grade);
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
        MPC->SetVectorParameterValue(TEXT("Locomotion"),Locomotion);
        PreviousState=State;PreviousGait=Locomotion;
    }
    RefreshRiverMirror(Camera);
    RefreshShopReflection(Camera,Delta);
    StepPopulation(Camera,float(Delta));
    StepLights(Camera);
    UpdateDistricts();
}
void FThamesLife::Close()
{
    if(AvatarRequest){AvatarRequest->CancelHandle();AvatarRequest.Reset();}
    if(SkyRequest){SkyRequest->CancelHandle();SkyRequest.Reset();}
    for(auto& G:Companies)
    {
        if(G.Group.IsValid())G.Group->DestroyComponent();
        if(G.Ticket){G.Ticket->CancelHandle();G.Ticket.Reset();}
    }
    for(auto& L:Lamps)if(L.Light.IsValid())L.Light->DestroyComponent();
    if(RiverMirror.IsValid()){RiverMirror->DestroyComponent();RiverMirror.Reset();}
    if(PlateView.IsValid()){PlateView->DestroyComponent();PlateView.Reset();}
    if(MPC.IsValid())MPC->SetVectorParameterValue(TEXT("PaneAxis"),FLinearColor(0,0,0,0));
    UE_LOG(LogTemp,Display,TEXT("THAMES_GLAZING projected=%d"),NumCaptures);
    Displays.Reset();PlateTarget.Reset();
    if(FaceBounce.IsValid())FaceBounce->DestroyComponent();
    if(Avatar.IsValid())Avatar->DestroyComponent();
    bReady=false;
    if(bCheckMotion)UE_LOG(LogTemp,Display,TEXT("THAMES_MOTION samples=%lld largest_step_cm=%.2f track=%d time=%.3f"),SamplesChecked,MaximumMove,MaximumId,Seconds);
    if(bTrafficDebug)UE_LOG(LogTemp,Display,TEXT("THAMES_PRIORITY yields=%d following=%d contacts=%d failed=%d min_cm=%.1f headway_cm=%.1f stationary_s=%.3f"),YieldCount,FollowingEvents,VehicleBlocks,InsideVehicle,NearestCar,MinimumSpacing,StoppedTime);
    if(TrafficSamples>0)
        UE_LOG(LogTemp,Display,TEXT("THAMES_SERVICE samples=%d mean_drivers=%.1f mean_enabled_drivers=%.1f mean_walkers=%.1f distant_changes=%d"),
            TrafficSamples,GreenCarSum/TrafficSamples,ActiveCarSum/TrafficSamples,ActiveFootSum/TrafficSamples,TrafficSwitches);
    Drivers.Reset();DriverByRoot.Reset();Crossers.Reset();
    WestRoads.Empty();WestCars.Empty();WestFirstLane=MAX_int32;WestFirstCompany=INDEX_NONE;
    WalkLanes.Empty();Walkers.Empty();WalkGrid.Empty();NearbyLanes.Empty();Footfalls.Empty();
    ClipView.Reset();ClipFile.Reset();
    Curves.Empty();Poses.Empty();ClipBytes=VerifiedKeys=0;
    NearbyLamps.Empty();Displays.Empty();bLightIndexValid=false;
    ActiveLights.Empty();Companies.Empty();Lamps.Empty();Keys.Empty();Clips.Reset();Tracks.Reset();Deflection.Reset();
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
