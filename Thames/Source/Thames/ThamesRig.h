#pragma once
#include "CoreMinimal.h"
#include "ThamesCycle.h"
#include "ThamesCast102.h"

class UPoseableMeshComponent;

// Per traveller, independent of the atlas used by the crowd and rain viewmodel.
struct FThamesRig
{
    TWeakObjectPtr<UPoseableMeshComponent> Body;
    FThamesCast102 Whole,Hands;
    bool bLongCoat102=false,bFrontCamera102=false,bWoman=false,bEye=false,bFixture=false,bStaged=false,bLock=false;
    bool Pinned[2]={};
    FVector Anchors[2]={FVector::ZeroVector,FVector::ZeroVector};
    FVector FootSensor[2]={FVector::ZeroVector,FVector::ZeroVector};
    FVector TrailPin[2]={FVector::ZeroVector,FVector::ZeroVector};
    double FloorAdjust[2]={},StepHeight[2]={},SettlePhase[2]={},Slope[2]={};
    float Direction=0.,StanceYaw102=0.,ReverseW=0.,RestStep=0.,WindUp=0.,PivotW=0.,PivotPhase=0.;
    float TurnSpeed=0.,FootSlip=0.,FootGap=0.,GripGap=0.,CrankGap=0.,TiltHead=0.;
    float HeadTwist=0.,LookAngle=0.,Smile=0.,OpenLip=0.,Shut=0.,Alert=0.;
    float ExpressionA102[4]={};
    uint8 PoseSelector102=0;
    float StudioSpeed=0.,LowPose=0.,Exertion=0.,BodyInertia=0.;
    bool bMeasureFeet=false;
    float Sole107[2]={},StepPhase107=0.f;
    uint8 SoleSource107=0;
    TWeakObjectPtr<class AThamesWalker> Supporter;
    float WalkKey=0.;
    uint32 LoggedKey=0;
    bool Present(FThamesCast102& Model,const FVector& Origin,float Yaw,float Speed,float Delta,float Air,float Land,bool bRain);
    bool Classic103(const FVector& Origin,float Yaw,float Speed,float Delta,float Air,float Land,bool bRain);
    void Release();
    FVector LastOrigin=FVector::ZeroVector;
    float LastYaw=0, Phase=.24f, Clock=0, Drive=0, Run=0, Turn=0;
    float Lift=0, Impact=0, Opening=0, Lean=0, LastSpeed=0, Pace=0;
    float Seat=0, Transfer=0;
    float Hover100=0,Slip100=0,Wind100=0,Plunge100=0,Heave100=0;
    float AirDrive100=0,AirClimb100=0,AirFall100=0;bool bFlying100=false;
    float Phone100=0.,Tap100=0.;
    FTransform Handset100=FTransform::Identity;
    FThamesCycle Bike;
    bool bWasVisible=false;
    void Hide();
    bool Pose(const FVector& Origin,float Yaw,float Speed,float Delta,float Air,float Land,bool bRain);
    FString Sample() const;
};
