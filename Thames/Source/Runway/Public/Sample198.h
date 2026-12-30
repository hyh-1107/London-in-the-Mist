#pragma once
#include "CoreMinimal.h"
#include "Chassis198.h"

// Value-only snapshot passed onto the animation proxy. Actor and controller state
// must only be read on the game thread. One panel is one time in the resident's
// UE sequence, addressed by travel phase rather than replay time.
struct FSample198
{
    float Frame=0,Weight=0;
};
// Measured interactions in model space. Only plain values cross the animation thread boundary.
struct FCityCue104
{
    float Seat=0.f, Phone=0.f, Canopy=0.f, Tap=0.f;
    float Flight=0.f, AirSpeed=0.f, Fall=0.f, Rise=0.f;
    float Jump=0.f, Trick=0.f, Phase=0.f;
    float CompactRun=0.f;
    int32 Gesture=0, Stunt=0;
    bool Active()const{return Seat+Phone+Canopy+Flight+Fall+Trick+Jump+CompactRun>.0001f;}
};
struct FTransitPose198
{
    FChassis198 Kit;
    FCityCue104 City;
    double ShiftZ=0.;
    float Hold[2]={0.f,0.f},EaseBack=0.f;
    FSample198 Pieces[8]={};
    int32 Count=0;
    bool bGround=false,bReset=false;
    float Steering=0.f,Handle=0.f,Pedal=0.f;
    float Crank=0.f,Bank=0.f,Breath=0.f,Incline=0.f;
    float Look=0.f,Glance=0.f,Roll=0.f,Lean=0.f;
    float StepTurn=0.f,Lateral=0.f,Pressure=0.f;
    FVector Offset=FVector::ZeroVector;
    float DrapeX=0.f,DrapeY=0.f,DrapeZ=0.f;
    float Lift=0.f;
    float Support[2]={0,0};
    FQuat FloorTilt[2]={FQuat::Identity,FQuat::Identity};
};
