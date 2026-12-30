#pragma once
#include "CoreMinimal.h"

// Vehicles drawn by an existing pawn instead of Runway's reference roadster.
// Values in the unscaled frame from ThamesCycles102 or equivalent owner.
// No references to simulation state are passed to animation workers.
struct FChassis198
{
    bool bExternal=false;
    FVector Scale=FVector(.961,.965,1.);
    FVector Pivot=FVector(0.,42.,87.);
    FVector Crank=FVector(0.,5.,30.5);
    FVector GripA=FVector(19.,38.,105.3);
    FVector GripB=FVector(29.7,31.7,105.);
    FVector ClampPoint=FVector(0.,42.65,103.1); // scaled, relative to the saddle height adjustment
    double Rise=0.;
    bool Valid() const {
        return !bExternal||(!ClampPoint.ContainsNaN()&&!Scale.ContainsNaN()&&!Pivot.ContainsNaN()&&!Crank.ContainsNaN()&&!GripA.ContainsNaN()&&!GripB.ContainsNaN()
            &&Scale.GetMin()>.01&&Scale.GetMax()<=2.&&FMath::IsFinite(Rise)&&FMath::Abs(Rise)<=32.&&GripB.X>GripA.X);
    }
    FVector Pin(double S,double Angle)const{
        return Scale*(Crank+FVector(14.8*S,16.6*S*FMath::Sin(Angle),16.6*S*FMath::Cos(Angle)));
    }
    FVector Wrist(double S,const FQuat& Turn,const FVector& Stock,FQuat& WristTurn)const{
        // Both local rails point to positive X. Rotation is measured from the
        // city grip's own orthonormal frame, not an arbitrary global axis.
        const FVector Side(S,1.,1.);
        const FVector Mid=Scale*Side*((GripA+GripB)*.5);
        const FVector Base=Scale*Side*FVector(24.35,34.85,105.15);
        const FQuat Q0=FRotationMatrix::MakeFromXZ(Scale*Side*FVector(10.7,-6.3,-.3)*S,FVector::UpVector).ToQuat();
        const FQuat Q1=FRotationMatrix::MakeFromXZ(Scale*Side*(GripB-GripA)*S,FVector::UpVector).ToQuat();
        WristTurn=(Q1*Q0.Inverse()).GetNormalized();
        return Scale*(Pivot-Turn.RotateVector(Pivot))+Turn.RotateVector(Mid+WristTurn.RotateVector(Stock-Base));
    }
};
