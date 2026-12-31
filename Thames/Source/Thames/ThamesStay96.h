#pragma once
#include "CoreMinimal.h"

// In-world activities. Coordinates use the same north, east and up in cm as the walker.
namespace ThamesStay96
{
    struct FSpot { FVector P; double Yaw; };
    #include "ThamesSuite96.inl"
    enum class EPlace:uint8 {None,Enter,Leave,Up,Down,Welcome,Change,Rest,Record,Lookout,Tea};
    enum class EPanel:uint8 {None,Coats,Clock,Book,Window,Tea,Ride,Garage};
    struct FState
    {
        EPanel Panel=EPanel::None;
        int32 Choice=0,Original=0;
        // Independent from Choice, which remains the selected course on all four pages.
        int32 Sheet106=0,Bike106=0,Row106=0;
        bool Back106=false;
        bool BikeSheet106() const {return Panel==EPanel::Ride&&Sheet106==3;}
        float Time=0,Orbit=0,Pitch=0;
        bool bThird=false,bTransfer=false;
        FRotator Before=FRotator::ZeroRotator;
        float BeforeFov=73.f;
        FVector2D Shift=FVector2D::ZeroVector;
        FSpot Fallback={{0,0,0},0};
        bool Open() const { return Panel!=EPanel::None; }
        bool Mirror() const { return Panel==EPanel::Coats; }
        bool Paper100() const { return Panel==EPanel::Garage||Panel==EPanel::Ride||Panel==EPanel::Book||Panel==EPanel::Clock; }
    };
    inline FVector Forward(const FSpot& Spot){return FRotator(0.,Spot.Yaw,0.).Vector();}
    inline FVector Right(const FSpot& Spot){return FVector::UpVector^Forward(Spot);}
    inline FVector Room(double X,double Y,double Z=0.)
    {
        return Studio.P-Right(Studio)*((X-.07)*100.)+Forward(Studio)*((5.592-Y)*100.)+FVector(0,0,Z*100.);
    }
    inline bool Inside(const FVector& P,const FSpot& Origin,double FMin,double FMax,double RMin,double RMax)
    {
        const FVector D=P-Origin.P;
        if(FMath::Abs(D.Z)>86.||FMath::Abs(D.X)>889.||FMath::Abs(D.Y)>889.)return false;
        const double F=D|Forward(Origin),R=D|Right(Origin);
        return F>=FMin&&F<=FMax&&R>=RMin&&R<=RMax;
    }
    inline bool Upstairs(const FVector& P){return Inside(P,Studio,-98.,521.,-289.,302.);}
    inline bool Lobby(const FVector& P){return Inside(P,Hall,-133.,534.,-620.,124.);}
    static constexpr int32 Skies[]={2,6,1,3,4,5};
}
