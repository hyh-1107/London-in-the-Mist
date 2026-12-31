#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Chassis198.h"
#include "Sample198.h"
#include "Travel198.generated.h"

class UJourney198;
class AWalkStudy183;

// All distances are centimetres. Facing is world yaw (+X = 0), look angles
// relative to the body. World-space sole normals and signed heights are optional.
// CrankRadians and WheelRadians follow actual vehicle simulation independently.
USTRUCT(BlueprintType)
struct RUNWAY_API FDrive198
{
    GENERATED_BODY()
    FCityCue104 City;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float Delta=1.f/60.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") bool bReset=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") FVector Ground=FVector::ZeroVector;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float Facing=90.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") FVector Velocity=FVector::ZeroVector;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float LookYaw=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float LookPitch=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float Air=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float Landing=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float FloorL=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float FloorR=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") FVector NormalL=FVector::UpVector;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") FVector NormalR=FVector::UpVector;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") bool bOnBike=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") bool bShowTransfer=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") bool bFootDown=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") bool bPedalling=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") bool bBoost=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") bool bBraking=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float BikeSpeed=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float CrankRadians=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float WheelRadians=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float SteerDegrees=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float RollDegrees=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float GradeDegrees=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float PedalLoad=0.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float SeatShock=0.f;
    // Optional world-space parking spot. When supplied the transfer is locked to
    // the vehicle while the game remains responsible for a safe host position.
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") bool bParked=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") FVector ParkedGround=FVector::ZeroVector;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Transit") float ParkedFacing=90.f;
    FChassis198 Kit;
    bool Valid() const;
};

struct FOrbit198
{
    int Begin=0,End=0,Channel=17;
    float From=0,Overlap=0;
    bool Init(const UJourney198& J,int Number);
    float Locate(const UJourney198& J,float Value)const;
};
UCLASS(BlueprintType,ClassGroup="Thames")
class RUNWAY_API UTravel198 : public UActorComponent
{
    GENERATED_BODY()
public:
    UTravel198();
    // Drive once per pawn step; no movement, trace or input is consumed by this layer.
    UFUNCTION(BlueprintCallable,Category="Transit") bool Drive(const FDrive198& Input);
    UFUNCTION(BlueprintCallable,Category="Transit") void Reset();
    UFUNCTION(BlueprintPure,Category="Transit") bool InTransfer()const{return Crossing>0.f&&Crossing<1.f;}
    UFUNCTION(BlueprintPure,Category="Transit") float OnBike()const{return Crossing;}
    UFUNCTION(BlueprintPure,Category="Transit") float PedalAngle()const{return Crank;}
    UFUNCTION(BlueprintPure,Category="Transit") float Load()const{return Stood;}
    UFUNCTION(BlueprintPure,Category="Transit") float WalkingPhase()const{return Phase;}
    UFUNCTION(BlueprintPure,Category="Transit") float FootDown()const{return Stop;}
    // Final skinned shoe envelope relative to each animated support, in cm.
    bool ShoePair107(TArrayView<const FTransform> Pose,bool Female,float* Out)const;
    bool Live()const{return bValid;}
    const FTransform& VehicleLocal()const{return Vehicle;}
    float ForkDegrees()const{return Steer;}
    double LiftCm()const{return Lift;}
    FVector BarCentre()const{return ClampPoint;}
private:
    FTransform Vehicle=FTransform::Identity;
    double Lift=0.;
    int32 PrevExpression104=0;
    FVector ClampPoint=FVector(0.,42.65,103.1);
    UPROPERTY(Transient) TObjectPtr<UJourney198> Cached;
    FOrbit198 Loop[4];
    bool bValid=false,bLeaving=false;
    double Time=0.;
    float Phase=.259f,Go=0.f,Run=0.f,Speed=0.f,Brake=0.f,StepYaw=0.f;
    float Crossing=0.f,Stood=0.f,Stop=0.f,Steer=0.f,Roll=0.f;
    float Crank=0.f,LastInput=0.f,Wheel=0.f,Shift=0.f;
    float FitHeight[2]={};
    FQuat FitNormals[2]={FQuat::Identity,FQuat::Identity};
    FVector Spring=FVector::ZeroVector,SpringRate=FVector::ZeroVector,Prior=FVector::ZeroVector;
    float Breeze=0.f,Air=0.f,Tuck=0.f;
};
