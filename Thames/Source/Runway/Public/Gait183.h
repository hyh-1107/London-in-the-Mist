#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Animation/AnimInstance.h"
#include "Sample198.h"
#include "Gait183.generated.h"

class UAnimSequence;
class UJourney198;
class UOptic198;
class UTravel198;
class UStaticMeshComponent;
class USkeletalMeshComponent;

UENUM(BlueprintType)
enum class ECadence183 : uint8 { Stand,Walk,Run,Cycle };

UCLASS(Transient,NotBlueprintable)
class RUNWAY_API UStride183 : public UAnimInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Takes;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> JourneySequence;
    FTransitPose198 LivePose;
    int32 Resident199=INDEX_NONE;
    float Grip199[2]={0.f,0.f};
    double SampleTime=0.;
    float Phase=0.f;
    float Walking=0.f;
    float Running=0.f;
    float Riding=0.f;
    float Breath=0.f;
    FVector RootDelta[2]={FVector::ZeroVector,FVector::ZeroVector};
    bool bFemale=false;
    float ElapsedFrame=0,DistanceStep=0,Loading=0;
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};

UCLASS(BlueprintType, Blueprintable)
class RUNWAY_API AWalkStudy183 : public AActor
{
    GENERATED_BODY()
public:
    AWalkStudy183();
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Fitting") TObjectPtr<UTravel198> MotionDriver;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Fitting") TObjectPtr<UOptic198> Sight;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Journey",meta=(ClampMin=1,ClampMax=4)) int32 CastNumber=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Journey") bool bUseJourney=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Journey") bool bTravel=true;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Transient,Category="Journey") TObjectPtr<UJourney198> Journey;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Transient,Category="Journey") float Cursor=0;
    UFUNCTION(BlueprintCallable,Category="Journey") bool AtFrame(float Frame);
    UFUNCTION(BlueprintCallable,Category="Journey") bool LoadJourney();
    UFUNCTION(BlueprintPure,Category="Journey") FString CastId() const;
    FTransform StudyOrigin=FTransform::Identity;
    float Current[24]={};
    void ShapeCloth(const float* X);
    void BicycleAt(const FVector& Offset,double Turn,double Wheel,double LeanAngle,double Steer=0.);
    void RefreshStudy(float Delta);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Fitting") bool bFinch=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Fitting") ECadence183 Mode=ECadence183::Walk;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Fitting",meta=(ClampMin=0,ClampMax=1)) float StartPhase=.06f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Fitting",meta=(ClampMin=0,ClampMax=2)) float Rate=1.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Fitting") bool bPlay=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Fitting") bool bShowBike=true;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Fitting") TObjectPtr<USkeletalMeshComponent> Jacket;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Fitting") TArray<TObjectPtr<USkeletalMeshComponent>> Ensemble;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Fitting") TArray<TObjectPtr<UStaticMeshComponent>> Bicycle;
    TArray<FString> Threads104;
    UFUNCTION(BlueprintCallable,Category="Fitting") void Seek(ECadence183 Motion,float NormalizedTime);
    UFUNCTION(BlueprintCallable,Category="Fitting") void StepStudy(float DeltaSeconds);
    UFUNCTION(BlueprintPure, Category="Fitting") float PhaseNow()const{return Phase;}
    UFUNCTION(BlueprintPure, Category="Fitting") float StudySpeed()const;
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    bool Ready() const;
    void ResetStudy(){Elapsed=0;Seek(ECadence183::Stand,0);}
    void Mix(float At,float Walking,float Running,bool bCycling,float Breath,float Blink,float Delta=0);
    bool Fit();
private:
    UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Clips;
    float Phase=0.f,Elapsed=0.f,Moving=0.f,Fast=0.f;
    bool Riding=false,Complete=false;
    FVector Hold[2]={FVector::ZeroVector,FVector::ZeroVector};
    struct FOff {
        bool Releasing=false;
        float Elapsed=0.f,Duration=0.f,Height=0.f;
        FVector Initial=FVector::ZeroVector,Speed=FVector::ZeroVector;
    };
    FOff Relieve[2];
    float BrakeTime=.525f,PaceOffset=0.f,BrakeLoad=0.f;
    void BikePhase(float At,bool Pedalling);
};
