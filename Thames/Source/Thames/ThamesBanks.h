#pragma once
#include "CoreMinimal.h"

// All boundaries live in the same local survey as the walk mesh.
// Unreal XY = north/east centimetres. The green bank and outer skirt
// are independent rings. Photography can cross the former but not the latter.
namespace ThamesBanks
{
    bool Contains(const FVector& P,bool Camera=false);
    bool Crosses(const FVector& A,const FVector& B,bool Camera=false);
    FVector Slide(const FVector& A,const FVector& Move,bool Camera=false);
    double EdgeDistanceCM(const FVector& P,double MaxDistance=1500.);
    const TCHAR* Digest();
    TConstArrayView<FVector2D> PhotoOutline();
    bool SelfCheck();
}

