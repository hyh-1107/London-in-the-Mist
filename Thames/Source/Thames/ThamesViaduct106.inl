// Race furniture is attached to a single event. The authored vertical profile is
// shared with Contact106, the pacers and the overview. No new city collisions.
namespace ThamesRaceFrame98
{
using namespace ThamesCircuit96;
struct FDeckSlice106
{
    FVector C,T,R;
    double Arc,Width,Bank,Distance;
    FVector P(double X,double H=0.)const{return C+R*X+FVector(0.,0.,H+Bank*X);}
};
static void Roadbed106(FFrame& M,FTube& Beam,FCircuit& C,const FThamesLife& Life,const FSpan106& Span,int Part,int Parts)
{
    const FVector Z=FVector::UpVector;
    const double From=Span.From,To=Span.To;
    const double Full=C.Miles98(To,false,Span.Way)-C.Miles98(From,false,Span.Way);
    const bool Inner=Span.Way!=0;
    const int Count=FMath::CeilToInt(Full/192.);
    const int Shoulder=Inner?Bronze:Bright;
    auto Slice=[&](double Q){
        const double Arc=FMath::Lerp(From,To,Q/Full);
        const FVector P=C.Lane98(Life,Arc,false,Span.Way);
        const FVector T=(C.Lane98(Life,Arc+60.,false,Span.Way)-C.Lane98(Life,Arc-60.,false,Span.Way)).GetSafeNormal2D();
        return FDeckSlice106{P,T,Z^T,Arc,Span.Half(Arc),Span.Cross(Arc),Q};
    };
    auto CutAway=[&](double Q,int Side){
        if(Inner){
            if(Q<Span.Enter+124.||Q>Full-Span.Exit-124.)return Side==-Span.Side;
            return false;
        }
        const double D=From+Q;
        for(const auto& Split:Decks106(C.Course)){
            if(!Split.Way||Split.Side!=Side)continue;
            if((D>=Split.From-625.&&D<=Split.From+Split.OpenIn+178.)||
               (D>=Split.To-Split.OpenOut-178.&&D<=Split.To+625.))return true;
        }
        return false;
    };
    const FColor Cold(163,216,251),Fire(255,118,24),Lemon(242,222,115);
    const int Start106=Count*Part/Parts,Stop106=Count*(Part+1)/Parts;
    auto A=Slice(Full*double(Start106)/Count);
    for(int I=Start106;I<Stop106;++I){
        const auto B=Slice(Full*double(I+1)/Count);
        const double Mid=(A.Distance+B.Distance)*.5;
        const double Edge=FMath::Min(Mid,Full-Mid);
        const double Height=FMath::Clamp(Edge/490.,0.,1.);
        const double H=Inner?FMath::Clamp(1.-Edge/2700.,0.,1.)*1.45:0.;
        const bool Merge=Inner&&(Mid<Span.Enter+239.||Mid>Full-Span.Exit-239.);
        const double Drop=-(Merge?4.:24.)*Height;
        // At a fork, the branch grows from a flush centre strip to full width.
        // Leave both inside rails open until the diverging running surfaces part.
        auto Lip=[&](const FDeckSlice106& Ring,int Sign){
            if(!Inner)return Ring.Width*Sign;
            const double Blend=FMath::Min(FMath::SmoothStep(0.,Span.Enter,Ring.Distance),
                                            FMath::SmoothStep(0.,Span.Exit,Full-Ring.Distance));
            return Ring.Width*Sign*(Sign==Span.Side?1.:Blend);
        };
        const double A0=Lip(A,-1),A1=Lip(A,1),B0=Lip(B,-1),B1=Lip(B,1);
        M.Quad(A.P(A0,H),B.P(B0,H),B.P(B1,H),A.P(A1,H),Inner?Black:Rubber,Z);
        if(!Merge&&Edge>290.){
            M.Quad(A.P(A0,Drop),B.P(B0,Drop),B.P(B1,Drop),A.P(A1,Drop),Black,-Z);
        }
        if(!Merge&&I%6==2){
            const auto P0=A.P(A0+48.,.7),P1=A.P(A1-48.,.7);
            M.Quad(P0,P1,P1+A.T*3.,P0+A.T*3.,Black,Z);
        }
        for(int Side:{-1,1}){
            const double W=Side==1?A1:A0,Y=Side==1?B1:B0;
            if(CutAway(Mid,Side))continue;
            const FVector Face=A.R*Side;
            const bool Outside=Side*A.Bank>.043;
            const int Tone=Outside&&I%4<2?Red:Shoulder;
            auto P=[&](double Margin,double Lift){return A.P(W-Margin*Side,Lift);};
            auto Q=[&](double Margin,double Lift){return B.P(Y-Margin*Side,Lift);};
            M.Quad(P(0.,H),Q(0.,H),Q(21.,H+.76),P(21.,H+.76),Tone,Z);
            M.Quad(P(31.,H+.82),Q(31.,H+.82),Q(35.,H+.82),P(35.,H+.82),Inner?Bronze:Chalk,Z);
            if(Edge<190.)continue;
            const double Rail=FMath::Lerp(41.,85.,Height);
            C.Rails107.Add(P(4.5,H),Q(4.5,H),4.5,Rail-H,Side<0?-11:-12);
            M.Quad(P(0.,Drop),Q(0.,Drop),Q(0.,H+14.),P(0.,H+14.),Black,Face);
            M.Quad(P(9.,H+12.),Q(9.,H+12.),Q(9.,H),P(9.,H),Black,-Face);
            M.Quad(P(0.,H+14.),Q(0.,H+14.),Q(9.,H+12.),P(9.,H+12.),Bronze,Z);
            M.Quad(P(5.,Rail-18.),Q(5.,Rail-18.),Q(5.,Rail),P(5.,Rail),Black,-Face);
            M.Quad(P(-2.,Rail-18.),Q(-2.,Rail-18.),Q(-2.,Rail),P(-2.,Rail),Bright,Face);
            M.Quad(P(-2.,Rail),Q(-2.,Rail),Q(5.,Rail),P(5.,Rail),Shoulder,Z);
            M.Quad(P(5.4,Rail-5.),Q(5.4,Rail-5.),Q(5.4,Rail-8.6),P(5.4,Rail-8.6),Tone,-Face);
            if(I%2==0){
                const FVector V=P(1.,12.),K=P(1.,Rail-16.);
                M.Quad(V,K,K+A.T*9.,V+A.T*9.,Black,-Face);
                M.Quad(V-Face*4.,K-Face*4.,K+Face*4.,V+Face*4.,Bright,-A.T);
            }
            if(I%5==0||Outside){
                Beam.Beam(P(6.,Rail-12.),P(6.,Rail-12.)+A.T*(Outside?113.:28.),-Face,1.9,
                          Outside?Fire:Inner?Lemon:Cold,float(I%7)*.32f,.6f);
            }
            if(Outside&&I%3==1){
                const FVector Hub=P(6.8,Rail-9.);
                M.Quad(Hub,Hub-A.T*8.+Z*7.,Hub+A.T*5.+Z*7.,Hub+A.T*13.,Chalk,-Face);
                M.Quad(Hub,Hub-A.T*8.-Z*7.,Hub+A.T*5.-Z*7.,Hub+A.T*13.,Chalk,-Face);
            }
        }
        if(I%6==1&&!Merge&&Edge>380.)
            M.Bar(A.P(A0+2.,Drop-3.),A.P(A1-2.,Drop-3.),A.T,10.,9.,Black);
        A=B;
    }
    if(Inner)return;
    // Contact shoes rest on the surveyed roof centre strip. Braces stop under
    // the box girder, with no invented columns on the streets below.
    for(const auto& Seat:Seats106(C.Course)){
        if(Seat.From<From||Seat.To>To)continue;
        const int Legs=1+int((Seat.To-Seat.From)/860.);
        for(int J=0;J<Legs;++J){
            const double Range=FMath::Lerp(Seat.From,Seat.To,(J+.5)/Legs)-From;
            if(Range<Full*Start106/Count||Range>=Full*Stop106/Count)continue;
            const auto P=Slice(Range);
            const FVector Foot(P.C.X,P.C.Y,Seat.Z);
            if(P.C.Z-Foot.Z<48.||P.C.Z-Foot.Z>310.)continue;
            M.Bar(Foot-Z*23.,Foot+Z*9.,P.T,116.,133.,Black);
            M.Bar(Foot+Z*3.,P.C-Z*25.,P.T,69.,80.,Bright);
            for(double Side:{-1.,1.})
                M.Bar(Foot+Z*14.,P.P(Side*(P.Width-26.),-27.),P.T,32.,19.,Bronze);
        }
    }
}

static void GridFurniture106(FFrame& M,FTube& Glow,FCircuit& C)
{
    const auto& Route=C.Meta().Road;
    const FVector Z=FVector::UpVector,Origin=Route.Sample(0.);
    const FVector X=(Route.Sample(250.)-Origin).GetSafeNormal2D(),Y=Z^X;
    const auto P=[&](double D,double W,double H){
        FVector A=Origin+D*X+W*Y;
        A.Z=Route.Sample(D).Z+H;
        return A;
    };
    auto Tape=[&](double D,double E,double L,double R,int Tone,double Z0=1.6){
        M.Quad(P(D,L,Z0),P(E,L,Z0),P(E,R,Z0),P(D,R,Z0),Tone,Z);
    };
    for(int I=-1;I<(C.Format?4:0);++I){
        const double At=I<0?0.:C.Pack[I].Progress;
        const double U=I<0?0.:C.Pack[I].Lane;
        const int Mark=I<0?Bronze:Chalk;
        Tape(At+113.,At+124.,U-58.,U+58.,Mark);
        for(double Side:{-1.,1.}){
            Tape(At+51.,At+115.,U+Side*51.,U+Side*58.,Mark);
            Tape(At-105.,At-64.,U+Side*51.,U+Side*58.,Mark);
        }
        for(int J=0;J<3;++J){
            Tape(At-88.+J*9.,At-84.+J*9.,U-23.,U+23.,Mark);
        }
    }
    // No second false finish stripe ten metres past the real lap line.
    Tape(983.,992.,-239.,239.,Chalk,1.75);
    Tape(993.,1000.,-239.,239.,Black,1.84);
    // Folded aluminium start gantry. The centre line remains open in both
    // directions. Light lenses and visors are built once, not spawned actors.
    for(double Side:{-1.,1.}){
        const double W=Side*408.;
        C.Rails107.Add(P(988.,W,0.),P(1042.,W,0.),15.,466.,Side<0?-21:-22);
        for(double Dx:{-22.,22.})M.Bar(P(1015.+Dx,W,-4.),P(1015.+Dx,W,466.),Y,11.,12.,Black);
        M.Bar(P(1015.,W,-10.),P(1015.,W,25.),X,83.,35.,Black);
        M.Bar(P(1015.,W,25.),P(1015.,W,81.),Y,21.,41.,Bronze);
        for(int J=0;J<5;++J){
            M.Bar(P(993.,W,81.+J*70.),P(1037.,W,151.+J*70.),Y,5.,6.,Bright);
            M.Bar(P(1037.,W,81.+J*70.),P(993.,W,151.+J*70.),Y,5.,6.,Black);
        }
        Glow.Beam(P(986.,W,92.),P(986.,W,371.),-X,2.4,FColor(227,237,255),0.f,.76f);
        for(int J=0;J<4;++J){
            const double B=Side*(146.+J*28.);
            M.Bar(P(982.,B,461.),P(982.,B+Side*15.,425.),X,4.,12.,J==0?Chalk:Bronze);
        }
    }
    M.Bar(P(1015.,-424.,443.),P(1015.,424.,443.),X,48.,53.,Black);
    M.Bar(P(1015.,-424.,473.),P(1015.,424.,473.),X,49.,4.,Bright);
    M.Bar(P(1015.,-410.,415.),P(1015.,410.,415.),X,39.,5.,Bronze);
    M.Bar(P(995.,-132.,399.),P(995.,132.,399.),X,46.,83.,Black);
    for(int I=-1;I<=1;++I){
        const double W=I*81.;
        M.Bar(P(987.,W-35.,401.),P(987.,W+35.,401.),X,36.,69.,Rubber);
        for(int K=0;K<16;++K){
            const double Theta=UE_DOUBLE_PI*K/16.,End=UE_DOUBLE_PI*(K+1)/16.;
            auto Rim=[&](double A,double R){return P(965.,W+R*FMath::Cos(A),402.+R*FMath::Sin(A));};
            M.Quad(Rim(Theta,26.),Rim(End,26.),Rim(End,29.),Rim(Theta,29.),Bright,-X);
        }
        M.Bar(P(971.,W-33.,434.),P(971.,W+33.,434.),X,48.,4.,Black);
    }
}
static void Finish106(FFrame& M,FTube& Glow,FCircuit& C)
{
    const auto& R=C.Meta();
    const FVector Z=FVector::UpVector;
    const double W=R.Sprint?PortalWidth106(C.Course):260.;
    const double H=R.Sprint?C.Length-FinalApproach106(C.Course):0.;
    auto At=[&](double S,double Offset,double Rise){
        const double D=R.Wrap(S,C.Length);
        const FVector Tangent=(R.Road.Sample(D+46.)-R.Road.Sample(D-46.)).GetSafeNormal2D();
        return R.Road.Sample(D)+(Z^Tangent)*Offset+Z*Rise;
    };
    // Paint the timing plane exactly where the clock is stopped, leaving
    // the sides open. Three rows read clearly when cresting the last bend.
    const double Tile=R.Sprint?18.4:21.3;
    for(int I=-9;I<9;++I){
        for(int J=0;J<3;++J){
            const double Start=C.Length+(J-1.5)*Tile;
            const double U=I*Tile,V=U+Tile;
            M.Quad(At(Start,U,2.3),At(Start+Tile,U,2.3),At(Start+Tile,V,2.3),At(Start,V,2.3),((I+J)&1)?Black:Chalk,Z);
        }
    }
    if(!R.Sprint)return;
    const FVector Centre=R.Road.Sample(H);
    const FVector X=(Centre-R.Road.Sample(H-300.)).GetSafeNormal2D(),Y=Z^X;
    auto F=[&](double Ahead,double Side,double Up){return Centre+X*Ahead+Y*Side+Z*Up;};
    const auto Livery=Brief106(C.Course).Hue;
    const FColor Color((Livery>>16)&255,(Livery>>8)&255,Livery&255);
    for(double Side:{-1.,1.})
    {
        const double U=Side*W;
        C.Rails107.Add(F(-9.,U,0.),F(9.,U,0.),21.,454.,Side<0?-23:-24);
        M.Bar(F(0,U,-8),F(0,U,66),Y,44,58,Black);
        for(double DX:{-17.,17.})M.Bar(F(DX,U,38),F(DX,U,454),Y,16.,14.,Bright);
        for(int J=0;J<6;++J)
        {
            M.Bar(F((J&1)?17.:-17.,U,69+J*56),F((J&1)?-17.:17.,U,125+J*56),Y,7.,7.,Black);
            if(J<4)Glow.Beam(F(-25.,U,101+J*64.),F(-25.,U,146+J*64.),-X,5.1,Color,.26f*J,1.f);
        }
    }
    M.Bar(F(0,-W-11,419),F(0,W+11,419),X,40,78,Black);
    M.Bar(F(0,-W-11,465),F(0,W+11,465),X,47,9,Bright);
    for(int J=-12;J<12;++J)
    {
        const double U=J*W/12.,V=(J+1)*W/12.;
        for(int K=0;K<3;++K)
        {
            if((J+K)&1)continue;
            const double T=391.+18.*K;
            M.Quad(F(-22.,U,T),F(-22.,U,T+18.),F(-22.,V,T+18.),F(-22.,V,T),Chalk,-X);
        }
    }
    Glow.Beam(F(-22.,-W,451),F(-22.,W,451),-X,3.4,Color,.3f,.94f);
    for(int J=0;J<3;++J){
        const double S=C.Length-1540.-J*1060.;
        for(double Side:{-1.,1.})for(int I=0;I<=J;++I){
            const double D=S-I*52.;
            const double U=Side*117.;
            M.Quad(At(D,U,2.2),At(D-33.,U+Side*37.,2.2),At(D-45.,U+Side*37.,2.2),At(D-12.,U,2.2),Chalk,Z);
        }
    }
}
static void Lenses106(UProceduralMeshComponent* Kit,const FCircuit& C)
{
    const FSoftObjectPath Path(TEXT("/Game/Thames/Surfaces/M_Ribbon98.M_Ribbon98"));
    auto* Mat=Cast<UMaterialInterface>(Path.ResolveObject());
    if(!Mat)return;
    const auto& R=C.Meta().Road;
    const FVector Z=FVector::UpVector,X=(R.Sample(250.)-R.Sample(0.)).GetSafeNormal2D(),Y=Z^X;

    for(int I=0;I<4;++I){
        FTube Tube(C.Staging);
        const FColor Light=I==3?FColor(47,245,131):FColor(255,45,14);
        for(int J=0;J<3;++J){
            if(J!=I&&I<3)continue;
            const FVector Centre=Signal106(R,J);
            for(int K=-3;K<=3;++K){
                const int W=3-FMath::Max(FMath::Abs(K)-1,0);
                for(int N=-W;N<=W;++N){
                    if(N*N+K*K>11)continue;
                    const FVector L=Centre+Z*(K*7.4)+Y*(N*7.4);
                    Tube.Beam(L-Y*3.44,L+Y*3.44,-X,3.16,Light,0.f,1.54f);
                }
            }
        }
        Kit->SetMaterial(2+I,Mat);
        Kit->CreateMeshSection(2+I,Tube.V,Tube.Tri,TArray<FVector>(),Tube.UV,Tube.Timing,TArray<FVector2D>(),TArray<FVector2D>(),Tube.Color,TArray<FProcMeshTangent>(),false);
        Kit->SetMeshSectionVisible(2+I,false);
    }
}
}
