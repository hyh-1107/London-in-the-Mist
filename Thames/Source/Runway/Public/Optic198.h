#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Optic198.generated.h"

class AWalkStudy183;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class USceneComponent;
class UPrimitiveComponent;
struct FMinimalViewInfo;

// In local model space +Y is the direction of travel, +X is the rider's left.
// WorldRotation is in the player's world frame. Camera lag is restricted to
// small local translations, never controller inputs or position in the city.
USTRUCT(BlueprintType)
struct RUNWAY_API FOpticInput198
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="View") FRotator WorldRotation=FRotator(0,90,0);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="View") float FOV=92.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="View") float Aspect=16.f/9.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="View") float BobAmount=.66f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="View") float Dt=1.f/60.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="View") float LandingCm=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="View") float Grade=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="View") float HeightCm=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="View") bool bReset=false;
    // When supplied, the caller has already smoothed world movement/steps.
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="View") bool bCustomBase=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="View") FVector ViewBase=FVector::ZeroVector;
    // In rider-local centimetres, the centre of the two contact patches at rest.
    bool bCockpit107=false;
    bool bCompact107=false;
    FVector Grips107=FVector(0.,35.,105.);
};
USTRUCT(BlueprintType)
struct RUNWAY_API FOpticView198
{
    GENERATED_BODY()
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="View") FVector Eye=FVector::ZeroVector;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="View") FRotator Rotation=FRotator::ZeroRotator;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="View") float FOV=92.f;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="View") float LayerFOV=92.f;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="View") float LayerScale=.6f;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="View") float PitchLift=0.f;
    static constexpr float ClipCm=2.2f;
    void Apply(FMinimalViewInfo& Out) const;
};

UCLASS(BlueprintType,ClassGroup="Thames")
class RUNWAY_API UOptic198 : public UActorComponent
{
    GENERATED_BODY()
public:
    UOptic198();
    UFUNCTION(BlueprintCallable,Category="View") bool FirstPerson(const FOpticInput198& Input,FOpticView198& Out);
    // Normalized foreground height only. No dependency on the game's vehicle catalogue.
    bool FrameRider104(const FOpticInput198& Input,FOpticView198& Out,double HighFront);
    UFUNCTION(BlueprintCallable,Category="View") void ExternalView();
    UFUNCTION(BlueprintPure,Category="View") bool IsFirstPerson() const {return bFirst;}
    UFUNCTION(BlueprintCallable,Category="View") bool Prepare();
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Transient,Category="View") TObjectPtr<USceneComponent> NearRoot;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Transient,Category="View") TArray<TObjectPtr<USkeletalMeshComponent>> Body;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Transient,Category="View") TArray<TObjectPtr<UStaticMeshComponent>> Bike;
    // Return the projected pole used by the local view, useful for framing tests.
    FVector LocalPoint(const FVector& In) const;
    void Refit();
private:
    bool bFirst=false,bWarm=false,bLocalBike=false;
    FVector FloatMove=FVector::ZeroVector;
    FString Model;
    void ChangeVisibility(bool Near);
    void UpdateLocalRig(AWalkStudy183& Subject);
};
