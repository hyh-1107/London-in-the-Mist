#include "ThamesWalker.h"
#include "ThamesPress100.h"
#include "ThamesStreetDial102.h"
#include "ThamesAtlas.h"
#include "Engine/Canvas.h"
#include "ProceduralMeshComponent.h"

namespace ThamesCircuit96
{
    static constexpr uint32 Paper=0xFCF6E7,Ink=0x0C2231,Fog=0xBED1CF,Token=0xFFCC58,Gleam=0x83DCCD;
    static int32 Hundredths(double Time){return FMath::Max(0,FMath::RoundToInt(Time*100.));}
    static FString Timer(double Time)
    {
        const int32 T=Hundredths(Time);
        return FString::Printf(TEXT("%02d:%02d.%02d"),T/6000,(T/100)%60,T%100);
    }
    // Distinct personal bests and road-dependent medal splits for each chassis.
static int32 Goal99(int32 Track,int32 Chassis,int32 Medal99)
{
    static constexpr float Seconds[][4]={
        {21.4f,20.8f,20.2f,19.4f},{36.3f,34.4f,34.9f,35.2f},
        {86.f,82.f,79.f,77.f},{38.f,35.7f,36.3f,37.5f},
        {36.f,34.2f,34.7f,35.6f},{41.f,38.8f,39.6f,40.9f},
        {28.8f,27.f,27.6f,28.4f},{32.6f,30.3f,31.f,32.2f},
        {115.f,108.f,104.f,102.f},{320.f,307.f,288.f,279.f}
    };
    if(Track<0||Track>=int32(UE_ARRAY_COUNT(Seconds)))return 100*Tour98(Track).Target[Medal99];
    const float Factor=Medal99==2?1.62f:Medal99==1?1.24f:1.f;
    constexpr float Extra102[]={1.19f,.987f,1.12f,.978f};
    const float Base=Chassis>=4&&Chassis<8?Seconds[Track][0]*Extra102[Chassis-4]:Seconds[Track][FMath::Clamp(Chassis,0,3)];
    return FMath::RoundToInt(100.f*Base*Factor);
}
static FString Medal(int32 Track,int32 Chassis,double Time)
    {
        const int32 T=Hundredths(Time);
        return T<=Goal99(Track,Chassis,0)?TEXT("金牌"):T<=Goal99(Track,Chassis,1)?TEXT("银牌"):T<=Goal99(Track,Chassis,2)?TEXT("铜牌"):TEXT("完赛");
    }
    // A single atlas-space projection for the race cue on both maps.
    template<class T>
    static void Trace(const FThamesLife& Life,const FCircuit& Chase,double Step,const T& Draw)
    {
        FVector Prev=Chase.At(Life,0.);
        const int32 Samples=FMath::CeilToInt(Chase.Length/Step);
        for(int32 I=1;I<=Samples;++I)
        {
            double D=I*Chase.Length/Samples;
            FVector P=Chase.At(Life,D);
            Draw(Prev,P,D);
            Prev=P;
        }
    }
    static void Chart(FThamesInk& D,const FThamesLife& Life,const FCircuit& C,double L,double T,double W,double H)
    {
        using namespace ThamesVelo102;
        constexpr uint32 Tone=0xFBF8EC;
        FBox2D Bounds(ForceInit);
        auto XY=[](const FVector& A){return FVector2D(A.Y,-A.X);};
        auto Fit=[&](FVector A,FVector B,double){Bounds+=XY(A);Bounds+=XY(B);};
        Trace(Life,C,430.,Fit);
        const double Scale=FMath::Min((W-100.)/FMath::Max(1.,Bounds.GetSize().X),(H-76.)/FMath::Max(1.,Bounds.GetSize().Y));
        auto Map=[&](FVector A){return FVector2D(L+W*.5,T+H*.5)+(XY(A)-Bounds.GetCenter())*Scale;};
        Shade(D,L+.5*W,T+.5*H,W*1.24,H*1.58,.46f);
        // The map is the actual course, sample budget independent of race length.
        const auto Centre=Bounds.GetCenter();
        const auto Radius=.5*FMath::Max(W,H)/Scale;
        if(Radius<82500.){
            ThamesMap102::Nearby(Centre.X*.01,-Centre.Y*.01,Radius*.01,[&](const ThamesMap102::FLink102& J){
                auto A=Map(FVector(J.N*10.,J.E*10.,0.)),B=Map(FVector(J.Y*10.,J.X*10.,0.));
                auto Alpha=[&](FVector2D M){return FMath::Clamp(FMath::Min(1.-FMath::Abs((M.X-L)*2./W-1.),1.-FMath::Abs((M.Y-T)*2./H-1.))*4.,0.,1.);};
                const float K=FMath::Min(Alpha(A),Alpha(B));
                if(K>.01f)Stroke(D,A.X,A.Y,B.X,B.Y,J.Kind==4?0x91BDF3:Smoke,J.Kind==4?2.6:1.25,K*.046f*J.Kind);
            });
        }
        for(int Layer=0;Layer<2;++Layer){
            Trace(Life,C,FMath::Max(181.,C.Length/572.),[&](FVector A,FVector B,double){
                auto P=Map(A),Q=Map(B);const auto T0=(Q-P).GetSafeNormal()*.57;
                D.Line(P.X-T0.X,P.Y-T0.Y,Q.X+T0.X,Q.Y+T0.Y,Layer?Tone:Carbon,Layer?4.2f:8.4f,Layer?.98f:.74f);
            });
        }
        const auto& R=C.Meta();
        if(R.Split())
        {
            auto Last=Map(R.Cut.Sample(0.));
            for(double S=195.;S<R.Cut.Length+195.;S+=195.)
            {
                const auto Q=Map(R.Cut.Sample(FMath::Min(R.Cut.Length,S)));
                D.Line(Last.X,Last.Y,Q.X,Q.Y,0xFFAF54,3.8f,.97f);Last=Q;
            }
            for(double S:{R.Toe,R.Lip})
            {
                const auto P=Map(R.Cut.Sample(S));D.Dot(P.X,P.Y,5.3f,0xFFAF54);
            }
        }
        for(const auto& J:Inside99(C.Course)){
        auto Prev99=Map(J.Path.Sample(0.));
        for(double Z=182.;Z<J.Path.Length+182.;Z+=182.){
            const auto Pt=Map(J.Path.Sample(FMath::Min(Z,J.Path.Length)));
            D.Line(Prev99.X,Prev99.Y,Pt.X,Pt.Y,0xF4B963,3.3f,.96f);Prev99=Pt;
        }
        const auto Inlet=Map(J.Path.Sample(0.));D.Dot(Inlet.X,Inlet.Y,3.5f,0xF6FDEF);
    }
        for(int32 I=1;I<C.Count;I+=FMath::Max(1,C.Count/14)){
            const auto Pin=Map(C.At(Life,C.Gate(I)));
            D.Dot(Pin.X,Pin.Y,3.2,Carbon); D.Dot(Pin.X,Pin.Y,1.95,Porcelain);
        }
        const auto Start=Map(C.At(Life,0.));
        D.Dot(Start.X,Start.Y,9,Paper);D.Dot(Start.X,Start.Y,6,0xFF6548);Stamp(D,23,Start.X+11.,Start.Y-16.,23.,23.,Sun);
        D.Print(TEXT("起点"),Start.X-10,Start.Y-16,15,Paper,2,true);
        if(R.Sprint)
        {
            const auto Finish=Map(C.At(Life,C.Length));D.Dot(Finish.X,Finish.Y,7,Token);
            D.Print(TEXT("终点"),Finish.X,Finish.Y+18,15,Paper,1,true);
        }
        D.Print(TEXT("N"),L+24,T+27,14,Fog,1,true);
        D.Line(L+24,T+42,L+24,T+63,Paper,1.6f);
        for(double S:{-1.,1.})D.Line(L+24,T+42,L+24+5*S,T+51,Paper,1.6f);
    }
}
void AThamesWalker::CourseMap96(FThamesInk& D,FVector2D Origin,double Magnification,bool bSmall)const
{
    using namespace ThamesCircuit96;
    const auto& C=Ride96;
    if(!C.Active())return;
    const auto Project=[&](const FVector& P)
    {return bSmall?Origin+(ThamesPlan::Screen(P)-ThamesPlan::Screen(Feet))*Magnification:UI.Point(ThamesPlan::Screen(P));};
    auto In=[&](FVector2D A){return bSmall?(FMath::Abs(A.X-Origin.X)<115.&&FMath::Abs(A.Y-Origin.Y)<70.):A.X>90.&&A.Y>80.&&A.X<D.X-14.&&A.Y<D.Y-33.;};
    if(bSmall)
    {
        // Only a short section fits the near map.
        const double Begin=FMath::Max(0.,C.Arc-12200.),End=FMath::Min(C.Length,C.Arc+20600.);
        FVector2D Old=Project(C.At(Life,Begin));
        for(double At=Begin+570.;At<End+570.;At+=570.)
        {
            auto Now=Project(C.At(Life,FMath::Min(End,At)));
            if(In(Old)&&In(Now))D.Line(Old.X,Old.Y,Now.X,Now.Y,At<=C.Arc?0x779593:0x13746A,3.5f,.9f);
            Old=Now;
        }
    }
    else Trace(Life,C,540.,[&](FVector A,FVector B,double Dist)
    {
        auto P=Project(A),Q=Project(B);
        if(In(P)&&In(Q))D.Line(P.X,P.Y,Q.X,Q.Y,Dist<=C.Arc?0x6B8B92:0x107B69,4,.86f);
    });
    const auto& M=C.Meta();
    if(M.Split())
    {
        const double Min=FMath::Max(M.Fork,bSmall?C.Arc-21500.:0.);
        const double Max=FMath::Min(M.Merge,bSmall?C.Arc+31000.:C.Length);
        auto A=Project(C.Lane98(Life,Min,!C.Fx.WantCut));
        for(double S=Min+382.;S<Max+382.;S+=382.)
        {
            const auto B=Project(C.Lane98(Life,FMath::Min(S,Max),!C.Fx.WantCut));
            if(In(A)&&In(B))D.Line(A.X,A.Y,B.X,B.Y,C.Fx.WantCut?0x6C8A8E:0xE49634,2.6f,.85f);
            A=B;
        }
    }
    for(const auto& J:Inside99(C.Course)){
        if(bSmall&&(C.Arc>J.End+21500.||C.Arc<J.Start-31000.))continue;
        auto Prev99=Project(J.Path.Sample(0.));
        for(double Z=260.;Z<J.Path.Length+260.;Z+=260.){
            const auto Pt=Project(J.Path.Sample(FMath::Min(Z,J.Path.Length)));
            if(In(Prev99)&&In(Pt))D.Line(Prev99.X,Prev99.Y,Pt.X,Pt.Y,(C.Fx.Ways&J.Bit)?0xAC610D:0x448087,(C.Fx.Ways&J.Bit)?4.2f:2.4f,.9f);
            Prev99=Pt;
        }
    }
    if(C.Passed<C.Count)
    {
        auto Q=Project(C.At(Life,C.Gate(C.Passed+1)));
        if(In(Q)){D.Dot(Q.X,Q.Y,bSmall?6:10,0x163438);D.Dot(Q.X,Q.Y,bSmall?4:7,0xF4AC4E);}
    }
}
void AThamesHUD::DrawCourse96(AThamesWalker& P,FThamesInk& D,bool Select)
{
    using namespace ThamesCircuit96;
    const auto& C=P.Ride96;
    const double X=D.X*.5,Y=D.Y*.5;
    using namespace ThamesVelo102;
    namespace Hit=ThamesUI;
#include "ThamesPaddock102.inl"
#include "ThamesTiming102.inl"
}
