#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ThamesDistrict.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UTextureCube;
class UMaterialParameterCollection;

/** No references to actors in other cells. The source rows are listed in build/<pass>/crosswalk.csv. */
UCLASS()
class THAMES_API AThamesDistrict : public AActor
{
    GENERATED_BODY()
public:
    AThamesDistrict();
    UPROPERTY(EditAnywhere, Category="London")
    FName Layer;
    UPROPERTY(VisibleAnywhere, Category="London")
    FIntPoint Cell;
    UPROPERTY(VisibleAnywhere, Category="London")
    FName SurveyId;
    virtual void BeginPlay() override;
    void SetWalkVegetation(bool bEnable);
private:
    struct FVegetationRange
    {
        TWeakObjectPtr<UStaticMeshComponent> Mesh;
        int32 Wind=0,Start=0,End=0;
    };
    TArray<FVegetationRange> AuthoredRanges;
    bool bWalkVegetation=false;
};

/** Soft references allow the cooker to discover resources without loading every moving model at startup. */
UCLASS()
class THAMES_API AThamesBindings : public AActor
{
    GENERATED_BODY()
public:
    AThamesBindings();
    UPROPERTY(EditAnywhere, Category="London")
    TArray<TSoftObjectPtr<UStaticMesh>> Movables;
    UPROPERTY(EditAnywhere, Category="London")
    TArray<TSoftObjectPtr<UTextureCube>> WeatherSkies;
    UPROPERTY(EditAnywhere, Category="London")
    TObjectPtr<UMaterialParameterCollection> Clock;
    UPROPERTY(EditAnywhere, Category="London")
    bool bPreviewDistricts = false;
    UPROPERTY(EditAnywhere, Category="London|Streaming",meta=(ClampMin=0, ClampMax=160))
    float PrefetchMetres = 44.f;
    UPROPERTY(EditAnywhere, Category="London|Streaming",meta=(ClampMin=0, ClampMax=80))
    float RetentionMetres = 24.f;
};
