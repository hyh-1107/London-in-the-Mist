#include "ForgeIO.h"
#include "Misc/ScopeExit.h"
#include "Misc/CommandLine.h"
#include "HAL/UnrealMemory.h"
#include "ThamesDistrict.h"
#include "ThamesBlockBuilder.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionConverter.h"
#include "WorldPartition/WorldPartitionRuntimeSpatialHash.h"
#include "WorldPartition/HLOD/HLODLayer.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextureCube.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "Materials/Material.h"
#include "Materials/MaterialParameterCollection.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "PhysicsEngine/BodySetup.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "AssetCompilingManager.h"
#include "UObject/UnrealType.h"

namespace Survey
{
static FString MeshPath(const FString& Key)
{
    return FString(TEXT("/Game/Thames/Mesh/"))+Key.Mid(2,2)+TEXT("/")+Key;
}
static UHLODLayer* ProxyLayer(bool bPermanent)
{
    const FString Prefix=TEXT("/Game/Thames/World/");
    UHLODLayer* Layer=Create<UHLODLayer>(Prefix+(bPermanent?TEXT("HL_Landmarks"):TEXT("HL_Neighbourhoods")));
    Layer->PreEditChange(nullptr);
    Layer->SetIsSpatiallyLoaded(!bPermanent);
    Layer->SetLayerType(EHLODLayerType::Custom);
    Layer->SetParentLayer(nullptr);
    auto* ClassProperty=FindFProperty<FClassProperty>(UHLODLayer::StaticClass(),TEXT("HLODBuilderClass"));
    ClassProperty->SetObjectPropertyValue_InContainer(Layer,UThamesBlockBuilder::StaticClass());
    FindFProperty<FIntProperty>(UHLODLayer::StaticClass(),TEXT("CellSize"))->SetPropertyValue_InContainer(Layer,25600);
    FindFProperty<FDoubleProperty>(UHLODLayer::StaticClass(),TEXT("LoadingRange"))->SetPropertyValue_InContainer(Layer,90600.);
    FPropertyChangedEvent E(ClassProperty,EPropertyChangeType::ValueSet);
    static_cast<UObject*>(Layer)->PostEditChangeProperty(E);
    if(!Layer->GetHLODBuilderSettings() || !Save(Layer))return nullptr;
    return Layer;
}
static bool SetupWorld(UWorld* W,UHLODLayer*& Normal,UHLODLayer*& Landmark)
{
    FWorldPartitionConverter::FParameters Params;
    Params.bConvertSubLevels=false;Params.bEnableStreaming=true;
    Params.bEnableLoadingInEditor=true;Params.bUseActorFolders=false;
    Params.RuntimeHashClass=UWorldPartitionRuntimeSpatialHash::StaticClass();
    if(!FWorldPartitionConverter::Convert(W,Params))return false;
    UWorldPartition* WP=W->GetWorldPartition();
    if(!WP)return false;
    WP->SetEnableStreaming(true);
    WP->SetDefaultHLODLayer(nullptr);
    auto* Hash=CastChecked<UWorldPartitionRuntimeSpatialHash>(WP->RuntimeHash);
    FArrayProperty* Field=FindFProperty<FArrayProperty>(Hash->GetClass(),TEXT("Grids"));
    if(!Field)return false;
    auto& Out=*Field->ContainerPtrToValuePtr<TArray<FSpatialHashRuntimeGrid>>(Hash);
    Out.Empty();
    auto Grid=[&](FName Name,int Size,int Radius,int Priority,FLinearColor Tint)
    {
        FSpatialHashRuntimeGrid& G=Out.AddDefaulted_GetRef();
        G.GridName=Name;G.CellSize=Size*100;G.LoadingRange=Radius*100;G.Priority=Priority;G.DebugColor=Tint;
        G.bBlockOnSlowStreaming=false;
    };
    // Keep the facade and its backing block on the same hand-off. A skyline
    // and landmark layer remains beyond the interactive grid, across the river.
    Grid(TEXT("Urban"),128,212,60,FLinearColor(.95,.54,.23));
    Grid(TEXT("Nearby"),64,119,77,FLinearColor(.058,.58,.61));
    Grid(TEXT("Pedestrian"),128,181,100,FLinearColor(.17,.68,.29));
    Grid(TEXT("Landscape"),256,925,16,FLinearColor(.31,.39,.58));
    Grid(TEXT("Avenue"),128,184,40,FLinearColor(.51,.72,.24));
    Normal=ProxyLayer(false);Landmark=ProxyLayer(true);
    return Normal&&Landmark;
}
template<class T> static T* Spawn(UWorld* W,FName Id,const FVector& Location,const FRotator& View=FRotator::ZeroRotator)
{
    FActorSpawnParameters S;S.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    S.Name=Id;S.OverrideLevel=W->PersistentLevel;
    T* A=W->SpawnActor<T>(Location,View,S);
    if(!A)return nullptr;
    A->SetActorLabel(Id.ToString(),false);
    A->SetIsSpatiallyLoaded(false);
    A->bEnableAutoLODGeneration=false;
    return A;
}
static bool Lighting(UWorld* W,const FString& Set)
{
    const bool Pilot=Set==TEXT("pilot");
    const FString D=FString(TEXT("build/"))+Set+TEXT("/");
    const FString Art=TEXT("/Game/Thames/Surfaces/");
    AThamesBindings* Catalogue=Spawn<AThamesBindings>(W,TEXT("London_Bindings"),FVector::ZeroVector);
    Catalogue->bPreviewDistricts=Pilot;
    Catalogue->Clock=Get<UMaterialParameterCollection>(Art+TEXT("MPC_Thames"));
    FDoc Dynamics=Read(D+TEXT("dynamic.json"));if(!Dynamics)return false;
    for(const FValue& V:Dynamics->GetArrayField(TEXT("meshes")))
    {
        Catalogue->Movables.Add(TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(ObjectPath(MeshPath(V->AsString())))));
    }
    for(int j=1;j<=6;++j)
    {
        Catalogue->WeatherSkies.Add(TSoftObjectPtr<UTextureCube>(FSoftObjectPath(ObjectPath(Art+FString::Printf(TEXT("T_Clouds%d"),j)))));
    }
    Catalogue->MarkPackageDirty();
    auto* Sky=Spawn<AStaticMeshActor>(W,TEXT("Thames_SkyDome"),FVector::ZeroVector);
    Sky->Tags.Add(TEXT("ThamesSky"));
    auto* Mesh=Sky->GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetStaticMesh(Get<UStaticMesh>(TEXT("/Engine/BasicShapes/Sphere")));
    Mesh->SetMaterial(0,Get<UMaterial>(Art+TEXT("M_Cloud")));
    Mesh->SetCastShadow(false);Mesh->SetAffectDistanceFieldLighting(false);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);Sky->SetActorScale3D(FVector(51000));
    Mesh->bEnableAutoLODGeneration=false;
    auto* Dome=Spawn<ASkyLight>(W,TEXT("Thames_Environment"),FVector(0,0,14100));
    auto* Diffuse=Dome->GetLightComponent();
    Diffuse->SetMobility(EComponentMobility::Movable);
    Diffuse->SourceType=SLS_SpecifiedCubemap;
    Diffuse->CubemapResolution=256;
    Diffuse->bLowerHemisphereIsBlack=false;
    Diffuse->SetCubemap(Catalogue->WeatherSkies[0].LoadSynchronous());
    Diffuse->SetIntensity(1.f);
    auto* Sun=Spawn<ADirectionalLight>(W,TEXT("Thames_Sun"),FVector(0,0,14250),FRotator(-16,123,0));
    auto* Light=Sun->GetComponent();
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetAtmosphereSunLight(false);Light->SetIntensity(.237f);
    Light->SetLightColor(FLinearColor(1,.936,.847),false);
    Light->SetLightSourceAngle(12.f);Light->SetDynamicShadowDistanceMovableLight(20600.f);
    auto* Mist=Spawn<AExponentialHeightFog>(W,TEXT("Thames_Air"),FVector(0,0,410));
    auto* Fog=Mist->GetComponent();
    Fog->SetMobility(EComponentMobility::Movable);
    Fog->SetFogDensity(.00733f);Fog->SetFogHeightFalloff(.054f);
    Fog->SetFogInscatteringColor(FLinearColor(.375,.449,.521));
    Fog->SetStartDistance(300);Fog->SetVolumetricFog(true);
    Fog->SetVolumetricFogDistance(13800.f);
    auto* V=Spawn<APostProcessVolume>(W,TEXT("Thames_Grade"),FVector(0,0,16100));
    V->bUnbound=true;
    auto& P=V->Settings;
    P.bOverride_AutoExposureMethod=1;P.AutoExposureMethod=AEM_Manual;
    P.bOverride_AutoExposureApplyPhysicalCameraExposure=1;P.AutoExposureApplyPhysicalCameraExposure=false;
    P.bOverride_AutoExposureBias=1;P.AutoExposureBias=.1f;
    P.bOverride_MotionBlurAmount=1;P.MotionBlurAmount=0.f;
    P.bOverride_BloomIntensity=1;P.BloomIntensity=.146f;
    P.bOverride_VignetteIntensity=1;P.VignetteIntensity=.131f;
    P.bOverride_AmbientOcclusionIntensity=1;P.AmbientOcclusionIntensity=.89f;
    const FVector Player=Pilot?FVector(-21510,-33820,568):FVector(27410,-4540,1272);
    Spawn<APlayerStart>(W,TEXT("Thames_WalkStart"),Player,FRotator(0,Pilot?67.58:193.7862,0));
    auto SurveyFile=Read(D+TEXT("Survey/Survey.json"));if(!SurveyFile)return false;
    for(auto& Val:SurveyFile->GetArrayField(TEXT("cameras")))
    {
        const FDoc& C=Val->AsObject();
        const int i=C->GetIntegerField(TEXT("number"));
        if(i!=1&&i!=3&&i!=4&&i!=53&&i!=131&&i!=212&&i!=215&&i!=250)continue;
        auto* Camera=Spawn<ACameraActor>(W,FName(FString::Printf(TEXT("Survey_%03d"),i)),Vec(C->GetArrayField(TEXT("p"))),Rot(C->GetArrayField(TEXT("q")),0).Rotator());
        Camera->GetCameraComponent()->SetFieldOfView(C->GetNumberField(TEXT("fov")));
        Camera->GetCameraComponent()->SetAspectRatio(16.f/10.f);
        Camera->SetActorLabel(FString::Printf(TEXT("%03d | %s"),i,*C->GetStringField(TEXT("name"))),false);
        Camera->bIsEditorOnlyActor=true;
    }
    return true;
}

// Conservative longest dimension (cm) under the largest scale in this group.
// Do not distance-cull structural shells, glass attached to a facade, navigation
// or landmarks. Cull a tiny repeated object independently of the size of the tile.
static int32 DetailRange(const UStaticMesh* Asset,const FList& Instances,bool Street)
{
    double Scale=0.;
    for(const auto& Placement:Instances)
    {
        const auto& V=Placement->AsArray();
        for(int i=7;i<10;++i)Scale=FMath::Max(Scale,FMath::Abs(V[i]->AsNumber()));
    }
    const double Size=Asset->GetBoundingBox().GetSize().GetMax()*Scale;
    if(Size<18.)return 3400;
    if(Size<40.)return 5000;
    if(Size<95.)return 7200;
    if(Size<180.)return 9600;
    if(!Street)return 12200;
    if(Size<320.)return 12800;
    if(Size<700.)return 16500;
    return 21500;
}
struct FPartition
{
    UWorld* W=nullptr;
    UHLODLayer* Normal=nullptr;
    UHLODLayer* Landmark=nullptr;
    int nComps=0,nActors=0,nAnchors=0,nHLOD=0,nWalk=0,nExternal=0;
    TMap<FString,UStaticMesh*> Assets;
    TSet<FString> StationaryWind;
    UStaticMesh* Lookup(const FString& Name)
    {
        UStaticMesh*& Mesh=Assets.FindOrAdd(Name);
        if(!Mesh)Mesh=Get<UStaticMesh>(MeshPath(Name));
        return Mesh;
    }
    bool District(const FDoc& Record)
    {
        const FString Name=Record->GetStringField(TEXT("label"));
        const FName Tier(Record->GetStringField(TEXT("tier")));
        const FList& Cell=Record->GetArrayField(TEXT("cell"));
        const FVector Origin=Vec(Record->GetArrayField(TEXT("at")));
        auto* A=Spawn<AThamesDistrict>(W,FName(Name),Origin);
        if(!A)return false;
        const bool bWalk=Tier==TEXT("Walk");
        const bool bRain=Tier==TEXT("Drops");
        const bool bBackdrop=Tier==TEXT("Horizon")||Tier==TEXT("Base");
        const bool bWater=Tier==TEXT("Water")||Tier==TEXT("River");
        const bool bVista=Tier==TEXT("Vista");
        const bool bCrowd=Tier==TEXT("Crowd");
        const bool bDetail=Tier==TEXT("Detail");
        const bool bFoliage=Tier==TEXT("Foliage");
        // Painted markings receive light but have no volume, obstruction or independent cast shadow.
        const bool bRoadPaint=Name.StartsWith(TEXT("Fin_RoadInk81_"));
        const bool bBuilder=Record->GetBoolField(TEXT("builder"));
        const bool bLandmark=Tier==TEXT("Monument");
        A->Layer=Tier;A->SurveyId=FName(Name);A->Cell=FIntPoint(int(Cell[0]->AsNumber()),int(Cell[1]->AsNumber()));
        A->bEnableAutoLODGeneration=bBuilder;
        A->SetIsSpatiallyLoaded(!bBackdrop);
        if(!bBackdrop)
        {
            FName Grid(TEXT("Urban"));
            if(bWalk)Grid=TEXT("Pedestrian");
            if(bRain||bCrowd||bDetail)Grid=TEXT("Nearby");
            if(bFoliage||Tier==TEXT("Street"))Grid=TEXT("Avenue");
            if(bVista||bWater||Tier==TEXT("Colours"))Grid=TEXT("Landscape");
            A->SetRuntimeGrid(Grid);
        }
        if(bBuilder)
        {
            A->SetHLODLayer(bLandmark?Landmark:Normal);nHLOD++;
        }
        if(bWalk){A->SetActorHiddenInGame(true);nWalk++;}
        if(bRain)A->SetActorHiddenInGame(true);
        A->SetActorEnableCollision(bWalk);
        const FTransform Inverse=A->GetActorTransform().Inverse();
        int ComponentNo=0;
        for(const auto& Comp:Record->GetArrayField(TEXT("components")))
        {
            FDoc Info=Comp->AsObject();
            FString Id=Info->GetStringField(TEXT("mesh"));
            FString Proxy=Info->GetStringField(TEXT("proxy"));
            const FList& Instances=Info->GetArrayField(TEXT("items"));
            if(!Instances.Num())continue;
            UStaticMesh* Asset=Lookup(Id);
            if(!Asset)
            {
                UE_LOG(LogThamesForge,Error,TEXT("Missing %s in %s"),*Id,*Name);return false;
            }
            bool bISM=Instances.Num()>1;
            bool bDewOnly=false;
            Info->TryGetBoolField(TEXT("dewOnly"),bDewOnly);
            const FName Label(FString::Printf(TEXT("%s%03d_%s"),bISM?TEXT("Instances"):TEXT("Surface"),ComponentNo++,*Id.Left(8)));
            UStaticMeshComponent* C=bISM?static_cast<UStaticMeshComponent*>(NewObject<UInstancedStaticMeshComponent>(A,Label,RF_Transactional)):NewObject<UStaticMeshComponent>(A,Label,RF_Transactional);
            C->SetMobility(EComponentMobility::Static);
            C->SetCanEverAffectNavigation(false);
            C->SetGenerateOverlapEvents(false);
            C->SetStaticMesh(Asset);
            C->SetCollisionProfileName(bWalk?TEXT("BlockAll"):TEXT("NoCollision"));
            C->SetCollisionEnabled(bWalk?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
            C->bEnableAutoLODGeneration=!Proxy.IsEmpty();
            if(!Proxy.IsEmpty())C->ComponentTags.Add(FName(FString(TEXT("THLOD_"))+Proxy));
            C->SetCastShadow(!bRoadPaint&&!bDewOnly&&!bWalk&&!bBackdrop&&!bVista&&!bRain&&!bWater&&!Id.StartsWith(TEXT("P_")));
            C->SetAffectDistanceFieldLighting(Asset->bGenerateMeshDistanceField&&!bWalk);
            if(bWalk)
            {
                C->SetVisibility(false);C->SetHiddenInGame(true);
                C->SetCollisionResponseToAllChannels(ECR_Block);
                C->SetCanEverAffectNavigation(false);
            }
            if(bFoliage)C->SetWorldPositionOffsetDisableDistance(10700);
            if(StationaryWind.Contains(Id))
            {
                C->SetEvaluateWorldPositionOffset(false);
                C->ComponentTags.Add(TEXT("THStill"));
            }
            if(bVista)C->SetEvaluateWorldPositionOffset(false);
            C->SetupAttachment(A->GetRootComponent());
            A->AddInstanceComponent(C);
            const bool bFitting=Tier==TEXT("Street");
            int32 Cull=bCrowd?11000:bRain?4600:0;
            if(bRoadPaint)Cull=bVista?0:21500;
            else if(bDetail||bFitting)Cull=DetailRange(Asset,Instances,bFitting);
            // Reversible small-prop range. Keep buildings, landmarks, streaming
            // and collision separate. Only four size classes need a runtime tag.
            if((bDetail||bFitting)&&Cull<=9600&&!bDewOnly&&!bWalk)
                C->ComponentTags.Add(FName(*FString::Printf(TEXT("THProp%d"),Cull)));
            // Individual drops are sub-pixel in the distance. Only the opt-in
            // clear layer fades out. Never cull the branches or leaf silhouette.
            if(bDewOnly)Cull=5100;
            if(bISM)
            {
                auto* ISM=CastChecked<UInstancedStaticMeshComponent>(C);
                // Stable variations also after leaving and revisiting a district.
                ISM->InstancingRandomSeed=1+int(FCrc::StrCrc32(*(Name+Id))&0x3fffffffu);
                TArray<FTransform> Items;Items.Reserve(Instances.Num());
                for(const auto& Item:Instances)Items.Add(Xf(Item->AsArray())*Inverse);
                ISM->AddInstances(Items,false,false,false);
                ISM->SetCullDistances(int32(Cull*.82),Cull);
            }
            else
            {
                C->SetRelativeTransform(Xf(Instances[0]->AsArray())*Inverse);
                if(Cull)C->SetCullDistance(Cull);
            }
            C->RegisterComponent();
            nComps++;nAnchors+=Instances.Num();
        }
        A->MarkPackageDirty();
        nActors++;
        if(A->IsPackageExternal())nExternal++;
        return true;
    }
    bool PreviewEye(const FString& Set)
    {
        const FDoc Doc=Read(FString(TEXT("build/"))+Set+TEXT("/Survey/Population.json"));
        if(!Doc)return false;
        auto* A=Spawn<AThamesDistrict>(W,TEXT("Preview_Eye"),Vec(Doc->GetObjectField(TEXT("wheel"))->GetArrayField(TEXT("origin"))));
        A->bIsEditorOnlyActor=true;
        A->SetActorLabel(TEXT("London Eye | editor preview"),false);
        A->SetActorEnableCollision(false);
        A->Layer=TEXT("Preview");
        const FTransform Inv=A->GetActorTransform().Inverse();
        TMap<FString,TArray<FTransform>> Parts;
        for(auto& Val:Doc->GetArrayField(TEXT("instances")))
        {
            auto& E=Val->AsObject();
            if(E->GetStringField(TEXT("role"))==TEXT("follow"))continue;
            Parts.FindOrAdd(E->GetStringField(TEXT("id"))).Add(Xf(E->GetArrayField(TEXT("at")))*Inv);
        }
        for(auto& P:Parts)
        {
            auto* C=NewObject<UInstancedStaticMeshComponent>(A,NAME_None,RF_Transactional);
            C->SetStaticMesh(Lookup(P.Key));C->SetMobility(EComponentMobility::Static);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);
            C->SetupAttachment(A->GetRootComponent());A->AddInstanceComponent(C);
            C->AddInstances(P.Value,false,false,false);C->RegisterComponent();
        }
        A->MarkPackageDirty();
        return true;
    }
};
bool BakeMap()
{
    FString Set=TEXT("pilot"),Name=TEXT("Embankment");
    FParse::Value(*Options,TEXT("Set="),Set);
    FParse::Value(*Options,TEXT("MapName="),Name);
    int32 Limit=INT_MAX;FParse::Value(*Options,TEXT("Limit="),Limit);
    const FString Path=FString(TEXT("/Game/Thames/Maps/"))+Name;
    if(FPackageName::DoesPackageExist(Path))
    {
        UE_LOG(LogThamesForge,Error,TEXT("Map already exists. Supply another MapName to create a fresh stage."));return false;
    }
    const FString Folder=FString(TEXT("build/"))+Set+TEXT("/");
    TArray<FString> Pages;
    int32 Expected=0;
    if (IFileManager::Get().FileExists(*File(Folder+TEXT("pages.json"))))
    {
        const FDoc Index=Read(Folder+TEXT("pages.json"));if(!Index)return false;
        Expected=Index->GetIntegerField(TEXT("actorCount"));
        for (auto& Item:Index->GetArrayField(TEXT("pages")))Pages.Add(Folder+Item->AsString());
    }
    else Pages.Add(Folder+TEXT("map.json"));
    if(Pages.IsEmpty())return false;
    UPackage* Package=CreatePackage(*Path);
    Package->FullyLoad();
    UWorld::InitializationValues Init;
    // Authoring only. The physics scene of a temporary serialization world is not
    // serialized. Leave the saved component body setups, QueryOnly and profiles intact.
    const bool bLeanMap=IsRunningCommandlet() && FParse::Param(FCommandLine::Get(),TEXT("nullrhi"))
        && FParse::Param(FCommandLine::Get(),TEXT("THCompactMap"));
    if(bLeanMap)UE_LOG(LogThamesForge,Display,TEXT("Offline package writer: trim caches and skip temporary scene physics."));
    Init.SetTransactional(true).CreatePhysicsScene(!bLeanMap).CreateFXSystem(false).AllowAudioPlayback(false)
        .ShouldSimulatePhysics(false).CreateNavigation(false).CreateAISystem(false).CreateWorldPartition(false);
    UWorld* World=UWorld::CreateWorld(EWorldType::Editor,false,FName(Name),Package,true,ERHIFeatureLevel::Num,&Init);
    if(!World)return false;
    ON_SCOPE_EXIT { World->DestroyWorld(false); };
    World->SetFlags(RF_Public|RF_Standalone);
    FPartition Partition;
    Partition.W=World;
    if(IFileManager::Get().FileExists(*File(Folder+TEXT("wind.json"))))
    {
        const FDoc Wind=Read(Folder+TEXT("wind.json"));if(!Wind)return false;
        for(const auto& Key:Wind->GetArrayField(TEXT("still")))Partition.StationaryWind.Add(Key->AsString());
        UE_LOG(LogThamesForge,Display,TEXT("Wind inspection | stationary meshes %d"),Partition.StationaryWind.Num());
    }
    if(!SetupWorld(World,Partition.Normal,Partition.Landmark)){UE_LOG(LogThamesForge,Error,TEXT("Partition setup failed"));return false;}
    UE_LOG(LogThamesForge,Display,TEXT("Partition active %d external %d"),World->GetWorldPartition()->IsStreamingEnabled(),World->PersistentLevel->IsUsingExternalActors());
    if(!Lighting(World,Set))return false;
    int idx=0;
    for(const FString& Page:Pages)
    {
        if(idx>=Limit)break;
        const FDoc Data=Read(Page);if(!Data)return false;
        for(auto& Val:Data->GetArrayField(TEXT("actors")))
        {
            if(idx>=Limit)break;
            if(!Partition.District(Val->AsObject()))return false;
            if(++idx%75==0)
            {
                FAssetCompilingManager::Get().FinishAllCompilation();
                // Stop at a compilation barrier. Trim only released storage on the main thread.
                if(bLeanMap && (idx%600==0 || idx==75))FMemory::Trim(true);
                const auto Stats=FPlatformMemory::GetStats();
                UE_LOG(LogThamesForge,Display,TEXT("Map %d loaded %d models, %d external, %d anchors, %.1f GiB, %.1f GiB available"),idx,Partition.Assets.Num(),Partition.nExternal,Partition.nAnchors,Stats.UsedPhysical/1073741824.,Stats.AvailableVirtual/1073741824.);
            }
        }
    }
    if(Expected>0 && idx!=FMath::Min(Limit,Expected))return false;
    if(!Partition.PreviewEye(Set))return false;
    FAssetCompilingManager::Get().FinishAllCompilation();
    if(bLeanMap)FMemory::Trim(true);
    if(Partition.nExternal==0){UE_LOG(LogThamesForge,Error,TEXT("Missing external actors"));return false;}
    World->MarkPackageDirty();
    World->GetWorldSettings()->MarkPackageDirty();
    const FString Filename=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetMapPackageExtension());
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Filename),true);
    UE_LOG(LogThamesForge,Display,TEXT("Writing %s with %d external packages"),*Filename,Package->GetExternalPackages().Num());
    FSavePackageArgs SaveParams; SaveParams.TopLevelFlags=RF_Standalone;SaveParams.SaveFlags=SAVE_NoError;
    if(!UPackage::SavePackage(Package,World,*Filename,SaveParams))return false;
    FAssetRegistryModule::AssetCreated(World);
    int Saved=0;
    const auto Owned=Package->GetExternalPackages();
    for(UPackage* Ext:Owned)
    {
        if(!Ext||Ext->HasAnyFlags(RF_Transient))continue;
        FString Dest=FPackageName::LongPackageNameToFilename(Ext->GetName(),FPackageName::GetAssetPackageExtension());
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(Dest),true);
        FSavePackageArgs ActorArgs;ActorArgs.TopLevelFlags=RF_Standalone|RF_Public;ActorArgs.SaveFlags=SAVE_NoError;
        if(!UPackage::SavePackage(Ext,nullptr,*Dest,ActorArgs))
        {
            UE_LOG(LogThamesForge,Error,TEXT("Save actor failed %s"),*Dest);return false;
        }
        Saved++;
        if(bLeanMap && Saved%1500==0)FMemory::Trim(true);
    }
    UE_LOG(LogThamesForge,Display,TEXT("WORLD %s, saved %d actors. %d districts | %d components | %d instances | %d HLOD | %d walk"),*Name,Saved,Partition.nActors,Partition.nComps,Partition.nAnchors,Partition.nHLOD,Partition.nWalk);
    return Saved>=Partition.nExternal;
}
}
