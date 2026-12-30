// Original optical plate, inlaid into a small rotating 3-D object. Viewed from
// the entry end of the lane the glyph has the same handedness as the HUD.
// Purely visual geometry. Collection remains a swept test in TrackKit98.
namespace ThamesInlay102
{
#include "ThamesDies102.inl"
    static void Strike(ThamesRaceFrame98::FFrame& Shell,ThamesRaceFrame98::FTube& Ink,
                   ThamesCircuit96::EGift98 Gift,FColor Tint)
    {
        using namespace ThamesRaceFrame98;
        const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;
        const int K=int(Gift)-1;
        if(K<0||K>=ThamesCircuit96::LootCount99)return;
        constexpr int Corners=8;
        // The four families use flight, track, defence and energy profiles.
        const int Shape[12]={0,1,2,3,2,0,2,1,1,2,3,3};
        const int Family=Shape[K];
        auto Rim=[&](int I,double R,double Far){
            const double T=2.*UE_DOUBLE_PI*(I+(Family==3?0.:.5))/Corners;
            const double U=FMath::Cos(T),V=FMath::Sin(T);
            double H=U*R,W=V*R;
            if(Family==0)W*=1.21;
            if(Family==1)H*=1.26;
            if(Family==2&&V<0.)W*=1.19;
            return FVector(Far,H,W);
        };
        for(int I=0;I<Corners;++I){
            const FVector Front=Rim(I,1.,0.)+Rim(I+1,1.,0.);
            Shell.Quad(Rim(I,44.,-5.),Rim(I+1,44.,-5.),Rim(I+1,44.,5.),Rim(I,44.,5.),I%2?Bright:Black,Front);
            for(double Face:{-1.,1.}){
                const auto A=Rim(I,39.,9.*Face),B=Rim(I+1,39.,9.*Face);
                const auto C=Rim(I+1,44.,5.*Face),D=Rim(I,44.,5.*Face);
                Shell.Quad(A,B,C,D,(I%4==0||I%4==3)?Bright:Bronze,Front+X*Face);
                const auto Stepped=Rim(I,35.2,9.*Face),Next=Rim(I+1,35.2,9.*Face);
                Shell.Quad(A,B,Next,Stepped,Black,X*Face);
                const auto In=Rim(I,34.6,8.14*Face),In1=Rim(I+1,34.6,8.14*Face);
                Shell.Quad(Stepped,Next,In1,In,I%2?Bright:Bronze,X*Face);
                Shell.Quad(In,In1,X*8.14*Face,X*8.14*Face,Black,X*Face);
                // Narrow engraved ticks in the metal. Unlit body colours still
                // identify each class in direct sun or while the die turns.
                for(double Fraction:{.22,.5,.78}){
                    auto Key=FMath::Lerp(A,B,Fraction);
                    Shell.Bar(Key+X*Face*.27,Key+X*Face*.27-Front.GetSafeNormal()*(Fraction==.5?3.4:1.64),X,.46,1.24,Fraction==.5?Bright:Bronze);
                }
                auto Edge=[&](double H){return FMath::Lerp(D,C,H);};
                Shell.Bar(Edge(.31),Edge(.69),X,.96,1.41,Family==1?Lacquer:Family==2?Red:Bronze);
                const double Dull=I%4==0?.47:1.;
                Ink.Beam(A+X*.55*Face,B+X*.55*Face,X,3.21,Tint,0,Dull*.96);
                const auto Pin=Rim(I,42.,7.95*Face),End=Rim(I+1,42.,7.95*Face);
                Ink.Beam(Pin,FMath::Lerp(Pin,End,.32),X,1.08,FColor(245,246,253),0,.68f);
            }
            for(double V:{-.6,.6}){
                Ink.Beam(Rim(I,44.6,V),Rim(I+1,44.6,V),Front,1.61,Tint,.0f,.79f);
            }
        }
        auto Vertex=[&](double U,double V,double Dir){
            const int J=Ink.V.Num();
            Ink.V.Emplace(Dir*8.93,-Dir*(U-64.)*.556,(64.-V)*.556);
            Ink.UV.Emplace(.5,.215);Ink.Timing.Emplace(-.30,.79);
            Ink.Color.Add(Tint);Ink.Tri.Add(J);
        };
        for(int I=Index[K];I<Index[K+1];++I)
            for(double Dir:{-1.,1.})
                for(int Q=0;Q<6;Q+=2)Vertex(Shapes[I][Q],Shapes[I][Q+1],Dir);
        // Free-floating rails on the casing, in pairs so the tokens still
        // read when looked at from the rear. No billboard follows the camera.
        for(double Side:{-1.,1.}){
            auto Point=[&](double U,double W){return Y*U*Side+Z*W;};
            const double Span=Family==1?63.:Family==3?53.:50.;
            const FVector L=Point(Span-8,-29),M=Point(Span+1.,-13.),N=Point(Span+1.,13.),U=Point(Span-8,29.);
            Shell.Bar(L,M,X,5.5,2.55,Bright);Shell.Bar(M,N,X,5.5,2.55,Black);Shell.Bar(N,U,X,5.5,2.55,Bright);
            Ink.Beam(L-X*3.,M-X*3.,X,4.,Tint,.1f,.66f);
            Ink.Beam(N-X*3.,U-X*3.,X,4.,Tint,.1f,.66f);
            Ink.Beam(M-X*3.,N-X*3.,X,2.4,Tint,.1f,.85f);
        }
    }
    static void Spot(ThamesRaceFrame98::FTube& Light,FColor Colour)
    {
        const FVector Normal(0,0,1);
        auto Beam=[&](double X,double Y,double S,double T,double W,float A){
            Light.Beam(FVector(X,Y,4.2),FVector(S,T,4.2),Normal,W,Colour,.1f,A);
        };
        for(double J:{-1.,1.}){
            // Arrow notches point *in* toward the pickup, unlike a speed pad.
            for(double L:{64.,102.}){
                Beam(-60.,J*(L+30.),0.,L*J,8.6,.83);
                Beam(0.,L*J,60.,J*(L+30.),8.6,.83);
            }
            for(int S=0;S<3;++S){
                const double U=-159.+S*32.;
                Beam(U,108.*J,U+16.,108.*J,5.4,.66);
            }
            Light.Beam(FVector(0,J*62.,4.),FVector(0,J*62.,32.),FVector(1,0,0),2.85,Colour,0,.64f);
        }
    }
}
