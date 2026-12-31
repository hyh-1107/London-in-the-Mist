#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ThamesDistrict.generated.h"

class UStaticMesh;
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
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    void CourseClear107(uint8 Mask107);
private:
    struct FParked107 {
        TWeakObjectPtr<class UStaticMeshComponent> Unit;
        int32 Instance=INDEX_NONE;
        FTransform Pose=FTransform::Identity;
        ECollisionEnabled::Type Collision=ECollisionEnabled::NoCollision;
        bool Hidden=false;
    };
    TArray<FParked107> Parked107;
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
