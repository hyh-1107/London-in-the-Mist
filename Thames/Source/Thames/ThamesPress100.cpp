#include "ThamesPress100.h"
#include "ThamesStreets.h"

namespace ThamesPress100
{
    FVenue Nearby(FVector P)
    {
        using namespace ThamesBend100;
        FVenue A;
        auto Q=FVector2D(P.Y,P.X)*.01;A.Map=Q;
        for(int I=0;I<int(UE_ARRAY_COUNT(Crossings));++I){
            auto& R=Crossings[I];
            const FVector2D U(R.A.E,R.A.N),V(R.B.E,R.B.N);
            const double Along=FMath::Clamp(FVector2D::DotProduct(Q-U,V-U)/(V-U).SizeSquared(),0.,1.);
            const double Gap=(Q-FMath::Lerp(U,V,Along)).Size();
            if(Gap<A.Nearest){A.Nearest=Gap;A.Bridge=I;}
        }
        if(A.Bridge!=INDEX_NONE&&A.Nearest<(A.Bridge==3?28.:A.Bridge==2?15.8:13.)&&P.Z>500&&P.Z<1990)
        {
            A.Name=Crossings[A.Bridge].ZH;A.Tag=Crossings[A.Bridge].EN;A.Standing=true;
            return A;
        }
        static constexpr ThamesStreets::FLabel Roads[]={
#include "ThamesReachNames.inl"
        };
        double Distance=138.;
        const TCHAR* Street=nullptr;
        for(const auto& Sign:Roads)
        {
            const double Gap=FVector2D::Distance(Q,{Sign.X,Sign.Y});
            if(Gap<Distance&&!FStringView(Sign.Name).EndsWith(TEXT(" Bridge"))){Street=Sign.Name;Distance=Gap;}
        }
        struct FArea{double E,N;const TCHAR* ZH,*EN;};
        constexpr FArea Places[]={
            {-525,-2275,TEXT("沃克斯豪尔"),TEXT("Vauxhall")},{-708,-1490,TEXT("米尔班克"),TEXT("Millbank")},
            {-291,-920,TEXT("米尔班克"),TEXT("Millbank")},{114,-1285,TEXT("兰贝斯"),TEXT("Lambeth")},
            {91,-642,TEXT("兰贝斯"),TEXT("Lambeth")},{-408,-344,TEXT("威斯敏斯特"),TEXT("Westminster")},
            {220,-64,TEXT("南岸"),TEXT("South Bank")},{-352,302,TEXT("白厅"),TEXT("Whitehall")},
            {8,747,TEXT("查令十字"),TEXT("Charing Cross")},{500,375,TEXT("南岸"),TEXT("South Bank")},
            {1210,930,TEXT("河岸街"),TEXT("Strand")},{1632,298,TEXT("南华克"),TEXT("Southwark")},
            {2304,1300,TEXT("伦敦城"),TEXT("City of London")},{3381,500,TEXT("伦敦桥"),TEXT("London Bridge")},
            {3980,905,TEXT("塔山"),TEXT("Tower Hill")},{3950,341,TEXT("夏德泰晤士街"),TEXT("Shad Thames")},
            {-1513,-2443,TEXT("九榆树"),TEXT("Nine Elms")},{-2100,-1752,TEXT("皮姆利科"),TEXT("Pimlico")},
            {-2450,-2480,TEXT("巴特西"),TEXT("Battersea")}
        };
        double Best=750.;
        A.Name=TEXT("伦敦");A.Tag=TEXT("London");
        for(auto& District:Places){
            const double Gap=(Q-FVector2D(District.E,District.N)).Size();
            if(Gap<Best){A.Name=District.ZH;A.Tag=District.EN;Best=Gap;}
        }
        if(Street)A.Tag=Street;
        return A;
    }

    void Thames(FThamesInk& D,double L,double T,double Wide,const FVenue* Place,float Fade,bool Pale)
    {
        using namespace ThamesBend100;
        const double Scale=Wide/W;
        auto XY=[&](FXY A) {return FVector2D(L+(A.E*C+A.N*S-X0)*Scale,T+(A.E*S-A.N*C+Y0)*Scale);};
        const auto Tone=Pale?Teal:Water;
        const auto Accent=Pale?DarkText:Parchment;
        const auto Rim=Pale?Parchment:Deep;
        auto Filigree=[&](const auto& Path){
            auto A=XY(Path[0]);
            for(int I=1;I<int(UE_ARRAY_COUNT(Path));++I)
            {
                const auto B=XY(Path[I]);
                D.Line(A.X,A.Y,B.X,B.Y,Tone,Wide>600?1.65f:1.2f,.86f*Fade);
                A=B;
            }
        };
        Filigree(Bank0);Filigree(Bank1);
        for(int I=0;I<int(UE_ARRAY_COUNT(Crossings));++I)
        {
            const auto A=XY(Crossings[I].A),B=XY(Crossings[I].B);
            const auto U=(B-A).GetSafeNormal();const auto J=FVector2D(-U.Y,U.X);
            const bool Here=Place&&Place->Standing&&Place->Bridge==I;
            const auto Shade=Here?Gold:Accent;
            for(double K:{-1.,1.}){
                const auto H1=A-U*4.+J*K*1.25,H2=B+U*4.+J*K*1.25;
                D.Line(H1.X,H1.Y,H2.X,H2.Y,Shade,Here?1.8f:1.f,(Here?1.f:.78f)*Fade);
            }
            for(auto Q:{A-U*4.,B+U*4.})D.Line(Q.X-J.X*3.,Q.Y-J.Y*3.,Q.X+J.X*3.,Q.Y+J.Y*3.,Shade,1.2f,Fade);
        }
        if(!Place)return;
        const auto Q=XY({Place->Map.X,Place->Map.Y});
        if(Q.X<L+8||Q.X>L+Wide-8||Q.Y<T-3||Q.Y>T+H*Scale+1)return;
        D.Dot(Q.X,Q.Y,8.4,Gold,.31f*Fade);D.Dot(Q.X,Q.Y,6.,Rim,Fade);D.Dot(Q.X,Q.Y,3.8,Gold,Fade);
    }
    void Pictogram(FThamesInk& D,double X,double Y,int Kind,double K,uint32 Ink)
    {
        auto L=[&](double A,double B,double C,double E,float Thick=1.5f){D.Line(X+A*K,Y+B*K,X+C*K,Y+E*K,Ink,Thick*K);};
        auto Arc=[&](double A,double B,double R,double Start,double End)
        {
            for(int i=0;i<18;i++){
                double P=Start+(End-Start)*i/18.,Q=Start+(End-Start)*(i+1)/18.;
                L(A+R*cos(P),B+R*sin(P),A+R*cos(Q),B+R*sin(Q));
            }
        };
        if(Kind==6){D.Icon(26,X,Y,11.*K,Ink);return;}
        if(Kind==4||Kind==5)
        {
            Arc(-1,-2,8.5,-.5*PI,PI*.46);Arc(3,-5,6.3,0.,PI*.95);
            L(-1,-10.5,-3,-9.5);L(-3,-9.5,-3,-7.8);
            if(Kind==5)for(int I=-1;I<=1;I++)L(I*5,6,I*5-1.8,10);
            return;
        }
        if(Kind==3||Kind==2)Arc(0,1,6.65,-PI,0.);
        else{Arc(-4,-1,4.2,-PI,-.4);Arc(2,-1,5.,-PI*.9,.12);Arc(7,1,3.,-PI*.64,0.);}
        L(-11,1,11,1);L(-7,5,5,5);L(-1,9,8,9);
        if(Kind==2)L(-11,-3,-4,-3);
    }
}
