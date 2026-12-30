#include "ThamesLife.h"

namespace ThamesEntry
{
    using FPremise=FThamesLife::FPremise;
    static double Ease(double T){return T*T*(3.-2.*T);}
    // Geometry and hit tests use the same eased transform. Coordinates in the
    // local threshold are X into the room and Y across the clear width.
    static FVector2D Offset(const FPremise& S,double A,double Side)
    {
        const double Q=Ease(A);
        return S.bSlider?FVector2D(-9.*FMath::Min(1.,Q*5.),Side*Q*(S.Width*.5+2.)):FVector2D::ZeroVector;
    }
    static double Angle(const FPremise& S,double A)
    {
        return S.bSlider?0.:1.55334*Ease(A);
    }
    static double Range(const FPremise& S,double A,const FVector& Point)
    {
        const double W=S.Width*(S.bSingle?1.:.5);
        const double Theta=Angle(S,A);
        double D=1.e8;
        const FVector2D At(Point.X,Point.Y);
        for(int Sign=-1;Sign<=1;Sign+=2)
        {
            const FVector2D Start=FVector2D(0.,Sign*S.Width*.5)+Offset(S,A,Sign);
            const FVector2D Axis(FMath::Sin(Theta),-Sign*FMath::Cos(Theta));
            const double Dot=FVector2D::DotProduct(At-Start,Axis);
            D=FMath::Min(D,(At-Start-Axis*FMath::Clamp(Dot,0.,W)).SizeSquared());
            if(S.bSingle)break;
        }
        return D;
    }
}

int32 FThamesLife::DoorFacing(const FVector& Feet,const FVector& Forward) const
{
    int32 Best=INDEX_NONE;
    double Score=1.e7;
    for(int32 I=0;I<Shops.Num();++I)
    {
        const auto& S=Shops[I];
        if(FVector::DistSquared(Feet,S.Threshold.GetLocation())>FMath::Square(375.))continue;
        const FVector P=S.Threshold.InverseTransformPosition(Feet);
        if(FMath::Abs(P.X)>276.||FMath::Abs(P.Y)>S.Width*.5+61.||P.Z<S.Street-20.||P.Z>66.)continue;
        const FVector F=S.Threshold.InverseTransformVectorNoScale(Forward);
        if(FMath::Abs(P.X)>28.&&P.X*F.X>-.106*FMath::Abs(P.X))continue;
        const double D=P.SizeSquared2D();
        if(D<Score){Best=I;Score=D;}
    }
    return Best;
}

bool FThamesLife::DoorBlocks(const FVector& Feet,const FVector& Next) const
{
    if(Concourse.Blocks(Feet,Next))return true;
    for(const FPremise& S:Shops)
    {
        if(FVector::DistSquared(Feet,S.Threshold.GetLocation())>FMath::Square(388.))continue;
        const FVector A=S.Threshold.InverseTransformPosition(Feet);
        if(A.Z>S.Height+4.||A.Z< -180.||FMath::Abs(A.X)>166.||FMath::Abs(A.Y)>S.Width+43.)continue;
        const FVector B=S.Threshold.InverseTransformPosition(Next);
        const double After=ThamesEntry::Range(S,S.Amount,B);
        // If the player was already touching a leaf they can always back away.
        if(After<19.2*19.2&&After+1.e-5<ThamesEntry::Range(S,S.Amount,A))return true;
    }
    return false;
}

void FThamesLife::ToggleEntry(int32 Number)
{
    FPremise& S=Shops[Number];
    S.bOpen=!S.bOpen;S.Hold=5.;
    UE_LOG(LogTemp,Display,TEXT("THAMES_ENTRY toggle=%d open=%d"),Number,S.bOpen);
}

void FThamesLife::AnimateEntries(double Delta)
{
    for(FPremise& S:Shops)
    {
        if(!S.bOpen&&S.Amount<=0.)continue;
        if(FVector::DistSquared(Visitor,S.Threshold.GetLocation())>FMath::Square(8900.)){
            S.Hold=0.;S.Amount=0.;S.bOpen=false;continue;
        }
        const bool bNear=bVisitor&&FVector::DistSquared(Visitor,S.Threshold.GetLocation())<FMath::Square(350.);
        if(bNear)S.Hold=4.;
        else if((S.Hold-=Delta)<0.)S.bOpen=false;
        const double Next=FMath::Clamp(S.Amount+Delta*(S.bOpen?1.456:-1.124),0.,1.);
        if(bNear&&Next!=S.Amount)
        {
            const FVector P=S.Threshold.InverseTransformPosition(Visitor);
            if(P.Z> -154.&&P.Z<225.)
            {
                const double Candidate=ThamesEntry::Range(S,Next,P);
                if(Candidate<22.5*22.5&&Candidate<ThamesEntry::Range(S,S.Amount,P))
                {
                    if(!S.bOpen){S.bOpen=true;S.Hold=2.;}
                    continue;
                }
            }
        }
        S.Amount=Next;
    }
}

bool FThamesLife::SetLeaf(int32 Key,FTransform& T) const
{
    const int32 Id=(Key-800)/2;
    if(!Shops.IsValidIndex(Id))return false;
    const FPremise& S=Shops[Id];
    if(S.Amount<=0.)return true;
    const double Side=Key%2?1.:-1.;
    if(S.bSlider)
    {
        const FVector2D D=ThamesEntry::Offset(S,S.Amount,Side);
        T.AddToTranslation(S.Threshold.TransformVectorNoScale(FVector(D.X,D.Y,0.)));
    }
    else T.SetRotation(T.GetRotation()*FQuat(FVector::UpVector,Side*ThamesEntry::Angle(S,S.Amount)));
    return true;
}
