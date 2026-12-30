#pragma once
#include "ThamesVelo102.h"

namespace ThamesMap102
{
    struct FLink102 {int32 E,N,X,Y,Kind;};
#include "ThamesBicycleMap102.inl"
    template<class F>
    inline void Nearby(double E,double N,double Span,const F& Function)
    {
        const double Range=Span+25.;
        const int U=FMath::Max(0,FMath::FloorToInt((E-Range+2304.)/192.));
        const int V=FMath::Min(32,FMath::FloorToInt((E+Range+2304.)/192.));
        const int S=FMath::Max(0,FMath::FloorToInt((N-Range+3264.)/192.));
        const int T=FMath::Min(24,FMath::FloorToInt((N+Range+3264.)/192.));
        for(int Y=S;Y<=T;++Y)for(int X=U;X<=V;++X){
            const int I=Y*33+X;
            for(int J=Index102[I];J<Index102[I+1];++J){
                const auto& Q=Links102[J];
                if(FMath::Abs(.05*(Q.E+Q.X)-E)>Range||FMath::Abs(.05*(Q.N+Q.Y)-N)>Range)continue;
                Function(Q);
            }
        }
    }
    inline void Compass(FThamesInk& D,const FThamesLife& Life,const ThamesCircuit96::FCircuit& C,const FVector& Feet)
    {
        using namespace ThamesVelo102;
        using namespace ThamesCircuit96;
        const auto& B=Life.Rig.Bike;
        const double Radians=FMath::DegreesToRadians(B.Heading);
        const double S=FMath::Sin(Radians),K=FMath::Cos(Radians);
        const double Zoom=1.77-.37*FMath::Clamp((B.Speed-520.)/1650.,0.,1.);
        const double E=Feet.Y*.01,N=Feet.X*.01;
        const bool Timed=C.InMotion();
        const double X=175.,Y=D.Y-164.;
        const FVector2D Centre(X,Y);
        const FVector2D Rider(X,Y+(Timed?37.:0.));
        Shade(D,X,Y,493,402,.76f);
        Shade(D,X,Y,344,304,.35f);
        auto Map=[&](double East,double North){
            const double A=East-E,B1=North-N;
            return Rider+FVector2D(K*A-S*B1,-S*A-K*B1)*Zoom;
        };
        auto World=[&](FVector A){return Map(A.Y*.01,A.X*.01);};
        auto Atten=[&](const FVector2D& P){
            return FMath::Clamp((1.-(P-Centre).SizeSquared()/FMath::Square(127.))*2.36,0.,1.);
        };
        auto Draw=[&](FVector2D A,FVector2D Q,uint32 Tone,double Wide,double Alpha){
            const double W=Atten((A+Q)*.5)*Alpha;
            if(W<.012)return;
            Stroke(D,A.X,A.Y,Q.X,Q.Y,Tone,Wide,W);
        };
        Nearby(E,N,170./Zoom,[&](const FLink102& P){
            const auto A=Map(P.E*.1,P.N*.1),Q=Map(P.X*.1,P.Y*.1);
            if(P.Kind==4)Draw(A,Q,0x89C0EF,2.75,.63);
            else Draw(A,Q,0xFAF5F1,.46+P.Kind*.92,(Timed?.11:.22)+P.Kind*.091);
        });
        if(Timed){
            const auto& F=C.Fx;
            const auto& R=C.Meta();
            const double Lower=-12100./Zoom,Upper=17500./Zoom;
            auto Sample=[&](double Dm,bool Cut,uint32 Mask){
                double P=C.Ahead98(C.Arc,Dm,Cut,Mask);
                if(C.Lap+1==C.Laps)P=FMath::Min(C.Length,P);
                if(!C.Lap)P=FMath::Max(0.,P);
                return World(C.Lane98(Life,P,Cut,Mask));
            };
            // The muted alternate and the selected lane are driven by the same
            // branch mask as the physical tape, including on consecutive forks.
            auto Minor=[&](double Start,double End,bool Cut,uint32 Bit){
                if(Start>C.Arc+Upper*2.5||End<C.Arc+Lower*2.5)return;
                const bool Shortcut=Cut?!F.WantCut:F.WantCut;
                FVector2D A=World(C.Lane98(Life,Start,Shortcut,F.Ways^Bit));
                for(double M=Start+307.;M<End+307.;M+=307.){
                    const auto Q=World(C.Lane98(Life,FMath::Min(M,End),Shortcut,F.Ways^Bit));
                    Draw(A,Q,Sun,2.35,.73);A=Q;
                }
            };
            if(R.Split())Minor(R.Fork,R.Merge,true,0u);
            for(const auto& In:Inside99(C.Course))Minor(In.Start,In.End,false,In.Bit);
            auto A=Sample(Lower,F.WantCut,F.Ways);
            for(double M=Lower+239.;M<Upper;M+=239.){
                const auto Q=Sample(M,F.WantCut,F.Ways);
                if((Q-A).SizeSquared()<82.){
                    Draw(A,Q,Carbon,7.,.76);
                    Draw(A,Q,M<-60.?0x8492A7:0xDAEDFF,M<-60.?2.8:4.65,1.);
                }
                A=Q;
            }
            for(int J=0;J<(C.Format?4:1);++J){
                const auto& Peer=C.Pack[J];
                if(!Peer.Visible)continue;
                const auto Z=World(Peer.Location);
                if(Atten(Z)<.11||(Z-Rider).SizeSquared()<49.)continue;
                D.Dot(Z.X,Z.Y,4.6,Carbon,.95f);D.Dot(Z.X,Z.Y,3.4,C.Format?Sun:Smoke);
            }
        }
        Stamp(D,24,Rider.X,Rider.Y,27,27,Carbon);
        Stamp(D,24,Rider.X,Rider.Y-1.,20.,20.,Signal);
        Cap(D,TEXT("N"),X-123.*S,Y-123.*K,14,Porcelain,1,true);
        const double Scale=Timed?40.:50.;
        D.Box(X-117,Y+130,Zoom*Scale,1.7,Porcelain,.78f);
        D.Box(X-117,Y+126,1.5,5,Porcelain);D.Box(X-117+Zoom*Scale,Y+126,1.5,5,Porcelain);
        Cap(D,Timed?TEXT("40 m"):TEXT("50 m"),X-109+Zoom*Scale,Y+130,12.8,Smoke);
        if(!Timed)Cap(D,TEXT("M   地图"),X+103,Y+130,14.,Porcelain,2,true);
    }
}
