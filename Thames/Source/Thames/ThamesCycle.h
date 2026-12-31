#pragma once
#include "CoreMinimal.h"
#include "ThamesMotion102.h"
#include "ThamesCycles102.h"
class UStaticMesh;
class UStaticMeshComponent;
class AActor;

struct FTread100
{
    double Front=0.,Rear=0.,Grade=0.,Rise=0.,Shock=0.;
    bool bSteps=false;
};
struct FThamesCycle
{
    enum EPart : int32 { Frame, Fork, Rear, Crank, Left, Sleeves, Front, Right, Num };
    TSoftObjectPtr<UStaticMesh> Assets[6];
    TWeakObjectPtr<UStaticMeshComponent> Parts[Num];
    TWeakObjectPtr<class UProceduralMeshComponent> Build99[6];
    double FoilTime99=0.;
    int32 Shape99=-1,Livery102=0,Response102=1,Damping102=1;
    void Detail99(AActor* Owner,const FTransform& Base,const FQuat& Turn,const FVector& Pivot);
    void HideDetail99(bool Destroy);
    bool Active=false,bPedal=false,bBrake=false,bBoost=false;
    double Heading=0,Speed=0,Steer=0,Roll=0,Grade=0,Wheel=0,CrankAngle=0,OrbitAge=0,Effort=0;
    double Support=1.,Nose=0.,AirTrim102=0.,TrickStart99=0.,Flash=0.;
    double Offset100=0.,Tap100=0.,PitchTime100=0.,Stuck100=0.,Rattle100=0.;
    double Front100=0.,Rear100=0.;
    FVector Slip105=FVector::ZeroVector;
    double Skid105=0.,YawKick105=0.,Knock105=0.;
    // Only armed by a completed race. A fresh street input takes the bike back.
    double RunoutBrake106=0.;
    uint32 Impulse105=0;
    int TricksLanded102=0;
    bool Manual=false,Complete=false;
    double Flow99=0.,Rise99=0.,StopHold99=0.,Reverse99=0.,Stunt99=0.,Reward99=0.,ChainTime99=0.,Wheelie99=0.;
    int Trick99=0,LastTrick99=0,Chain99=0;
    const TCHAR* TrickName99() const {
        switch(LastTrick99){
            case 2:return TEXT("侧摆压车");
            case 3:return TEXT("双手展翼");
            case 4:return TEXT("后轮平衡");
            default:return TEXT("平稳落地");
        }
    }
    LondonRide::Handling102 Handling;
    LondonRide::Drive Drive;
    
    FVector OriginAt(const FVector& Ground)const;
    void Request(TArray<FSoftObjectPath>& Paths);
    bool Ready() const;
    void Draw(AActor* Owner,const FVector& Ground,bool Third,bool Show);
    void Hide(bool Destroy=false);
    void Reset();
    FTransform Bar102(int S,bool Female,bool Eye)const;
    FTransform Cockpit102(const FVector& Ground,bool Eye)const;
    double Yoke102(bool Eye)const{return Eye?Steer*.62:Steer;}
    static FVector Scale102(){return FVector(.961,.965,1.);}
    FVector Sole102(int S)const{return Scale102()*Platform(S);}
    FVector Platform(int S)const;
    const ThamesCycles102::FSpec& Size102()const{return ThamesCycles102::Item(Drive.model99);}
    FVector Crank102()const{return {0.,Size102().CrankY,Size102().CrankZ};}
    FVector GripShift102()const{return {0.,0.,Size102().SeatRise};}
    FVector Axis102()const{return FVector(0.,42.,87.)+GripShift102();}
    FVector Center102(bool FrontWheel)const{const auto& M=Size102();return {0.,FrontWheel?M.Front:M.Back,FrontWheel?M.FrontR:M.BackR};}
    FRotator Attitude()const;
};
