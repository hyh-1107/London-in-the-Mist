#include "ThamesMeadow.h"
#include "ThamesDistrict.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "HAL/IConsoleManager.h"
#include "RHI.h"
#include "PrimitiveSceneProxy.h"
#include "ThamesShadow78.inl"

namespace
{
    // Distinguish tiny detail grass from planted borders, trees, ivy, flowers,
    // props and ground materials. Source span in cm. Never change collision.
    bool IsTurf(const UStaticMesh* Model)
    {
        if(!Model)return false;
        const FVector Size=Model->GetBoundingBox().GetSize();
        if(Size.Z>27.f || FMath::Max(Size.X,Size.Y)>345.f)return false;
        bool bLeaf=false;
        for(const auto& Material:Model->GetStaticMaterials())
        {
            if(Material.MaterialSlotName==TEXT("Leaf"))bLeaf=true;
            else if(Material.MaterialSlotName!=TEXT("Solid"))return false;
        }
        return bLeaf;
    }
}

// Diagnostic inventory after the final timed frame only. Never poll components while moving.
void UThamesMeadow::RecordGraphics(UWorld* World,const FString& Folder)
{
    FString Csv(TEXT("key,value\n"));
    const TCHAR* Names[]={
        TEXT("r.ViewDistanceScale"),TEXT("r.Nanite.MaxPixelsPerEdge"),TEXT("r.StaticMeshLODDistanceScale"),TEXT("r.ShadowQuality"),
        TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"),
        TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),
        TEXT("r.Shadow.Virtual.NonNanite.IncludeInCoarsePages"),TEXT("r.Shadow.Virtual.MaxPhysicalPages"),
        TEXT("r.Shadow.Virtual.CoarsePagePixelThresholdDynamic"),TEXT("r.Shadow.Virtual.CoarsePagePixelThresholdStatic"),
        TEXT("r.Shadow.Virtual.Clipmap.WPODisableDistance.LodBias"),
        TEXT("r.Shadow.Virtual.Clipmap.WPODisableDistance"),TEXT("r.DynamicRes.OperationMode"),
        TEXT("r.Shadow.Virtual.DynamicRes.TimeBudgetMs"),TEXT("r.Shadow.Virtual.DynamicRes.LoadBudget"),
        TEXT("r.Shadow.Virtual.DynamicRes.MaxComputeResolutionLodBiasDirectional"),
        TEXT("r.Shadow.Virtual.DynamicRes.MaxComputeResolutionLodBiasLocal"),
        TEXT("r.Shadow.Virtual.DynamicRes.PerVSMBiasHistoryWeight"),
        TEXT("r.Shadow.Virtual.DynamicRes.MaxResolutionLodBias"),
        TEXT("r.ScreenPercentage"),TEXT("r.Streaming.PoolSize"),TEXT("r.DynamicGlobalIlluminationMethod"),
        TEXT("r.ReflectionMethod"),TEXT("r.Lumen.Reflections.Allow"),TEXT("r.Lumen.DiffuseIndirect.Allow"),
        TEXT("r.Lumen.AsyncCompute"),TEXT("r.LumenScene.Lighting.AsyncCompute"),
        TEXT("r.Lumen.Reflections.AsyncCompute"),TEXT("r.Lumen.DiffuseIndirect.AsyncCompute"),
        TEXT("r.Lumen.RadianceCache.SortTraceTiles"),TEXT("r.Lumen.HardwareRayTracing"),
        TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),TEXT("r.Lumen.Reflections.DownsampleFactor"),
        TEXT("r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget"),
        TEXT("r.Lumen.ScreenProbeGather.RadianceCache.ProbeResolution"),
        TEXT("r.Lumen.ScreenProbeGather.SpatialFilterNumPasses"),
        TEXT("r.Lumen.Reflections.ScreenSpaceReconstruction.NumSamples"),
        TEXT("r.Lumen.Reflections.MaxRoughnessToTrace"),TEXT("r.Lumen.TraceMeshSDFs.Allow"),
        TEXT("r.Lumen.TraceMeshSDFs.TraceDistance"),TEXT("r.Lumen.TraceMeshSDFs"),
        TEXT("r.Lumen.Reflections.TraceMeshSDFs"),TEXT("r.Lumen.Reflections.RadianceCache"),
        TEXT("r.Lumen.Reflections.RadianceCache.MinRoughness"),TEXT("r.Lumen.ScreenProbeGather.RadianceCache"),
        TEXT("r.LumenScene.Radiosity.HemisphereProbeResolution"),
        TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.DownsampleFactor"),
        TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.Temporal"),
        TEXT("r.VSync"),TEXT("t.MaxFPS"),TEXT("t.Streamline.Reflex.HandleMaxTickRate"),
        TEXT("r.VolumetricFog"),TEXT("r.MaxAnisotropy"),TEXT("r.MeshDrawCommands.DynamicInstancing"),
        TEXT("r.EarlyZPass"),TEXT("r.HZBOcclusion"),TEXT("r.AllowOcclusionQueries"),
        TEXT("r.NumBufferedOcclusionQueries"),TEXT("r.Nanite.Culling.HZB"),
        TEXT("r.Shadow.Virtual.DynamicHZB"),TEXT("r.Shadow.Virtual.Cache"),
        TEXT("r.Shadow.Virtual.NonNanite.UseHZB"),TEXT("r.RenderThreadTimeIncludesDependentWaits")
    };
    for(auto* Name:Names)
        if(auto* Var=IConsoleManager::Get().FindConsoleVariable(Name))
            Csv+=FString::Printf(TEXT("%s,%.6f\n"),Name,Var->GetFloat());
    TMap<FString,int64> Counts;
    Counts.Add(TEXT("gpu.efficientAsync"),GSupportsEfficientAsyncCompute?1:0);
    TSet<const UThamesGustMaterial*> Materials;
    TSet<const UThamesGustMaterial*> CanopyMaterials;
    for(TActorIterator<AThamesDistrict> It(World);It;++It)
    {
        if(It->IsHidden())continue;
        TInlineComponentArray<UStaticMeshComponent*> Meshes(*It);
        for(auto* Part:Meshes)
        {
            if(!IsValid(Part)||!Part->IsRegistered()||!Part->GetStaticMesh())continue;
            auto* Inst=Cast<UInstancedStaticMeshComponent>(Part);
            // Hidden casters are intentionally not IsVisible(). Count them
            // before the ordinary visible-mesh filter or they appear absent.
            if(Inst&&Part->ComponentHasTag(ThamesShadow78::Tag))
            {
                ThamesShadow78::Audit(*Inst,Counts);
                continue;
            }
            if(!Part->IsVisible())continue;
            const int32 N=Inst?Inst->GetInstanceCount():1;
            const bool Turf=Inst&&It->Layer==TEXT("Detail")&&IsTurf(Part->GetStaticMesh());
            FString Group=Turf?FString(TEXT("turf.")):It->Layer.ToString()+TEXT(".");
            ++Counts.FindOrAdd(Group+TEXT("components"));
            Counts.FindOrAdd(Group+TEXT("instances"))+=N;
            Counts.FindOrAdd(Group+TEXT("casters"))+=Part->CastShadow?N:0;
            Counts.FindOrAdd(Group+TEXT("sections"))+=Part->GetNumMaterials();
            Counts.FindOrAdd(Group+TEXT("rigid"))+=Part->ShadowCacheInvalidationBehavior==EShadowCacheInvalidationBehavior::Rigid?N:0;
            if(It->Layer==TEXT("Foliage"))
            {
                Counts.FindOrAdd(TEXT("Foliage.windRangeSum"))+=int64(N)*Part->GetWorldPositionOffsetDisableDistance();
                bool bTight=false;
                for(int32 Slot=0;Slot<Part->GetNumMaterials();++Slot)
                    if(auto* Bound=Cast<UThamesGustMaterial>(Part->GetMaterial(Slot)))
                    {
                        CanopyMaterials.Add(Bound);
                        Counts.FindOrAdd(TEXT("canopy.boundCm"))=int64(Bound->GetMaxWorldPositionOffsetDisplacement());
                        if(auto* ParentMat=Part->GetStaticMesh()->GetMaterial(Slot))
                            Counts.FindOrAdd(TEXT("canopy.parentCm"))=int64(ParentMat->GetMaxWorldPositionOffsetDisplacement());
                        bTight=true;
                    }
                if(bTight)Counts.FindOrAdd(TEXT("canopy.instances"))+=N;
            }
            if(Turf)
            {
                int32 Start=0,End=0;
                Inst->GetCullDistances(Start,End);
                Counts.FindOrAdd(TEXT("turf.rangeSum"))+=int64(N)*End;
                Counts.FindOrAdd(TEXT("turf.wind"))+=Part->bEvaluateWorldPositionOffset?N:0;
                Counts.FindOrAdd(TEXT("turf.windRangeSum"))+=int64(N)*Part->GetWorldPositionOffsetDisableDistance();
                for(int32 Slot=0;Slot<Part->GetNumMaterials();++Slot)
                    if(auto* Leaf=Cast<UThamesGustMaterial>(Part->GetMaterial(Slot)))
                    {
                        Materials.Add(Leaf);
                        Counts.FindOrAdd(TEXT("turf.gustInstances"))+=N;
                        Counts.FindOrAdd(TEXT("turf.gustCm"))=int64(Leaf->GetMaxWorldPositionOffsetDisplacement());
                        if(auto* Source=Part->GetStaticMesh()->GetMaterial(Slot))
                            Counts.FindOrAdd(TEXT("turf.parentCm"))=int64(Source->GetMaxWorldPositionOffsetDisplacement());
                    }
            }
        }
    }
    Counts.Add(TEXT("turf.gustMaterials"),Materials.Num());
    Counts.Add(TEXT("turf.totalCasters"),Counts.FindRef(TEXT("turf.casters"))+Counts.FindRef(TEXT("shadow78.casters")));
    Counts.Add(TEXT("canopy.materials"),CanopyMaterials.Num());
    for(auto& Pair:Counts)Csv+=FString::Printf(TEXT("%s,%lld\n"),*Pair.Key,Pair.Value);
    FFileHelper::SaveStringToFile(Csv,*(Folder/TEXT("graphics.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void UThamesMeadow::Select(bool bPhotography,bool bTrial,int32 Lighting,bool bGarden,const FThamesVisual105::View& Fine)
{
    // Tiny animated blades were invalidating the virtual shadow pages in Jubilee Gardens.
    // Turf still receives light, building and tree shadows and the contact shading of the soil.
    // Preserve the full casting path for close studies and photography.
    using P105=FThamesVisual105;
    const int32 NextRange=Fine[P105::Turf];
    const int32 NextMode=bPhotography?3:Lighting;
    int32 NextReach=Fine.GrassEnd();
    const int32 WindValues[]={1050,1650,3500,0};
    int32 NextWind=WindValues[NextRange];
    int32 NextShade=Fine[P105::Blade];
    int32 NextTreeWind=Fine.CanopyEnd();
    if(Fine[P105::Tree]==2&&(!bGarden||FParse::Param(FCommandLine::Get(),TEXT("TH77Wind"))))
        NextTreeWind=10700;
    if(bTrial&&!bPhotography)
    {
        const TCHAR* Args=FCommandLine::Get();
        FParse::Value(Args,TEXT("THTurf="),NextReach);
        FParse::Value(Args,TEXT("THGrassWind="),NextWind);
        FParse::Value(Args,TEXT("THGrassShadow="),NextShade);
        FParse::Value(Args,TEXT("THTreeWind="),NextTreeWind);
    }
    NextReach=FMath::Clamp(NextReach,1200,12200);
    NextWind=FMath::Clamp(NextWind,0,12200);
    NextTreeWind=FMath::Clamp(NextTreeWind,1200,10700);
    if(NextMode==RangeMode&&NextRange==Turf105&&NextReach==Reach&&NextWind==Wind&&(NextShade!=0)==bShade&&NextTreeWind==TreeWind&&bGarden==bTightGust)return;
    bTightGust=bGarden;
    bTightCanopy=bGarden&&!FParse::Param(FCommandLine::Get(),TEXT("TH76Canopy"));
    RangeMode=NextMode;Turf105=NextRange;
    Reach=NextReach;Wind=NextWind;bShade=NextShade!=0;TreeWind=NextTreeWind;
    for(TActorIterator<AThamesDistrict> It(GetWorld());It;++It)
        if(It->HasActorBegunPlay())Configure(**It);
}
// Called at cell entry / preset changes only. The component owns the material,
// and the world only holds a weak lookup so streamed-out resources can unload.
void UThamesMeadow::ConfigureGust(UInstancedStaticMeshComponent* Grass) const
{
    const UStaticMesh* Model=Grass->GetStaticMesh();
    static const TSet<FName> Audited={
#include "ThamesGustMeshes.inl"
    };
    if(!Model||!Audited.Contains(Model->GetFName()))return;
    const int32 Slot=Model->GetMaterialIndex(TEXT("Leaf"));
    if(Slot==INDEX_NONE)return;
    UMaterialInterface* Existing=Grass->GetMaterial(Slot);
    if(Existing&&Existing->IsA<UThamesGustMaterial>())
    {
        if(!bTightGust)Grass->SetMaterial(Slot,nullptr);
        return;
    }
    if(!bTightGust||!Existing||Existing!=Model->GetMaterial(Slot)||
       Existing->GetFName()!=TEXT("M_Leaf")||Grass->GetMobility()!=EComponentMobility::Static||
       !Grass->bEvaluateWorldPositionOffset||Existing->GetMaxWorldPositionOffsetDisplacement()!=72.f)return;
    // UV2 is a local displacement. The maximum across the 12 content IDs is
    // under 1.25 cm for shipped weather and placements. Keep 6 cm of padding.
    // Do not opt into the tighter bound for a future, enlarged placement.
    for(int32 I=0;I<Grass->GetInstanceCount();++I)
    {
        FTransform Transform;
        if(!Grass->GetInstanceTransform(I,Transform,true)||Transform.ContainsNaN()||
           Transform.GetScale3D().GetAbsMax()>2.)return;
    }
    UThamesGustMaterial* Shared=Gust.Get();
    if(!Shared)
    {
        Shared=NewObject<UThamesGustMaterial>(GetWorld(),NAME_None,RF_Transient);
        Shared->Bind(Existing);
        Gust=Shared;
    }
    if(Shared->Parent==Existing)Grass->SetMaterial(Slot,Shared);
}

// One checked bound per static component (not per frame). Reuse at most two
// MIDs in this world. Never touch bark, translucent drops or artist overrides.
void UThamesMeadow::ConfigureCanopy(UStaticMeshComponent* Part) const
{
    const UStaticMesh* Model=Part->GetStaticMesh();
    if(!Model)return;
    static const TMap<FName,double> Limits={
#include "ThamesCanopy.inl"
    };
    const double* Limit=Limits.Find(Model->GetFName());
    if(!Limit)return;
    bool bEligible=bTightCanopy&&Part->GetMobility()==EComponentMobility::Static&&Part->bEvaluateWorldPositionOffset;
    if(bEligible)
    {
        // The shader transforms UV2 displacement from instance space to world.
        // Any oversize, invalid or new placement falls back to the parent material.
        if(const auto* Instances=Cast<UInstancedStaticMeshComponent>(Part))
        {
            for(int32 I=0;I<Instances->GetInstanceCount();++I)
            {
                FTransform T;
                if(!Instances->GetInstanceTransform(I,T,true)||T.ContainsNaN()||T.GetScale3D().GetAbsMax()>*Limit)
                {
                    bEligible=false;
                    break;
                }
            }
        }
        else
        {
            const auto& T=Part->GetComponentTransform();
            bEligible=!T.ContainsNaN()&&T.GetScale3D().GetAbsMax()<=*Limit;
        }
    }
    for(int32 Slot=0;Slot<Model->GetStaticMaterials().Num();++Slot)
    {
        UMaterialInterface* ParentMat=Model->GetMaterial(Slot);
        if(!ParentMat)continue;
        const bool bLeaf=ParentMat->GetFName()==TEXT("M_Leaf");
        if(!bLeaf&&ParentMat->GetFName()!=TEXT("M_Bough"))continue;
        UMaterialInterface* Existing=Part->GetMaterial(Slot);
        auto& Cache=bLeaf?Crown:Branch;
        if(Existing&&Existing==Cache.Get())
        {
            if(!bEligible)Part->SetMaterial(Slot,nullptr);
            continue;
        }
        if(!bEligible||Existing!=ParentMat||ParentMat->GetMaxWorldPositionOffsetDisplacement()!=72.f)continue;
        UThamesGustMaterial* Shared=Cache.Get();
        if(!Shared)
        {
            Shared=NewObject<UThamesGustMaterial>(GetWorld(),NAME_None,RF_Transient);
            Shared->Bind(ParentMat,48.f);
            Cache=Shared;
        }
        if(Shared->Parent==ParentMat)Part->SetMaterial(Slot,Shared);
    }
}

// Only on start/exit. Districts that streamed in later see the same world-local state.
void UThamesMeadow::SetRaceStreets107(uint8 Active)
{
    if(Active==RaceStreets107)return;
    if(Active&&RaceStreets107)SetRaceStreets107(0);
    RaceStreets107=Active;
    for(TActorIterator<AThamesDistrict> It(GetWorld());It;++It)
        if(It->HasActorBegunPlay()&&It->Layer==TEXT("Street"))It->CourseClear107(Active);
}

void UThamesMeadow::Configure(AThamesDistrict& District) const
{
    const bool bTree=District.Layer==TEXT("Foliage");
    if(!bTree&&District.Layer!=TEXT("Detail")&&District.Layer!=TEXT("Street"))return;
    TInlineComponentArray<UStaticMeshComponent*> Meshes(&District);
    const bool bGrassShadow=bShade&&bTightGust&&Turf105!=3&&
        !FParse::Param(FCommandLine::Get(),TEXT("TH77Grass"));
    for(auto* Part:Meshes)
    {
        if(!IsValid(Part)||Part->ComponentHasTag(ThamesShadow78::Tag))continue;
        if(bTree)
        {
            if(Part->ComponentHasTag(TEXT("THStill")))continue;
            ConfigureCanopy(Part);
            Part->SetCustomPrimitiveDataFloat(0,float(TreeWind));
            if(Part->GetWorldPositionOffsetDisableDistance()!=TreeWind)
                Part->SetWorldPositionOffsetDisableDistance(TreeWind);
            continue;
        }
        auto* Grass=Cast<UInstancedStaticMeshComponent>(Part);
        if(!Grass||District.Layer!=TEXT("Detail")||!IsTurf(Grass->GetStaticMesh()))
        {
            static const FName Tags[]={TEXT("THProp3400"),TEXT("THProp5000"),TEXT("THProp7200"),TEXT("THProp9600")};
            static constexpr int32 EndCm[][4]={{3400,5000,7200,9600},{3050,4450,6250,8550},{2550,3650,5390,7480}};
            for(int32 i=0;i<4;++i)
            {
                if(!Part->ComponentHasTag(Tags[i]))continue;
                const int32 Desired=EndCm[RangeMode==3?0:RangeMode][i];
                if(Grass)
                {
                    int32 From=0,To=0;
                    Grass->GetCullDistances(From,To);
                    if(To!=Desired)Grass->SetCullDistances(int32(Desired*.82),Desired);
                }
                else if(Part->LDMaxDrawDistance!=Desired)Part->SetCullDistance(float(Desired));
                break;
            }
            continue;
        }
        const int32 Lock=Turf105==3?1:0;
        if(Grass->GetForcedLodModel()!=Lock)Grass->SetForcedLodModel(Lock);
        // Stagger the last few metres across the species. Static seeds survive cell changes.
        const int32 End=Reach>=12200?12200:Reach+int32(uint32(Grass->InstancingRandomSeed)%531u);
        const int32 Start=int32(End*.82);
        int32 OriginalStart=0,OriginalEnd=0;
        Grass->GetCullDistances(OriginalStart,OriginalEnd);
        if(OriginalStart!=Start||OriginalEnd!=End)
            Grass->SetCullDistances(Start,End);
        if(!Grass->ComponentHasTag(TEXT("THStill")))
        {
            ConfigureGust(Grass);
            Grass->SetCustomPrimitiveDataFloat(0,float(Wind));
            if(Grass->GetWorldPositionOffsetDisableDistance()!=Wind)
                Grass->SetWorldPositionOffsetDisableDistance(Wind);
        }
        const bool bShadowChild=ThamesShadow78::Configure(*Grass,bGrassShadow,Start,End,Wind);
        const bool bCastHere=bShade&&!bShadowChild;
        if(bool(Grass->CastShadow)!=bCastHere)Grass->SetCastShadow(bCastHere);
    }
}
