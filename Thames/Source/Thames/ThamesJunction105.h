#pragma once
#include "CoreMinimal.h"
#include "ThamesLife.h"
#include "ThamesSignals105.h"

class UProceduralMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
struct FThamesQuarter104;

// One sparse table for the three consumers. Distances and heights read from
// the file are in the same NE centimetres as the motion and collision solvers.
struct FThamesJunction105
{
    using Run=FThamesLife::FRun95;
    using Phase=ThamesSignals105::Phase;
    struct Site
    {
        FVector2D Centre=FVector2D::ZeroVector;
        ThamesSignals105::Plan Clock;
        Phase State;
        TArray<int32> Crossings;
        int32 Invitation=MIN_int32;
        int32 Serial=0;
        double Began=-1.e9;
        double LastWalk=-1.e9;
        bool bWalk=false;
    };
    struct Post
    {
        FVector At=FVector::ZeroVector;
        int32 Kind=0,Link=-1,Arm=0;
        float Face=0,Height=0,Foot=999;
        bool Pedestrian()const{return Foot<361.f;}
        float Radius()const{return Kind==3?16.9f:Kind==4?13.5f:Kind==2?6.3f:8.8f;}
    };
    struct Strip {TArray<FVector> Route;int32 Link=0,Seed=0;};
    struct Gate
    {
        int32 Link=-1,Arm=0;
        float Stop=0.,Extent=0.;
    };
    struct Mark {int32 PostId=0,First=0,Count=0,Mask=0,Colour=0;};
    TArray<Site> Places;
    TArray<Post> Posts;
    TArray<Strip> Strips;
    TArray<TArray<Gate>> Approaches;
    TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Instances;
    TWeakObjectPtr<UProceduralMeshComponent> Details,Display;
    TWeakObjectPtr<UMaterialInterface> Material;
    TArray<int32> District,NearPoles;
    TArray<Mark> Marks;
    TArray<int32> LastPixels;
    TArray<FVector> Points;
    TArray<FVector2D> Lens;
    FVector Last=FVector(1.e9),Feet=FVector(1.e9);
    double Previous=-1.e6,Audit=-1.e6;
    bool bAudit=false;
    int32 Stops=0,StartGuards=0,Invites=0,Balked=0;
    bool Read(FThamesLife& Life);
    bool Open(FThamesLife& Life);
    void Populate(FThamesQuarter104& Town)const;
    void Tick(FThamesLife& Life,const FVector& Eye);
    void Report(FThamesLife& Life)const;
    void Close();
    void Paint(const FVector& Eye,bool Rebuild);
    void Start(Run& R,double Now);
    double Allow(Run& R,double Now);
    bool Holds(const FVector& At,const FVector& Move)const;
    bool Walk(int32 Link,double Time,double Length,int32 Key,double& X,double& Pace,bool& Returning,double& Turn)const;
};
