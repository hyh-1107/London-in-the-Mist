#pragma once
#include "ThamesCast102.h"
#include "ThamesService102.h"
#include "ThamesRig.h"
class UPointLightComponent;

struct FThamesFolio102
{
    FThamesCast102 Model;
    FThamesRig Preview;
    FThamesGarage102 Bay;
    FThamesSitter102 Look,Initial;
    TArray<FThamesSitter102> Undo;
    TSharedPtr<FStreamableHandle> Proof104;
    FRandomStream Dice;
    bool Open=false,First=false,Club=false,Hold=false,Strip=false,Dragging=false,NeedsStage=false,bExit=false,bPrepared=false,LockView=false,CastGlass=false;
    int32 Tab=0,Row=0,Step=0,Slot=0,PoseWas=-1,Light=0,Pose=0,View=0,Key=-1,Slide=-1,Hot=-1,PendingCode=0;
    double Age=0.,Angle=0.,Aim=-13.,Pitch=0.,TargetPitch=0.,Lens=.19,Zoom=.19,Release=0.,MessageLeft=0.,Since=.0,Delay=0.,Flash=0.;
    FVector2D Click=FVector2D::ZeroVector;
    FString Message;
    TWeakObjectPtr<UPointLightComponent> Edge,Foot;
    void Reframe(int32 V);
    void Lamps();
    void Close();
    void Mark();
    void Page(int32 I);
    void Apply(int32 I,int32 Value);
    void LookBack();
    int32 Field()const;
    int32 Lines()const;
    void Info(const FString& What,double Duration=1.9);
    void Start(AActor* Owner,const FVector& Base,const FThamesSitter102& P,const FThamesCycle& Cycle);
};
