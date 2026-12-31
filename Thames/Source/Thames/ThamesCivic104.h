#pragma once
// City 104. An address is geometry (knots on real floors) and an activity;
// only the people in the local budget get an actual skeletal component.
#include "CoreMinimal.h"
#include "Engine/StreamableManager.h"
#include "ThamesPeople104.inl"
struct FThamesLife;
class UPoseableMeshComponent;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class USkeletalMesh;
class UTexture2D;
class AThamesBindings;
namespace City104
{
    struct FCall
    {
        Act Job=Act::Walk;
        uint8 Body=0;
        Item Object=Item::None;
        uint8 Rules=0;
        int32 Address=-1, Seed=0, Signal105=-1;
        float Period=0,Offset=0,Face=0,Height=1,Value=0;
        FVector Aim=FVector::ZeroVector;
        int32 First=0,N=0;
        float Length=0;
        int32 Seen=-1;
        Area Family() const{return Area(Address/10000);}
        int32 Number() const{return Address%10000;}
        bool Inside() const{return (Rules&Inner)!=0;}
    };
    struct FMark {FVector3f At;float AtCm;};
    struct FPlay
    {
        FVector Origin=FVector::ZeroVector, Aim=FVector::ZeroVector, Prop=FVector::ZeroVector;
        double Face=0,Gait=0,Velocity=0,Phase=0,Clock=0;
        double Sit=0,Jump=0,Lean=0,Climb=0,Work=0,Chat=0,Reach=0,Look=0,Focus=0,Yield=0;
        double Bounce=0;
        bool bInAir=false,bHold=true,bShow=true,bReversed=false,bOpenAir=false;
        uint8 Hand=0;
        Item Thing=Item::None;
    };
    struct FSpot {int32 Key=INDEX_NONE;FPlay Frame;double Score=0,Range=0;};
    struct FWalker
    {
        TWeakObjectPtr<UPoseableMeshComponent> Mesh;
        TWeakObjectPtr<UStaticMeshComponent> Hand,Second;
        uint8 Model=255;
        int32 Last=-1,Color=-1,Attached=-1,Hidden=-1;
        double Due=-1,Yaw=0,Wait=0,Weight=0,NextEvent=0,WasSeen=-1;
        float Scale=1;
        FVector Position=FVector::ZeroVector,Motion=FVector::ZeroVector,LastShown=FVector::ZeroVector;
        bool bLive=false,Shade=false;
        FTransform Socket=FTransform::Identity,Other=FTransform::Identity;
        Item Prop=Item::None,Accessory=Item::None;
        void Rest();
        void Destroy();
        bool Prepare(AThamesBindings* Owner,USkeletalMesh* Shape,UTexture2D* Texture,const FCall& Spec);
        void Perform(const FCall& Spec,const FPlay& Play,const FTransform& Root,double Dist);
    };
    struct FVoice
    {
        FVector Pos=FVector::ZeroVector;uint8 Kind=0,Weight=0;uint16 ID=0;int32 Cue=0;
    };
}
struct FThamesQuarter104
{
    TArray<City104::FCall> Schedule;
    TArray<City104::FMark> Knots;
    TMap<FIntPoint,TArray<int32>> Cells;
    TArray<int32> List,Global;
    TArray<City104::FSpot> Priority;
    TArray<City104::FWalker> Ensemble;
    TArray<City104::FVoice> Hearing;
    TSharedPtr<FStreamableHandle> Uniforms[20],Skin,Goods;
    TWeakObjectPtr<USkeletalMesh> Suits[20];
    TWeakObjectPtr<UTexture2D> Faces[6];
    TWeakObjectPtr<UStaticMesh> Objects[int32(City104::Item::Max)];
    double Previous=0,Time=0,Refresh=-1,NextProbe=0,LastScene=-1;
    FVector LastEye=FVector::ZeroVector;
    int32 Stamp=0,Playing=0,Started=0,Changes=0,Flash=0,Watch=-1;
    int32 Density=24;
    bool bWatch=false,bLoaded=false,bFailure=false,bFigures=false,bPaused=false;
    void Open(FThamesLife& Life);
    void Stop();
    void Close();
    void Tick(FThamesLife& Life,const FVector& View,double Dt);
    void Sample(const City104::FCall& Spec,City104::FPlay& Play,const FThamesLife& Life,double Clock) const;
    void Walk(const City104::FCall& Spec,double Position,City104::FPlay& Play,bool Reverse=false)const;
    void Scan(FThamesLife& Life,const FVector& Eye);
    void Show(FThamesLife& Life,const FVector& Eye,double Dt);
    void Dress(City104::FWalker& Person,AThamesBindings* Owner);
    bool Ready(int32 Index,int& NewRequests);
};
