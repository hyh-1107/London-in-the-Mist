// Temporary linked yellow race furniture. The same anchors drive the
// render section and the finite contact surfaces. No world actors per foot.
namespace ThamesRaceFrame98
{
    struct FClosure107 {int32 Route,Number;FVector A,B;int32 Batch;};
    static const FClosure107 Closures107[]={
#include "ThamesGates107.inl"
    };
    static void Lock107(FFrame& M,FRails107& Rails,const FClosure107& Link)
    {
        const auto A=Link.A,B=Link.B,Z=FVector::UpVector;
        const FVector X=(B-A).GetSafeNormal2D(),Y=Z^X;
        const double Length=FVector::Dist2D(A,B);
        const auto P=[&](double S,double V,double H){return FMath::Lerp(A,B,S/Length)+Y*V+Z*H;};
        // Blunted black plinth with a double-bevel moulded enamel panel.
        // The yellow end couplings continue right up to the next section.
        Rails.Add(A,B,13.,112.,Link.Number);
        const double L=.7,R=Length-.7;
        const auto Panel=[&](double W,double H,double W2,double H2,int Shade){
            for(double Sign:{-1.,1.}){
                const FVector Face=Y*Sign*(H2-H)+Z*(W-W2);
                M.Quad(P(L,W*Sign,H),P(R,W*Sign,H),P(R,W2*Sign,H2),P(L,W2*Sign,H2),Shade,Face);
            }
        };
        Panel(13.,-3.,13.,12.,Rubber);
        Panel(13.,12.,8.,30.,Warning107);
        Panel(8.,30.,8.,39.,Warning107);
        Panel(8.,39.,12.,50.,Warning107);
        Panel(12.,50.,12.,96.,Warning107);
        Panel(12.,96.,8.,103.,Warning107);
        M.Quad(P(L,-8.,103.),P(R,-8.,103.),P(R,8.,103.),P(L,8.,103.),Warning107,Z);
        const int Stripes=FMath::Max(2,FMath::RoundToInt((Length-43.)/44.));
        const double Span=(Length-31.)/Stripes;
        for(double Sign:{-1.,1.}){
            const auto Face=[&](double L0,double L1,double H,double Top,double Incline,int Shade){
                const double W=Sign*12.33;
                M.Quad(P(L0,W,H),P(L1,W,H),P(L1+Incline,W,Top),P(L0+Incline,W,Top),Shade,Y*Sign);
            };
            for(int I=0;I<Stripes;++I){
                const double S=9.+I*Span;
                Face(S,S+Span*.43,51.,95.,24.,Rubber);
            }
            // Recessed lifting slots, white reflex inserts and dark locking pins.
            for(double U:{Length*.2,Length*.8}){
                const auto Flat=[&](double V,double H0,double H1,double W,int Tone){
                    M.Quad(P(U-W,Sign*V,H0),P(U+W,Sign*V,H0),P(U+W,Sign*V,H1),P(U-W,Sign*V,H1),Tone,Y*Sign);
                };
                Flat(8.25,31.5,37.5,13.,Black);
                Flat(8.48,32.7,36.4,10.8,Bright);
            }
            const double At=Sign>0.?R:L;
            const auto Cap=[&](double H,double V,double H2,double V2,int Tone){
                M.Quad(P(At,-V,H),P(At,V,H),P(At,V2,H2),P(At,-V2,H2),Tone,X*Sign);
            };
            Cap(-3.,13.,12.,13.,Rubber);Cap(12.,13.,30.,8.,Warning107);
            Cap(30.,8.,39.,8.,Warning107);Cap(39.,8.,50.,12.,Warning107);
            Cap(50.,12.,96.,12.,Warning107);Cap(96.,12.,103.,8.,Warning107);
        }
        for(double S:{L+9.,R-9.}){
            M.Bar(P(S-5.,0.,104.),P(S+5.,0.,104.),Y,14.,2.8,Black);
            M.Bar(P(S-4.,0.,108.5),P(S+4.,0.,108.5),Y,9.4,6.3,Marker107);
        }
    }
}

namespace ThamesRaceFrame98
{
    // Non-invasive checks against the live, generated race geometry. These
    // do not change the bike, the clock, its path, the level or a record.
    static void Check107(const FRails107& World){
        for(int Type:{1,-11,-12}){
            int N=0,Near=0,Head=0,Free=0,Depart=0,Slide=0,Above=0;
            double Worst=0.;
            for(const auto& E:World.Segments){
                if(Type>0?E.Tag<=0:E.Tag!=Type)continue;
                const auto F=(E.B-E.A).GetSafeNormal2D(),D=FVector::UpVector^F;
                const FVector M=(E.A+E.B)*.5;
                const FVector Start=M-D*(E.Half+(62.+34.)*.965+31.);
                const auto Early107=World.Sweep(Start,D,D*30.7,2);
            if(Early107.Id){
                ++Near;
                THAMES_EVENT96(Display,TEXT("R107 adjacent test=%d other=%d mid=%s distance=%.3f"),E.Tag,Early107.Id,*M.ToString(),30.7*Early107.T);
            }
                const auto Hit=World.Sweep(Start,D,D*85.,2);
                if(Hit.Id==E.Tag&&Hit.Part==1){
                    ++Head;Worst=FMath::Max(Worst,FMath::Abs(85.*Hit.T-31.));
                    const auto Back107=World.Sweep(Start+D*(85.*Hit.T),D,D*-35.,2);
                if(!Back107.Id)++Depart;
                else THAMES_EVENT96(Display,TEXT("R107 reverse-neighbour self=%d hit=%d mid=%s t=%.5f"),E.Tag,Back107.Id,*M.ToString(),Back107.T);
                }
                const auto Along107=World.Sweep(M-D*(E.Half+24.),F,F*36.,2);
            if(!Along107.Id)++Free;
            else THAMES_EVENT96(Display,TEXT("R107 parallel-neighbour self=%d hit=%d mid=%s t=%.5f"),E.Tag,Along107.Id,*M.ToString(),Along107.T);
                const auto Graze=World.Sweep(M-F*36.-D*(E.Half+37.),F,F*82.+D*28.,2);
                if(Graze.Id==E.Tag&&(Graze.Normal|D)<-.995)++Slide;
            else THAMES_EVENT96(Display,TEXT("R107 graze-neighbour self=%d hit=%d mid=%s t=%.5f"),E.Tag,Graze.Id,*M.ToString(),Graze.T);
                if(!World.Sweep(Start+FVector(0.,0.,E.High+28.),D,D*145.,2).Id)++Above;
                ++N;
            }
            THAMES_EVENT96(Display,TEXT("R107 check side=%d n=%d early=%d nose=%d err_cm=%.4f release=%d along=%d graze=%d above=%d"),
                Type,N,Near,Head,Worst,Depart,Free,Slide,Above);
        }
    }
}
