#include "ThamesWalker.h"
#include "ThamesEvents96.h"
#include "ThamesRailContact107.inl"

// The two deck lines use one timekeeping coordinate but independent metre scales.
// In particular never do a global closest-point lookup where layers cross.
namespace ThamesCircuit96 {
FContact106 FCircuit::Contact106(const FThamesLife& Life,const FVector& P,double Hint,uint32 Ways)const
{
    FContact106 H;
    auto AtD=[&](double D){return Lane98(Life,D,false,Ways);};
    double S=Hint;
    for(int I=0;I<3;++I)
    {
        const FVector Point=AtD(S);
        const FVector A=(AtD(S+40.)-AtD(S-40.)).GetSafeNormal2D();
        const double Along=(P-Point)|A;
        if(FMath::Abs(Along)<.28)break;
        S=FMath::Clamp(Ahead98(S,Along,false,Ways),Hint-860.,Hint+860.);
    }
    H.Centre=AtD(S);
    const FVector V=AtD(S+56.)-AtD(S-56.);
    H.Tangent=V.GetSafeNormal2D();
    H.Side=FVector(-H.Tangent.Y,H.Tangent.X,0.);
    H.Arc=S;H.Lateral=(P-H.Centre)|H.Side;
    const double Local=Meta().Wrap(S,Length);
    H.Deck=Deck106(Course,Local,Ways);
    H.Grade=V.Z/FMath::Max(.01,V.Size2D());
    H.Bank=H.Deck?H.Deck->Cross(Local):0.;
    H.Height=H.Centre.Z+H.Lateral*H.Bank;
    if(H.Deck)
    {
        const double End=FMath::Min(Local-H.Deck->From,H.Deck->To-Local);
        const double Wide=H.Deck->Half(Local);
        H.Width=Wide;
        if(H.Deck->Way)
        {
            // Merge into the ordinary deck through the cut-out before its rail.
            const double K=FMath::Clamp(End/1190.,0.,1.);
            H.Width=FMath::Lerp(266.,H.Width,K);
        }
    }
    else
    {
        // Only used for manual lane selection. No implicit street corridor.
        H.Width=570.;
    }
    return H;
}
}

// Keep the free part of the step and only project the remaining travel
// after the actual contact plane. No return impulse or yaw correction.
FVector AThamesWalker::RailMove106(const FVector& Move,double Dt)
{
    using namespace ThamesCircuit96;
    auto& C=Ride96;
    if(C.Phase!=EPhase::Run||Move.SizeSquared2D()<.0001)return Move;
    const FVector Target=Feet+Move;
    auto H=C.Contact106(Life,Target,C.Arc,C.Fx.Ways);
    auto& Bike=Life.Rig.Bike;
    // The alternative entrance is also legal. It can be picked physically
    // without a key. Don't cross back between rails once the split has closed.
    for(const auto& J:Inside99(C.Course))
    {
        if(H.Arc<J.Start||H.Arc>J.Start+4300.||FMath::Abs(H.Lateral)<66.)continue;
        const auto Other=C.Contact106(Life,Target,H.Arc,C.Fx.Ways^J.Bit);
        if(Other.Arc<J.Start||Other.Arc>J.End||FMath::Abs(Other.Lateral)+38.>=FMath::Abs(H.Lateral)
            ||FVector::Dist2D(H.Centre,Other.Centre)>542.||FMath::Abs(Other.Height-H.Height)>62.)break;
        if(FMath::Abs(Other.Lateral)>Other.Width+15.)break;
        C.Fx.Ways^=J.Bit;
        if(C.Fx.Ways&J.Bit)C.Fx.Entered|=J.Bit;
        C.Arc=C.Contact106(Life,Feet,C.Arc,C.Fx.Ways).Arc;
        THAMES_EVENT96(Display,TEXT("R106 fork steering=%d route=%d bit=%u"),int(!!(C.Fx.Ways&J.Bit)),C.Course+1,J.Bit);
        H=Other;break;
    }
    const FVector Front=FRotator(0.,Bike.Heading,0.).Vector();
    FVector Used=FVector::ZeroVector, Travel=Move;
    const double BeforeSpeed=Bike.Speed;
    const bool Back=Bike.Reverse99>0.;
    for(int Pass=0;Pass<3;++Pass){
        const auto Touch=C.Rails107.Sweep(Feet+Used,Front,Travel,Bike.Drive.model99);
        if(!Touch.Id)return Used+Travel;
        const double Length=Travel.Size2D();
        if(Length<.001)break;
        const double Factor=FMath::Clamp(-(Touch.Normal|Travel)/Length,0.,1.);
        const double Fraction=FMath::Max(0.,Touch.T-.025/Length);
        Used+=Travel*Fraction;
        const FVector Tangent=Travel-Touch.Normal*(Travel|Touch.Normal);
        Travel=Tangent*((1.-Fraction)*(1.-.055*Factor));
        if(!Pass){
            const double Glide=FMath::Sqrt(FMath::Max(0.,1.-Factor*Factor));
            const bool Hard=Factor>.982;
            const double Loss=(C.WallCooldown106<=0.?Glide*(1.-.16*Factor):1.)*FMath::Exp(-Dt*(.105+.47*Factor));
            if(Back)Bike.Reverse99*=Hard?0.:Loss;
            else Bike.Speed*=Hard?0.:Loss;
            if(Hard){Bike.Stuck100=.64;Bike.Skid105=0.;Travel=FVector::ZeroVector;}
            Speed=Travel.GetSafeNormal2D()*(Back?Bike.Reverse99:Bike.Speed);
            if(C.WallCooldown106<=0.){
                ++C.EdgeHits106;
                THAMES_EVENT96(Display,TEXT("R107 touch route=%d s=%.2f id=%d part=%d t=%.5f approach=%.4f speed=%.1f:%.1f slide=%.4f normal=%.5f"),
                    C.Course+1,H.Arc*.01,Touch.Id,Touch.Part,Touch.T,Factor,BeforeSpeed,Bike.Speed,Travel.Size2D(),Travel|Touch.Normal);
            }
            C.WallCooldown106=.24;
            C.Edge106=(Touch.Normal|H.Side)>0.?-1.:1.;
        }
        if(Travel.SizeSquared2D()<.0001)break;
    }
    return Used;
}
bool AThamesWalker::ContactDeck106(const FVector& P,double& Height,double* Angle)const
{
    const auto& C=Ride96;
    if(!C.InMotion())return false;
    bool Near=false;
    for(const auto& Span:ThamesCircuit96::Decks106(C.Course))
        if(!Span.Way&&C.Arc>Span.From-910.&&C.Arc<Span.To+910.){Near=true;break;}
    if(!Near)return false;
    const auto H=C.Contact106(Life,P,C.Arc,C.Fx.Ways);
    if(!H.Deck||FMath::Abs(H.Lateral)>H.Width+4.)return false;
    Height=H.Height;
    if(Angle)
    {
        const FVector Dir=(P-Feet).GetSafeNormal2D();
        *Angle=FMath::RadiansToDegrees(FMath::Atan(H.Grade*(Dir|H.Tangent)+H.Bank*(Dir|H.Side)));
    }
    return true;
}
