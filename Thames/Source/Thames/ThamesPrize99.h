#pragma once
#include "ThamesInk.h"
#include "ThamesRibbon98.h"

// Common symbols for offers, track objects, inventory and collection feedback.
// Drawn in logical HUD units, including on displays with fractional scale.
namespace ThamesPrize99 {
inline void Symbol(FThamesInk& D,ThamesCircuit96::EGift98 K,FVector2D P,double R,uint32 Tint,float Opacity=1.f)
{
    using ThamesCircuit96::EGift98;
    auto L=[&](double X,double Y,double U,double V,float W=.145f){
        D.Line(P.X+X*R,P.Y+Y*R,P.X+U*R,P.Y+V*R,Tint,FMath::Max(1.12f,float(R*W)),Opacity);
    };
    auto Pin=[&](double X,double Y,double Size){D.Dot(P.X+R*X,P.Y+R*Y,R*Size,Tint,Opacity);};
    switch(K){
    case EGift98::Gust:
        for(double X:{-.77,-.15,.47}){L(X,-.64,X+.42,0,.22f);L(X+.42,0,X,.64,.22f);}break;
    case EGift98::Wing:
        for(double S:{-1.,1.}){L(0,.65,S*.24,-.25);L(S*.23,-.23,S*.94,-.57);
            L(.96*S,-.61,.57*S,.15);L(.57*S,.15,S*.26,.34);L(.67*S,-.18,S*.32,.01,.09f);}break;
    case EGift98::Grip:
        for(double S:{-1.,1.}){L(S*.65,-.68,S*.84,-.25);L(.84*S,-.25,.5*S,.65);
            L(.5*S,.65,.26*S,.73);L(.26*S,.73,.08*S,.47);L(.15*S,-.66,.33*S,-.21);}break;
    case EGift98::Cell:
        L(.19,-.89,-.51,.11,.26f);L(-.5,.11,.47,-.12,.23f);L(.47,-.12,-.24,.91,.25f);break;
    case EGift98::Pull:
        for(double S:{-1.,1.}){L(.57*S,-.76,.57*S,.31,.28f);L(.57*S,.3,.31*S,.68,.25f);
            L(.31*S,.68,0,.76,.25f);L(.57*S,-.92,.57*S,-.79,.28f);}break;
    case EGift98::Echo:
        for(double X:{-.85,.08}){L(X+.59,-.72,X,.05);L(X,.05,X+.55,-.04);L(X+.55,-.04,X+.05,.69);}break;
    case EGift98::Wave:
        L(-1,0,-.53,0);L(-.53,0,-.28,-.72);L(-.28,-.72,.06,.8);L(.06,.8,.39,-.4);
        L(.39,-.4,.55,0);L(.55,0,1,0);break;
    case EGift98::Wake:
        for(int J=-1;J<2;++J){const double Q=.5*J;L(-.93,Q,-.36,Q);L(-.36,Q,.12,Q-.21);L(.12,Q-.21,.9,Q-.21);}break;
    case EGift98::Spring:
        L(-.73,.8,.73,.8);L(-.54,.53,.54,.28);L(.54,.28,-.54,.04);L(-.54,.04,.57,-.2);
        L(0,-.34,0,-.95);L(-.4,-.54,0,-.94);L(.4,-.54,0,-.94);break;
    case EGift98::Guard:
        for(double S:{-1.,1.}){L(0,-.79,.72*S,-.59);L(.72*S,-.59,.6*S,.36);L(.6*S,.36,0,.89);}
        L(0,-.54,0,.49,.25f);break;
    case EGift98::Combo:
        for(int J=0;J<8;++J){const double A=2.*UE_DOUBLE_PI*J/8.;
            L(.24*FMath::Cos(A),.24*FMath::Sin(A),(J%2?.97:.72)*FMath::Cos(A),(J%2?.97:.72)*FMath::Sin(A));}
        Pin(0,0,.19);break;
    case EGift98::Cache:
        for(double S:{-1.,1.}){L(-.77*S,-.48,0,-.83);L(0,-.07,.77*S,-.48);L(.77*S,-.48,.77*S,.46);L(.77*S,.46,0,.88);}
        L(0,-.07,0,.88);L(-.39,-.69,.38,-.3);L(.38,-.3,.38,.17);break;
    default:L(-.57,0,.57,0);L(0,-.57,0,.57);break;
    }
}
inline void Receipt(FThamesInk& D,const ThamesCircuit96::FExtras98& F,double X,double Y){
    using namespace ThamesCircuit96;
    if(F.Pop99<=0.)return;
    const uint32 Color99=GiftHue99(F.Picked99);
    const double U=1.-FMath::Clamp(F.Pop99/.84,0.,1.);
    const FVector2D Start(D.X*F.Capture99.X,D.Y*F.Capture99.Y),End(X+(F.bExtraPickup99?199.:0.),Y);
    auto Path=[&](double S){return FMath::Lerp(Start,End,S*S*(3.-2.*S))+FVector2D(65.,-142.)*FMath::Sin(S*UE_DOUBLE_PI);};
    for(int I=0;I<11;++I){
        const double Phase=I*2.39996;
        const double T=FMath::Min(1.,U*2.27);
        const FVector2D Ray(FMath::Cos(Phase),FMath::Sin(Phase));
        const auto A=Start+Ray*((29.+5.*(I%3))*T),B=A+Ray*(31.*(1.-T));
        if(T<1.)D.Line(A.X,A.Y,B.X,B.Y,Color99,2.7f,float(1.-T));
    }
    for(int J=0;J<7;++J){
        const auto A=Path(FMath::Max(0.,U-.041*J)),B=Path(FMath::Max(0.,U-.041*(J+1)));
        D.Line(A.X,A.Y,B.X,B.Y,Color99,4.5f-J*.53f,(7-J)*.07f);
    }
    const auto P=Path(U);
    const double R=14.+7.*FMath::Sin(U*UE_DOUBLE_PI);
    D.Round(P.X-R-5.,P.Y-R-5.,R*2.+10.,R*2.+10.,6.,0x0B1E29,.953f);
    Symbol(D,F.Picked99,P,R,Color99);
}
}
