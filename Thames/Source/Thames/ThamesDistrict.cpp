#include "ThamesDistrict.h"
#if WITH_EDITOR
namespace ThamesReview { void Mask(AThamesDistrict*); }
#endif
#include "ThamesProbes.h"
#include "ThamesMeadow.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureCube.h"
#include "Materials/MaterialParameterCollection.h"
#include "ThamesDeckRepair104.h"
#include "ThamesEvents96.h"
#include "ProceduralMeshComponent.h"
#include "ThamesWaterloo104.inl"
#include "ThamesClosure107.inl"
AThamesDistrict::AThamesDistrict()
{
    PrimaryActorTick.bCanEverTick=false;
    USceneComponent* Base=CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
    SetRootComponent(Base);
    Base->SetMobility(EComponentMobility::Static);
}
void AThamesDistrict::BeginPlay()
{
    Super::BeginPlay();
    ThamesRamp104::Apply(this);
#if WITH_EDITOR
    ThamesReview::Mask(this);
#endif
    if(Layer==TEXT("Detail")||Layer==TEXT("Foliage")||Layer==TEXT("Street"))
        if(auto* Meadow=GetWorld()->GetSubsystem<UThamesMeadow>()){
            Meadow->Configure(*this);
            if(Layer==TEXT("Street")&&Meadow->RaceMask107())CourseClear107(Meadow->RaceMask107());
        }
    if(Layer==TEXT("Drops") || ThamesProbes::Hide(Layer,SurveyId))SetActorHiddenInGame(true);
    if(!ThamesProbes::Name().IsEmpty())
    {
        const bool bLeaves=Layer==TEXT("Foliage");
        const FString& Check=ThamesProbes::Name();
        const bool bShadow=(Check==TEXT("streetShadow")&&Layer==TEXT("Street"))
            ||(Check==TEXT("detailShadow")&&Layer==TEXT("Detail"))
            ||(Check==TEXT("blockShadow")&&(Layer==TEXT("Terraces")||Layer==TEXT("Blocks")));
        const bool bSashCost=Check==TEXT("sash78")&&Layer==TEXT("Blocks");
        if(!bLeaves&&!bShadow&&!bSashCost)return;
        TInlineComponentArray<UStaticMeshComponent*> Meshes(this);
        for(auto* Mesh:Meshes)
        {
            // Maximum possible gain before investing in a new distant representation.
            // Never enabled in a game or an acceptance measurement.
            if(bSashCost&&Mesh->GetStaticMesh())
            {
                const UStaticMesh* Model=Mesh->GetStaticMesh();
                const double Size=Model->GetBoundingBox().GetSize().GetMax();
                if(Size>=210.&&Size<=260.&&Model->GetMaterialIndex(TEXT("Sash"))!=INDEX_NONE)
                {
                    if(auto* ISM=Cast<UInstancedStaticMeshComponent>(Mesh))ISM->SetCullDistances(6500,7800);
                    else Mesh->SetCullDistance(7800.f);
                }
            }
            if(bLeaves&&Check==TEXT("wind"))Mesh->SetEvaluateWorldPositionOffset(false);
            if(bLeaves&&Check==TEXT("windNear"))Mesh->SetWorldPositionOffsetDisableDistance(3200);
            if(bLeaves&&Mesh->GetStaticMesh())
            {
                const auto& Slots=Mesh->GetStaticMesh()->GetStaticMaterials();
                const bool Extra=Slots.Num()==1&&Slots[0].MaterialSlotName==TEXT("Leaf");
                if(Extra&&Check==TEXT("upperShade"))Mesh->SetCastShadow(false);
                if(Extra&&Check==TEXT("upperWind"))Mesh->SetEvaluateWorldPositionOffset(false);
                if(Extra&&Check==TEXT("upperRange"))
                {
                    if(auto* ISM=Cast<UInstancedStaticMeshComponent>(Mesh))ISM->SetCullDistances(3500,4500);
                    else Mesh->SetCullDistance(4500.f);
                }
                if(Check==TEXT("rigidShade"))
                {
                    Mesh->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Rigid;
                    Mesh->MarkRenderStateDirty();
                }
            }
            if(bShadow||(bLeaves&&Check==TEXT("canopy")))Mesh->SetCastShadow(false);
        }
    }
}
AThamesBindings::AThamesBindings()
{
    PrimaryActorTick.bCanEverTick=false;
    USceneComponent* Base=CreateDefaultSubobject<USceneComponent>(TEXT("Projection"));
    SetRootComponent(Base);
    Base->SetMobility(EComponentMobility::Static);
    bEnableAutoLODGeneration=false;
}
