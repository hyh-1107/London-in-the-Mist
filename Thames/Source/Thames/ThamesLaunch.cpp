#include "ThamesLife.h"
#include "ThamesDistrict.h"
namespace ThamesPassage103
{
#include "ThamesChannel103.inl"
}

// Synchronise the animated world before the camera and passenger are positioned.
// No change to the authored pedestrian clocks or the timing of other boats.
void FThamesLife::StepClock(double Delta,const FVector& Camera)
{
    if(!Host.IsValid()||!bReady)return;
    Elapsed+=Delta;
    if(!bArchitectureOnly)SelectTraffic(Camera);
    if(!bFrozen)
    {
        if(!bArchitectureOnly)Drive(Delta,Camera);
        Seconds+=Delta;
        ExtraTurn=FMath::Fmod(ExtraTurn+Delta*(WheelRate-1.),WheelPeriod);
    }
    // One city clock. Outside the landmark band no cabin, launch or dial is
    // integrated. Re-entry samples the same absolute instant, no catch-up loop.
    const FVector Centre104=bVisitor?Visitor:Camera;
    if(bRidingCabin||FVector::DistSquared(EyeCentre,Centre104)<FMath::Square(120000.))
        WheelRotation=FQuat(EyeAxis,-UE_DOUBLE_TWO_PI*FMath::Fmod(Seconds+ExtraTurn,WheelPeriod)/WheelPeriod);
    SampleTracks(&Centre104);
    if(bAlongside&&(bSailing||FVector::DistSquared(LaunchOrigin.GetLocation(),Centre104)<=FMath::Square(54200.)))
        MoveLaunch(bFrozen?0.:Delta);
}
void FThamesLife::BeginCrossing(bool bRiverLoop)
{
    if(!bAlongside||bSailing)return;
    if(bRiverLoop && !Channel.IsEmpty())
    {
        using namespace ThamesPassage103;
        // Only switch to the new chart when it shares this exact jetty and heading.
        const FWaterKey Home=Channel[0];
        const FVector Start(Course103[0].North,Course103[0].East,0.);
        if(FVector::DistSquared2D(Start,Home.Pos)<1. && Home.Head.Dot(FVector(Course103[0].Nose,Course103[0].Beam,0.))>.99999)
        {
            bSevenSpans103=true;
            ShortLength103=CourseLength;
            CourseLength=PassageLength103;
            Swap(Berth103,Channel);
            constexpr int32 Segments=UE_ARRAY_COUNT(Course103)-1;
            constexpr int32 Subdivide=14;
            Channel.Reset(Segments*Subdivide+1);
            const double Stride=CourseLength/Segments;
            for(int32 I=0;I<Segments;++I)
            {
                const FKeel103& P=Course103[I];
                const FKeel103& Q=Course103[I+1];
                const FVector U(P.North,P.East,0.),V(Q.North,Q.East,0.);
                const FVector T(P.Nose,P.Beam,0.),S(Q.Nose,Q.Beam,0.);
                for(int32 J=0;J<Subdivide;++J)
                {
                    const double A=double(J)/Subdivide;
                    const double B=A*A;
                    const FVector Pos=U+(V-U)*(B*(3.-2.*A))+(T*(A*(1.-A)*(1.-A))+S*(B*(A-1.)))*Stride;
                    const FVector Dir=(V-U)*(6.*A*(1.-A)/Stride)+T*(1.-4.*A+3.*B)+S*(3.*B-2.*A);
                    Channel.Add(FWaterKey{Pos,Dir.GetSafeNormal()});
                }
            }
            Channel[0]=Home;
            Channel.Add(Home);
            UE_LOG(LogTemp,Display,TEXT("THAMES_PASSAGE103 seven bridges %.2f m"),CourseLength*.01);
        }
    }
    UnderWay=CruiseSpeed=Reel=Gangway=0.;
    SeaRate=1.;bSailing=true;bArrived=false;
}
void FThamesLife::FinishCrossing()
{
    if(bSevenSpans103)
    {
        Swap(Channel,Berth103);
        Berth103.Empty();
        CourseLength=ShortLength103;
        bSevenSpans103=false;
    }
    bSailing=false;bArrived=true;
    Launch=LaunchOrigin;
    UnderWay=0.;Reel=0.;Gangway=0.;SeaRate=1.;CruiseSpeed=0.;
}
void FThamesLife::MoveLaunch(double Delta)
{
    if(bSailing)
    {
        // Release lines, lift plate, move and secure the vessel before allowing passengers ashore.
        const double Dt=Delta*SeaRate;
        if(UnderWay>=CourseLength)
        {
            CruiseSpeed=0.;
            Gangway=FMath::Max(0.,Gangway-Dt*.69);
            if(Gangway<=0.)Reel=FMath::Max(0.,Reel-Dt*1.28);
            if(Reel<=0.)FinishCrossing();
        }
        else if(Reel<1.)Reel=FMath::Min(1.,Reel+Dt*1.24);
        else if(Gangway<1.)Gangway=FMath::Min(1.,Gangway+Dt*.68);
        else
        {
            const double Remaining=CourseLength-UnderWay;
            const double Top=bSevenSpans103?506.:396.,Accel=42.;
            const int32 I=FMath::Clamp(FMath::FloorToInt(UnderWay/CourseLength*(Channel.Num()-1)),0,Channel.Num()-1);
            const int32 A=FMath::Max(0,I-23),B=FMath::Min(I+23,Channel.Num()-1);
            const double Curvature=(Channel[B].Head-Channel[A].Head).Length()/FMath::Max(1.,(B-A)*CourseLength/(Channel.Num()-1));
            const double BendLimit=FMath::Sqrt(34./FMath::Max(1.e-8,Curvature));
            const double Aim=FMath::Min3(Top,BendLimit,FMath::Sqrt(2.*Accel*Remaining));
            CruiseSpeed=FMath::FInterpConstantTo(CruiseSpeed,Aim,Dt,Accel);
            UnderWay=FMath::Min(CourseLength,UnderWay+Dt*CruiseSpeed);
        }
    }
    const double Index=UnderWay/CourseLength*(Channel.Num()-1);
    const int32 A=FMath::Clamp(FMath::FloorToInt(Index),0,Channel.Num()-2);
    const double U=Index-A;
    const FVector Head=FMath::Lerp(Channel[A].Head,Channel[A+1].Head,U).GetSafeNormal();
    Launch=FTransform(Head.Rotation(),FMath::Lerp(Channel[A].Pos,Channel[A+1].Pos,U));
    const FQuat Heading=(Launch.GetRotation()*LaunchOrigin.GetRotation().Inverse()).GetNormalized();
    for(const int32 Track:LaunchTracks)
    {
        FTransform& T=Tracks[Track];
        T.SetLocation(Launch.GetLocation()+Heading.RotateVector(T.GetLocation()-LaunchOrigin.GetLocation()));
        T.SetRotation((Heading*T.GetRotation()).GetNormalized());
    }
    const FTransform& Ship=Tracks[LaunchBody102];
    Deck=FTransform((Ship.GetRotation()*FQuat(FVector::UpVector,UE_DOUBLE_HALF_PI)).GetNormalized(),Ship.GetLocation());
}

bool FThamesLife::PlaceLaunch(const FInstance& Item,FTransform& T) const
{
    if(!bAlongside)return false;
    switch(Item.Local)
    {
        case 616:
        case 617:
        {
            // Recess the two leaves in the jambs while the plate is lowered.
            // The same amount governs arrival, automatic mooring and manual return.
            const double Open=1.-FMath::SmoothStep(.03,.574,Gangway);
            const double Side=Item.Local==616?-1.:1.;
            T.AddToTranslation(T.GetUnitAxis(EAxis::Y)*(Side*Open*71.6));
            return true;
        }
        case 610:
        {
            const double X=Gangway*Gangway*(3.-2.*Gangway);
            T.SetRotation(FQuat(LaunchOrigin.GetUnitAxis(EAxis::X),-X*1.468)*T.GetRotation());
            return true;
        }
        case 611:
        {
            if(Reel>.985)return false;
            T.SetScale3D(T.GetScale3D()*(1.-Reel*Reel*(3.-2.*Reel)));
            return true;
        }
        case 612:
        {
            const FQuat Q=Launch.GetRotation()*LaunchOrigin.GetRotation().Inverse();
            T.SetLocation(Launch.GetLocation()+Q.RotateVector(T.GetLocation()-LaunchOrigin.GetLocation())+FVector(0.,0.,Deck.GetLocation().Z-122.));
            T.SetRotation((Q*T.GetRotation()).GetNormalized());
            return true;
        }
        case 615:
        {
            if(CruiseSpeed<23.)return false;
            // Match the original excursion vessel's foam, keeping the bow anchored as it grows.
            const double Ease=FMath::Clamp(CruiseSpeed/337.,0.,1.);
            T.SetLocation(Launch.GetLocation()+FVector(0.,0.,122.5)-Launch.GetUnitAxis(EAxis::X)*(1.-Ease)*1200.);
            T.SetRotation(Launch.GetRotation()*FQuat(FVector::UpVector,-UE_DOUBLE_HALF_PI));
            T.SetScale3D(FVector(.36+.64*Ease,Ease,1.));
            return true;
        }
    }
    return false;
}
