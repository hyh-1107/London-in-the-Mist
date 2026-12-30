// Shadow-only path for the audited, animated, non-Nanite turf. The source mesh
// still provides all colour, motion vectors, depth, GI, bounds and collision.
// The child owns no assets beyond those already referenced by its parent.
// Only on cell activation / preset changes. No player polling, distance swaps,
// asynchronous requests or retained district references.
namespace ThamesShadow78
{
    static const FName Tag(TEXT("TH78ShadowOnly"));
    static constexpr float LodRange=0.67f;
    static constexpr int32 WindCm=1750;

    // These are the immutable flags of the registered primitive. A missing
    // render proxy or a mesh without shadow-casting sections must fall back.
    static bool Ready(const UInstancedStaticMeshComponent& Shadow)
    {
        const auto* Proxy=Shadow.GetSceneProxy();
        return Proxy&&Proxy->CastsDynamicShadow()&&Proxy->CastsHiddenShadow()&&
            !Proxy->ShouldRenderInMainPass()&&!Proxy->ShouldRenderInDepthPass();
    }

    static bool Configure(UInstancedStaticMeshComponent& Main,bool bGreen,int32 Start,int32 End,int32 Wind)
    {
        UInstancedStaticMeshComponent* Old=nullptr;
        for(USceneComponent* Child:Main.GetAttachChildren())
        {
            if(IsValid(Child)&&Child->ComponentHasTag(Tag))
            {
                Old=Cast<UInstancedStaticMeshComponent>(Child);
                break;
            }
        }

        UStaticMesh* Model=Main.GetStaticMesh();
        const int32 Slot=Model?Model->GetMaterialIndex(TEXT("Leaf")):INDEX_NONE;
        const int32 Count=Main.GetInstanceCount();
        const int32 ShadowWind=FMath::Min(Wind,WindCm);
        // The MID is only assigned after checking content IDs, scale, mobility,
        // material, and static wind flags in ConfigureGust. Never guess for new meshes.
        const bool bUse=bGreen&&Slot!=INDEX_NONE&&Count>1&&ShadowWind>0&&
            Main.GetMobility()==EComponentMobility::Static&&Main.GetClass()==UInstancedStaticMeshComponent::StaticClass()&&
            Main.bEvaluateWorldPositionOffset&&Main.NumCustomDataFloats==0&&Main.AdditionalRandomSeeds.IsEmpty()&&
            Main.GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
            Main.IsRegistered()&&Model->GetNumLODs()>=2&&Cast<UThamesGustMaterial>(Main.GetMaterial(Slot));
        if(Old)
        {
            if(bUse&&Old->IsRegistered()&&Ready(*Old)&&Old->GetStaticMesh()==Model&&
                Old->GetMaterial(Slot)==Main.GetMaterial(Slot)&&Old->GetInstanceCount()==Count)
            {
                int32 A=0,B=0;
                Old->GetCullDistances(A,B);
                if(A!=Start||B!=End)Old->SetCullDistances(Start,End);
                if(Old->GetWorldPositionOffsetDisableDistance()!=ShadowWind)
                {
                    Old->SetCustomPrimitiveDataFloat(0,float(ShadowWind));
                    Old->SetWorldPositionOffsetDisableDistance(ShadowWind);
                }
                return true;
            }
            Old->DestroyComponent();
        }
        if(!bUse)return false;

        TArray<FTransform> Local;
        Local.Reserve(Count);
        for(int32 I=0;I<Count;++I)
        {
            FTransform T;
            if(!Main.GetInstanceTransform(I,T,false)||T.ContainsNaN())return false;
            Local.Add(T);
        }
        auto* Shadow=NewObject<UInstancedStaticMeshComponent>(Main.GetOwner(),NAME_None,RF_Transient);
        Shadow->ComponentTags.Add(Tag);
        Shadow->SetMobility(EComponentMobility::Static);
        Shadow->SetCanEverAffectNavigation(false);
        Shadow->SetGenerateOverlapEvents(false);
        Shadow->SetCollisionProfileName(TEXT("NoCollision"));
        Shadow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Shadow->SetupAttachment(&Main);
        Shadow->SetStaticMesh(Model);
        Shadow->SetCastShadow(true);
        Shadow->SetCastHiddenShadow(true);
        Shadow->SetHiddenInGame(true);
        Shadow->SetRenderInMainPass(false);
        Shadow->SetRenderInDepthPass(false);
        Shadow->SetVisibleInRayTracing(false);
        Shadow->SetAffectDynamicIndirectLighting(false);
        Shadow->SetAffectDistanceFieldLighting(false);
        Shadow->InstancingRandomSeed=Main.InstancingRandomSeed;
        for(int32 I=0;I<Model->GetStaticMaterials().Num();++I)
            if(Main.GetMaterial(I)!=Model->GetMaterial(I))Shadow->SetMaterial(I,Main.GetMaterial(I));

        // Retain the full LOD0 silhouette at close range. Only the shadow
        // switches sooner to the existing 1/3-triangle artist LOD1. The same
        // gust fades smoothly to zero *before* the WPO distance cutoff.
        Shadow->SetLODDistanceScale(LodRange);
        Shadow->SetCullDistances(Start,End);
        Shadow->SetEvaluateWorldPositionOffset(true);
        Shadow->SetCustomPrimitiveDataFloat(0,float(ShadowWind));
        Shadow->SetWorldPositionOffsetDisableDistance(ShadowWind);
        Shadow->AddInstances(Local,false,false,false);
        Shadow->RegisterComponent();
        if(!Shadow->IsRegistered()||!Ready(*Shadow)||Shadow->GetInstanceCount()!=Count||
           Shadow->GetStaticMesh()!=Model||Shadow->GetMaterial(Slot)!=Main.GetMaterial(Slot)||
           Shadow->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)
        {
            Shadow->DestroyComponent();
            return false;
        }
        return true;
    }

    // Called once at the end of a measurement, never along the route.
    static void Audit(UInstancedStaticMeshComponent& Shadow,TMap<FString,int64>& Counts)
    {
        auto* Source=Cast<UInstancedStaticMeshComponent>(Shadow.GetAttachParent());
        int32 Start=0,End=0,A=0,B=0;
        Shadow.GetCullDistances(Start,End);
        if(Source)Source->GetCullDistances(A,B);
        const int32 N=Shadow.GetInstanceCount();
        ++Counts.FindOrAdd(TEXT("shadow78.components"));
        Counts.FindOrAdd(TEXT("shadow78.instances"))+=N;
        Counts.FindOrAdd(TEXT("shadow78.casters"))+=Shadow.CastShadow&&Ready(Shadow)?N:0;
        Counts.FindOrAdd(TEXT("shadow78.windCm"))=Shadow.GetWorldPositionOffsetDisableDistance();
        Counts.FindOrAdd(TEXT("shadow78.lodPermille"))=FMath::RoundToInt(Shadow.GetLODDistanceScale()*1000);
        const bool bOK=Source&&Source->IsRegistered()&&!Source->CastShadow&&Source->GetInstanceCount()==N&&
            Source->GetStaticMesh()==Shadow.GetStaticMesh()&&Source->GetComponentTransform().Equals(Shadow.GetComponentTransform(),.01)&&
            Start==A&&End==B&&Shadow.bCastHiddenShadow&&Shadow.bHiddenInGame&&!Shadow.bRenderInMainPass&&
            !Shadow.bRenderInDepthPass&&Shadow.GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
            !Shadow.bAffectDistanceFieldLighting&&!Shadow.bAffectDynamicIndirectLighting&&Ready(Shadow);
        Counts.FindOrAdd(TEXT("shadow78.failed"))+=bOK?0:N;
        int32 Bad=0;
        if(bOK)for(int32 I=0;I<N;++I)
        {
            FTransform Original,Copy;
            if(!Source->GetInstanceTransform(I,Original,true)||!Shadow.GetInstanceTransform(I,Copy,true)||
               !Original.GetLocation().Equals(Copy.GetLocation(),.1)||
               !Original.GetScale3D().Equals(Copy.GetScale3D(),.001)||
               !Original.GetRotation().Equals(Copy.GetRotation(),.001))++Bad;
        }
        Counts.FindOrAdd(TEXT("shadow78.misaligned"))+=Bad;
    }
}

