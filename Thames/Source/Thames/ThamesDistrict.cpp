#include "ThamesDistrict.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureCube.h"
#include "Materials/MaterialParameterCollection.h"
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
    if(Layer==TEXT("Drops"))SetActorHiddenInGame(true);
}
void AThamesDistrict::SetWalkVegetation(bool bEnable)
{
    if(bWalkVegetation==bEnable)return;
    const bool bTrees=Layer==TEXT("Foliage");
    if(!bTrees&&Layer!=TEXT("Detail"))return;
    bWalkVegetation=bEnable;
    if(!bEnable)
    {
        // Restore authored ranges on quality changes without keeping streamed components alive.
        for(const FVegetationRange& Range:AuthoredRanges)
        {
            if(auto* Mesh=Range.Mesh.Get())
            {
                Mesh->SetWorldPositionOffsetDisableDistance(Range.Wind);
                if(Range.End>0)
                {
                    if(auto* Group=Cast<UInstancedStaticMeshComponent>(Mesh))
                        Group->SetCullDistances(Range.Start,Range.End);
                }
            }
        }
        AuthoredRanges.Empty();
        return;
    }
    // Only the surveyed lawn clumps get the shorter distance. Mixed beds
    // have a larger silhouette. Keep custom short ranges and unlimited groups.
    const bool bLawn=!bTrees&&(SurveyId.ToString().StartsWith(TEXT("Fin_Blades_"))||
                               SurveyId.ToString().StartsWith(TEXT("Fin_Meadow_")));
    const int32 EndCm=bLawn?3500:5200;
    const int32 WindCm=bLawn?1500:2000;
    constexpr int32 TreeWindCm=5600;
    TInlineComponentArray<UStaticMeshComponent*> Statics(this);
    for(auto* Mesh:Statics)
    {
        const int32 Wind=Mesh->GetWorldPositionOffsetDisableDistance();
        if(bTrees)
        {
            // Keep the tree geometry and its shadow outside the wind range.
            if(Wind<=TreeWindCm)continue;
            AuthoredRanges.Add(FVegetationRange{Mesh,Wind});
            Mesh->SetWorldPositionOffsetDisableDistance(TreeWindCm);
            continue;
        }
        auto* Group=Cast<UInstancedStaticMeshComponent>(Mesh);
        if(!Group)continue;
        int32 Start,End;
        Group->GetCullDistances(Start,End);
        if(End<=EndCm)continue;
        bool bLeaf=false;
        for(int32 Slot=0;Slot<Group->GetNumMaterials();++Slot)
        {
            const auto* Material=Group->GetMaterial(Slot);
            if(!Material){bLeaf=false;break;}
            if(Material->GetFName()==TEXT("M_Leaf"))bLeaf=true;
            else if(Material->GetFName()!=TEXT("M_Solid")){bLeaf=false;break;}
        }
        if(!bLeaf)continue;
        AuthoredRanges.Add(FVegetationRange{Mesh,Wind,Start,End});
        Group->SetCullDistances(FMath::Min(Start,EndCm*82/100),EndCm);
        if(!Wind||Wind>WindCm)Group->SetWorldPositionOffsetDisableDistance(WindCm);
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
