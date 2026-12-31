// After the circuit controller has planned a lane and a safe speed.
// No correction to distance, time, position or to the player's controls.
{
    const bool Leisure=C.Style==LondonRide::Mode::Leisure;
    const bool Expert=C.Style==LondonRide::Mode::Manual;
    const double Kph=B.Drive.SpeedScale99();
    const double Windup=FMath::Clamp(Options.SpeedScale*19.4,18.6,21.50)*Kph;
    const double Proximity=FMath::SmoothStep(320.,4200.,Gap);
    const double Limit=(Leisure?.947:Expert?1.011:1.)-I*(Leisure?.014:.009);
    const double AttackPace=FMath::Min(26.6,Windup*(Limit+(1.-Limit)*Proximity));
    const double Left107=End-A.Progress;
    // Recover on technical approaches; riders rotate turns on the front.
    const double Energy=B.Drive.reserve;
    const double EffortWindow=FMath::Fmod(C.Time+I*3.12,14.35+I*.89);
    const double BurstWindow=10.6-.47*I+Proximity*2.7+(Expert?.85:Leisure?-.62:0.);
    const bool Chase=Gap>800.&&Energy>.115;
    const bool ExitCorner=A.Pace<1485.&&Safe>A.Pace+87.;
    const bool FinalSprint=Left107<25800.+I*2210.&&Energy>.018;
    const bool Pacing=EffortWindow<BurstWindow||ExitCorner||Close||Chase||Slope106>2.5;
    const bool EarlyEase=Safe<.84*AttackPace*100.&&A.Pace>Safe-88.;
    const bool Preserve=Energy<.17+I*.009&&Gap<1040.&&Left107>29000.;
    // Two attackers keep going. The rouleur and the sprinter sit up
    // when they have broken away, then counter as a wheel closes in.
    // Only change their pedal effort. No throttle cuts on a descent,
    // no brake orders based on the gap and no position corrections.
    const double Break107=I==2?FMath::SmoothStep(630.,2900.,-Gap):
                           I==3?FMath::SmoothStep(240.,1520.,-Gap):0.;
    const double Rest107=Break107*FMath::SmoothStep(14900.,27600.,Left107);
    const bool Launch=FinalSprint||((!Preserve||ExitCorner)&&Pacing&&Rest107<.63);
    In.peloton107=true;
    In.mode=Leisure?LondonRide::Mode::Leisure:LondonRide::Mode::Sport;
    In.brake=A.Pace>Safe+39.;
    In.pedal=!In.brake&&!EarlyEase&&A.Pace<Safe+12.;
    In.sprint=In.pedal&&Launch&&A.Surge<.01;
    const double Cruise107=FMath::Lerp(13.88,I==3?9.64:10.84,Rest107)*Kph;
    In.target=In.sprint?FMath::Lerp(AttackPace,Cruise107,Rest107):FMath::Min(Cruise107,Safe*.01);
    if(Rest107>.55&&A.Pace>In.target*100.+46.)In.pedal=false;
    // Use an actual wheel ahead. Don't draft somebody on a different bridge,
    // a return road, or at the other side of a hairpin.
    const FVector Unit107=F.GetSafeNormal2D();
    const FVector Axle107=Ahead(0.)+(FVector::UpVector^Unit107)*A.Lane;
    In.draft=0.;
    auto Wheel107=[&](const FVector& Lead,double Forward,double Pace107){
        if(Forward<135.||Forward>1800.||Pace107<430.)return;
        const FVector V=Lead-Axle107;
        if(FMath::Abs(V.Z)>145.||(V|Unit107)<Forward*.89)return;
        const double Lateral=FMath::Abs((Unit107^V).Z);
        const double Tow107=(1.-FMath::SmoothStep(255.,1800.,Forward))*(1.-FMath::SmoothStep(75.,205.,Lateral));
        In.draft=FMath::Max(In.draft,Tow107);
    };
    if(!bInAir&&FMath::Abs(FRotator::NormalizeAxis(F.Rotation().Yaw-Life.Rig.Bike.Heading))<24.)
        Wheel107(Feet,Gap,Life.Rig.Bike.Speed);
    for(const auto& Other:C.Pack)if(&Other!=&A&&Other.Ended<=0.&&Other.Air99<0.&&Other.Progress>A.Progress+135.&&Other.Progress<A.Progress+1800.){
        const auto* Fork107=C.InsideAt99(Here,false);
        if(Fork107&&((Other.Ways^A.Ways)&Fork107->Bit))continue;
        const auto Lead107=C.Lane98(Life,Other.Progress,Other.Cut,Other.Ways)+(FVector::UpVector^Unit107)*Other.Lane;
        Wheel107(Lead107,Other.Progress-A.Progress,Other.Pace);
    }
}
