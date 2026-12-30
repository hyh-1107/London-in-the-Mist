#include "ThamesBanks.h"

namespace ThamesBanks
{
#include "ThamesBanksData.inl"
    namespace
    {
        double Cross(const FVector2D& U,const FVector2D& V){return U.X*V.Y-U.Y*V.X;}
        struct FShoreEdge
        {
            FVector2D A,B;
            double MinY,MaxY;
        };
        // Northern strips bound both the point and segment queries. No heap
        // allocations or per-tick traversal of the hundreds of remote edges.
        struct FContour
        {
            enum { Count=112 };
            TArray<FShoreEdge> Edges;
            TArray<int32> Strip[Count];
            static int32 Band(double X)
            {
                return FMath::Clamp(FMath::FloorToInt((X+330000.)/6000.),0,int32(Count-1));
            }
            template <size_t N> explicit FContour(const int32 (&Data)[N][2])
            {
                Edges.Reserve(N);
                for(size_t I=0;I<N;++I)
                {
                    const auto& P=Data[I];const auto& Q=Data[(I+1)%N];
                    FVector2D A(P[0]*.1,P[1]*.1),B(Q[0]*.1,Q[1]*.1);
                    if((A-B).SizeSquared()<.000001)continue;
                    if(A.X>B.X)Swap(A,B);
                    int32 K=Edges.Add(FShoreEdge{A,B,FMath::Min(A.Y,B.Y),FMath::Max(A.Y,B.Y)});
                    for(int J=Band(A.X);J<=Band(B.X);++J)Strip[J].Add(K);
                }
            }
            bool Inside(FVector2D P) const
            {
                bool Odd=false;
                for(int32 K:Strip[Band(P.X)])
                {
                    const auto& E=Edges[K];
                    if(P.X<E.A.X||P.X>=E.B.X||P.Y>=E.MaxY)continue;
                    if(P.Y<E.MinY||Cross(E.B-E.A,P-E.A)<0.)Odd=!Odd;
                }
                return Odd;
            }
            // Clip to the first crossing. A nearest-point clamp can jump to the
            // opposite side of an inlet, especially at high camera speeds.
            int32 First(FVector2D A,FVector2D V,double& T)const
            {
                const FVector2D B=A+V;
                int32 Result=INDEX_NONE;T=1.;
                const int32 Lo=Band(FMath::Min(A.X,B.X)),Hi=Band(FMath::Max(A.X,B.X));
                const double Y0=FMath::Min(A.Y,B.Y),Y1=FMath::Max(A.Y,B.Y);
                for(int32 J=Lo;J<=Hi;++J)for(int32 K:Strip[J])
                {
                    const auto& E=Edges[K];
                    if(Y1<E.MinY||Y0>E.MaxY)continue;
                    const auto D=E.B-E.A;
                    const double Den=Cross(V,D);
                    if(FMath::Abs(Den)<1.e-10)continue;
                    const double R=Cross(E.A-A,D)/Den,S=Cross(E.A-A,V)/Den;
                    if(R>=0.&&R<=T&&S>=0.&&S<=1.){T=R;Result=K;}
                }
                return Result;
            }
            int64 TwiceMM2()const
            {
                int64 S=0;
                // Derive the signed area from the source ring before edge sorting.
                for(int32 I=0;I<UE_ARRAY_COUNT(OuterMM);++I)
                {
                    const auto& A=OuterMM[I];const auto& B=OuterMM[(I+1)%UE_ARRAY_COUNT(OuterMM)];
                    S+=int64(A[0])*B[1]-int64(B[0])*A[1];
                }
                return FMath::Abs(S);
            }
        };
        const FContour& Ring(bool Camera)
        {
            static const FContour Green(GreenMM),Skirt(OuterMM);
            return Camera?Skirt:Green;
        }
    }
    bool Contains(const FVector& P,bool Camera){return !P.ContainsNaN()&&Ring(Camera).Inside(FVector2D(P));}
    bool Crosses(const FVector& A,const FVector& B,bool Camera)
    {
        double T;
        return !Contains(B,Camera)||Ring(Camera).First(FVector2D(A),FVector2D(B-A),T)!=INDEX_NONE;
    }
    FVector Slide(const FVector& A,const FVector& Move,bool Camera)
    {
        const FContour& C=Ring(Camera);
        const FVector2D P(A),V(Move);
        const FVector Vertical(0,0,Move.Z);
        double T;
        const int32 K=C.First(P,V,T);
        if(K==INDEX_NONE)return C.Inside(P+V)?Move:Vertical;
        const FVector2D Forward=V*FMath::Max(0.,T-.85/FMath::Max(1.,V.Size()));
        const auto& E=C.Edges[K];
        const FVector2D Tangent=(E.B-E.A).GetSafeNormal();
        const FVector2D Along=Tangent*FVector2D::DotProduct(Tangent,V-Forward);
        const auto Try=Forward+Along;
        double Again;
        if(C.Inside(P+Try)&&C.First(P,Try,Again)==INDEX_NONE)return FVector(Try,Move.Z);
        return C.Inside(P+Forward)?FVector(Forward,Move.Z):Vertical;
    }
    double EdgeDistanceCM(const FVector& P,double MaxDistance)
    {
        const auto& C=Ring(false);
        double Best=MaxDistance*MaxDistance;
        for(int J=C.Band(P.X-MaxDistance);J<=C.Band(P.X+MaxDistance);++J)
            for(int K:C.Strip[J])
            {
                const auto& E=C.Edges[K];
                if(P.Y<E.MinY-MaxDistance||P.Y>E.MaxY+MaxDistance)continue;
                const auto D=E.B-E.A,W=FVector2D(P)-E.A;
                const auto T=FMath::Clamp(FVector2D::DotProduct(W,D)/D.SizeSquared(),0.,1.);
                Best=FMath::Min(Best,(W-D*T).SizeSquared());
            }
        return FMath::Sqrt(Best);
    }
    const TCHAR* Digest(){return BoundsId;}
    TConstArrayView<FVector2D> PhotoOutline()
    {
        static const TArray<FVector2D> Points=[]()
        {
            TArray<FVector2D> P;P.Reserve(UE_ARRAY_COUNT(OuterMM)+1);
            for(const auto& M:OuterMM)P.Add({M[0]*.1,M[1]*.1});
            const auto First=P[0];P.Add(First);
            return P;
        }();
        return Points;
    }
    bool SelfCheck()
    {
        if(Ring(true).TwiceMM2()!=25800000000000LL||!Contains({0,0,0})||Contains({155000,-205000,0}))return false;
        for(const auto& Pt:GreenMM)if(!Contains({Pt[0]*.1,Pt[1]*.1,0},true))return false;
        for(const bool Camera:{false,true})
        {
            const auto& C=Ring(Camera);
            for(const auto& E:C.Edges)
            {
                const auto M=(E.A+E.B)*.5,D=(E.B-E.A).GetSafeNormal();
                FVector2D N(-D.Y,D.X);
                if(!C.Inside(M-N*5.))N=-N;
                const FVector P(M-N*5.,0),Q(M+N*5.,0);
                if(!Contains(P,Camera)||Contains(Q,Camera)||!Crosses(P,Q,Camera))return false;
                const auto Step=Slide(P,Q-P,Camera);
                if(!Contains(P+Step,Camera)||Step.Size2D()>5.01)return false;
            }
        }
        return true;
    }
}

