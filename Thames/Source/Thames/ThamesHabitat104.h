#pragma once
#include "CoreMinimal.h"

// Real contacts are generated offline from the same case as the street.
// Rendering shares the dynamic instancing service with transit and pedestrians.
struct FThamesLife;
struct FThamesHabitat104
{
    struct FSpot
    {
        FVector Centre=FVector::ZeroVector;
        double Radius=0.,Start=0.,Period=1.,Angle=0.,Magnitude=1.;
        double Travel=0.,Panic=0.,Heading=0.,Foot=0.,Gate=0.,Stride=0.,Turn=1.;
        int32 First=0,N=0,Tag=-1;
        uint8 Kind=0;
        bool bNear=false,bDrawn=false;
    };
    struct FLead
    {
        FVector Feet=FVector::ZeroVector;
        double Spin=0.,Stride=0.;
        int32 Frame=0;
    };
    TMap<FIntPoint,TArray<int32>> Index;
    TArray<FSpot> Animals;
    TArray<FVector3f> Route;
    TMap<int32,FLead> Leads;
    TArray<int32> Nearby;
    FVector EyeLast=FVector::ZeroVector;
    int32 First=INDEX_NONE,Cycle=0;
    double Clock=0.,Watch=-1.,Cache=-1.;
    bool bActive=false,bStudy=false;
    bool Open(FThamesLife& Life);
    void Tick(FThamesLife& Life,const FVector& Eye,double Dt);
    void Scan(const FVector& Eye);
    FVector Position(const FSpot& Spot,double T) const;
};
