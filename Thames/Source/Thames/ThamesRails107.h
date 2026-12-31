#pragma once
#include "CoreMinimal.h"
#include "ThamesCycles102.h"

namespace ThamesCircuit96
{
    struct FEdge107 {
        FVector A,B;
        double Half,High;
        int32 Tag;
    };
    struct FTouch107 {
        FVector Normal=FVector::ZeroVector;
        double T=1.;
        int32 Id=0;
        int32 Part=0;
    };
    // Built from the same finite pieces which are drawn. No projected route
    // width, navigator distance or camera parameter participates in collision.
    struct FRails107 {
        TArray<FEdge107> Segments;
        TMap<FIntPoint,TArray<int32>> Cells;
        void Reset(){Segments.Reset();Cells.Reset();}
        void Add(FVector A,FVector B,double Half,double High,int32 Tag);
        FTouch107 Sweep(const FVector& At,const FVector& Dir,const FVector& Travel,int Model)const;
    };
}
