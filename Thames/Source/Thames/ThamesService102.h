#pragma once
#include "CoreMinimal.h"
#include "ThamesCycle.h"

struct FThamesTune102
{
    int32 Colour=0,Ratio=1,Response=1,Damping=1;
    int32 Code()const{return Colour+Ratio*4+Response*12+Damping*36;}
    void Read(int32 V){
        if(V<0||V>=108){*this=FThamesTune102();return;}
        Colour=V%4;Ratio=(V/4)%3;Response=(V/12)%3;Damping=(V/36)%3;
    }
    void Apply(FThamesCycle& R)const{
        R.Livery102=Colour;R.Drive.Ratio102=Ratio;R.Response102=Response;R.Damping102=Damping;
    }
};
struct FThamesGarage102
{
    FThamesTune102 Slots[ThamesCycles102::Count];
    FThamesCycle Exhibit;
    FVector Base=FVector::ZeroVector;
    FVector2D Drag=FVector2D::ZeroVector;
    double Angle=0.,Pitch=0.,Zoom=0.,Aim=0.,Tilt=0.,Focal=0.,Energy=1.;
    int32 Row=0,Last=-1;
    bool bDrag=false,bClean=false;
    TWeakObjectPtr<class UProceduralMeshComponent> Plinth;
    TWeakObjectPtr<class UProceduralMeshComponent> Mat;
    TWeakObjectPtr<class UPointLightComponent> Fill[3];
    void Stage(AActor* Owner);
    void Release();
    void ResetView(){Angle=Aim=22.;Pitch=Tilt=7.;Zoom=Focal=0.;}
    void Fit(int32 Index,int32 Step);
    const TCHAR* Name(int32 Index)const;
    const TCHAR* Description(int32 Index)const;
    const TCHAR* Spec(int32 Index)const;
};
