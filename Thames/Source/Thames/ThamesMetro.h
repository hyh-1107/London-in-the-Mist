#pragma once
#include "CoreMinimal.h"
#include "Engine/StreamableManager.h"

struct FMinimalViewInfo;
class FJsonObject;
class APlayerController;
class AThamesWalker;
class UStaticMesh;
class USceneComponent;
class UPointLightComponent;
struct FThamesMetro
{
    // Metres throughout the service. X is the train axis and Y runs from the entrance to the track.
    struct FFrame
    {
        FVector P=FVector::ZeroVector;
        double A=0.;
        FVector Place(double X=0.,double Y=0.,double Z=0.) const;
        FVector Project(const FVector& World) const;
        FTransform Transform(double X=0.,double Y=0.,double Z=0.,double Angle=0.) const;
        FFrame Offset(double X,double Y,double Z=0.,double Angle=0.) const;
    };
    struct FHub
    {
        FFrame Gate;
        double Start=0,Run=0,Rise=0,Width=0,Pitch=0,Half=0;
        int32 Count=0;
        TArray<double> Holes;
        double Span[2]={};
        FFrame Stations[3];
    };
    struct FInstance
    {
        TSoftObjectPtr<UStaticMesh> Asset;
        TArray<FTransform> Poses;
    };
    using FNode=TWeakObjectPtr<USceneComponent>;
    enum class EStep:uint8 { Street, Tap, Paid, Down, Platform, Enter, Car, Leave, Link, Up, Exit };
    enum class ERun:uint8 { Off, Approach, Opening, At, Closing, Passing, Road, Gap, Return };
    FHub Hubs[2];
    TMap<FString,TArray<FInstance>> Library;
    TArray<FSoftObjectPath> Paths;
    TSharedPtr<FStreamableHandle> Request;
    TArray<FNode> Nodes;
    TArray<TWeakObjectPtr<UPointLightComponent>> Lamps;
    FNode Barrier[2],Blades[2][5][2],Train[2],Doors[2][2],Bore[2],Rooms[2][3],Boards[2][2],Transfer;
    AThamesWalker* Walker=nullptr;
    EStep Step=EStep::Street;
    ERun Run=ERun::Off;
    bool Ready=false,Failed=false,Seated=false,HoldSeat=false,Fast=false,Action=false;
    int32 Hub=0,Stop=0,Direction=1,Lane=2,Other=-1;
    int32 Stand=0,SeatSide=1;
    double Timer=0.,Clock=0.,Rolling=0.,Velocity=0.,Door=0.,Wing=0.,Idle=0.,Rate=0.,Rest=0.;
    double MX=0.,MY=0.,X=0.,Y=0.,Z=0.,FromX=0.,FromY=0.,GoalX=0.,GoalY=0.,Turn=0.,SeatLevel=0.;
    double Hand=0.,ApproachTime=0.,Section=0.,Offset=0.,Chime=0.,GateBeep=0.;
    FFrame CabFrame;
    FVector Eye=FVector::ZeroVector;
    int32 LastLit=-9,LastKind=-9;
    bool Plan=false;
    bool IsPaused()const;
    double Pace=0.,Tread=0.,Dip=0.;
    bool Open(AThamesWalker& P,const TSharedPtr<FJsonObject>& Info);
    void Poll(double dt);
    void Shutdown();
    bool Active()const{return Step!=EStep::Street;}
    bool Near(int32& Id,FVector& Local)const;
    bool Use();
    void Control(APlayerController* PC);
    void Sim(double dt);
    void View(FMinimalViewInfo& Out)const;
    FString Prompt()const;
    FString Caption()const;
    FString Status()const;
    FString Data()const;
    double Progress()const;
    double Volume()const;
    bool Track(int32 Index)const;
    void Assemble();
    void Clear();
    USceneComponent* Node(USceneComponent* Parent=nullptr);
    void Place(USceneComponent* Root,const FString& Group,const TArray<FTransform>& Poses,float Cull=0.f);
    void Light(int32 i,const FVector& P,float Watts,float Radius,const FLinearColor& C);
    void Lights();
    void Arrange();
    void Subgrade(bool Enable);
    bool Below=false;
    TArray<TWeakObjectPtr<UPrimitiveComponent>> SubgradeFaces;
    void StopAt(int32 Index,bool bOut=true);
    void TrainTime(double dt);
    void Slide(double dt);
    void Enter(EStep Next);
    void SetCamera(double dt);
    void AtPlatform(double dt);
    void InCar(double dt);
    void Alight();
    void CloseTrip();
    void LeaveForTravel();
    // Requested rail speed persists for one journey, including the line change.
    int32 RideSpeed=1;
    bool bExitPhone100=false;
    double TrainRate()const;
    double TravelRemaining()const;
    double DwellSeconds()const;
    FString Timing()const;
    FString GuideTo(double TargetX,double TargetY,const TCHAR* Target)const;
    void StreamTo(int32 Index);
    bool HasFloor(int32 Index,FVector& Position)const;
    double Slot(double x,int32& Car,int32& K,double& Local)const;
    FVector2D Motion(double dt)const;
    double Aim()const;
    void Aim(double Target,double Speed);
};
