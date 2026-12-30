#include "ThamesWalker.h"
#include "ThamesEvents96.h"

// Ride directly on the same planes the race frame draws. They have no persistent
// Chaos bodies and cannot block a walker or held door after leaving the event.
namespace RibbonSupport98
{
    struct FDeck
    {
        FVector A,D;
        double Span,Along,Across;
        FDeck(FVector From,FVector To,const FVector& Here)
        {
            A=From;D=(To-From).GetSafeNormal2D();Span=FVector::Dist2D(From,To);
            Along=(Here-A)|D;Across=FMath::Abs(((Here-A)^D).Z);
        }
    };
}
bool AThamesWalker::RacePier98(double Top,double Bottom,double& Height)
{
    const auto& C=Ride96;
    if(!C.InMotion()||!C.Fx.TookOff||C.Fx.HasFailed)return false;
    const auto& R=C.Meta();
    if(!R.Pier||R.Roof>Top||R.Roof<Bottom)return false;
    RibbonSupport98::FDeck F(R.Cut.Sample(R.Lip+572.),R.Cut.Sample(R.Edge),Feet);
    if(F.Along<0.||F.Along>F.Span||F.Across>R.Width*.54)return false;
    Ride96.Fx.OnPier=true;Height=R.Roof;
    return true;
}
bool AThamesWalker::Ramp98(const FVector& Move,FVector& Result,double& Angle)
{
    using RibbonSupport98::FDeck;
    auto& C=Ride96;
    auto& F=C.Fx;const auto& R=C.Meta();
    if(!F.WantCut||!R.Split()||F.HasFailed||F.PassedCut)return false;
    const double At=R.Offset(C.Arc);
    if(At<R.Toe-380.||At>R.Cut.Length+24.)return false;
    const FVector Target=Feet+Move;
    auto& B=Life.Rig.Bike;
    auto Air=[&](double Impulse)
    {
        bFreeDrop=true;
        LeaveLedge(Move);
        Lift=Impulse;
        Result=Feet;
        B.Grade=0.;
    };
    if(F.OnPier)
    {
        FDeck Deck(R.Cut.Sample(R.Lip+572.),R.Cut.Sample(R.Edge),Target);
        if(Deck.Along<0.||Deck.Along>Deck.Span||Deck.Across>R.Width*.54)
        {
            F.OnPier=false;
            if(Deck.Along<Deck.Span-25.)F.HasFailed=true;
            Air(0.);return true;
        }
        Result=FVector(Target.X,Target.Y,R.Roof);Angle=0.;
        return true;
    }
    if(F.TookOff)
    {
        // A short bunny hop clears the existing coping at the real garden
        // roof. Brake on the roof and you may steer / jump off it manually.
        if(F.Touched&&bRoofWalk&&R.Roof&&!R.Pier&&B.Speed>325.)
        {
            // Put the crest over the surveyed cap. Both axles must clear it,
            // including at low approach speed. Keep gravity, steering and sweeps.
            const double Lead104=FMath::Clamp(117.+B.Speed*.192,176.,485.);
            if(At>R.Edge-Lead104&&At<R.Edge){
                const double Time104=(R.Edge-At+121.)/B.Speed;
                const double Hop104=FMath::Clamp(490.5*Time104+36./Time104,351.,485.);
                Air(Hop104);return true;
            }
        }
        return false;
    }
    const FVector A=R.Cut.Sample(R.Toe),J=R.Cut.Sample(R.Lip);
    FDeck Deck(A,J,Target);
    if(!F.OnDeck)
    {
        if(Deck.Along<0.||Deck.Along>44.||Deck.Across>R.Width*.5||FMath::Abs(Feet.Z-A.Z)>25.||(Move|Deck.D)<=0.)return false;
        F.OnDeck=true;
        THAMES_EVENT96(Display,TEXT("RIBBON98 deck route=%d across=%.1f speed=%.1f"),C.Course+1,Deck.Across,B.Speed);
    }
    if(Deck.Across>R.Width*.5||Deck.Along<-.1)
    {
        F.OnDeck=false;F.HasFailed=true;Air(0.);return true;
    }
    if(Deck.Along>=Deck.Span)
    {
        F.OnDeck=false;F.TookOff=true;++F.Hops;
        // Preserve the player's horizontal velocity. Height and time of flight
        // are resolved in the normal ballistic sweep, not a scripted position.
        Air(R.Lift*FMath::Clamp(B.Speed/(R.Roof?687.:482.),.31,1.));
        THAMES_EVENT96(Display,TEXT("RIBBON98 launch route=%d speed=%.1f vertical=%.1f lateral=%.1f"),C.Course+1,B.Speed,Lift,Deck.Across);
        return true;
    }
    Angle=FMath::RadiansToDegrees(FMath::Atan2(R.Rise,Deck.Span));
    Result=FVector(Target.X,Target.Y,A.Z+R.Rise*Deck.Along/Deck.Span);
    return true;
}
