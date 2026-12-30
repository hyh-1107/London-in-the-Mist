// One playable segment per line. Each passenger has a deterministic local timetable.
// The body is moved along the actual distance. Only the enclosing frames interpolate between stations.
void FThamesMetro::Enter(EStep Next)
{
    Step=Next;Timer=0.;Action=false;
    FromX=X;FromY=Y;
}
void FThamesMetro::StopAt(int32 Index,bool bOut)
{
    Stop=Index;Direction=bOut?1:-1;
    if(Index==0)Direction=1;
    if(Index==2)Direction=-1;
    Section=0.;Door=0.;Clock=0.;Velocity=0.;Rolling=0.;Hand=0.;
    Run=ERun::Approach;
    ApproachTime=PassingTime;
    CabFrame=Hubs[Hub].Stations[Stop].Offset(-RunAxis(Hub)*Direction*.5*Accel*ApproachTime*ApproachTime,0);
}
bool FThamesMetro::HasFloor(int32 Id,FVector& P)const
{
    // The collision must be in the ticket hall, never the street or a different underground level.
    const auto& G=Hubs[Id].Gate;
    for(int LaneIndex:{Lane,2,3,1})
    {
        const FVector Target=G.Place((LaneIndex-2)*GateSpacing,-1.848);
        FVector Contact;
        if(Walker->Floor(Target,Contact,false)&&FMath::Abs(Target.Z-Contact.Z)<13.&&Walker->CanStand(Contact))
        {P=Contact;return true;}
    }
    return false;
}
void FThamesMetro::StreamTo(int32 Id)
{
    // Keep World Partition on exactly one actual street exit. A service tunnel is never a surface
    // streaming source. Do not notify the street mover until the passenger is outside a validator.
    const auto Target=Hubs[Id].Gate.Place(0.,-1.851);
    Walker->Feet=Target;
    Walker->Body=Target;
    Walker->CurrentEye=Target.Z+Walker->EyeHeight;
    Walker->Lead=Walker->Trail=Walker->CameraPosition=Target+FVector(0.,0.,Walker->EyeHeight);
    Walker->bFirst=true;Walker->bStreaming=true;
    Walker->SetActorLocation(Target,false,nullptr,ETeleportType::TeleportPhysics);
    if(Walker->StreamPilot)Walker->StreamPilot->Reset(Target);
}
// Integrate only the rail clock. The last five seconds and all platform dwell are real time.
// The 7 s transition is linear in remaining railway time, so the ETA has a closed form.
namespace ThamesRail
{
    constexpr double FinalApproach=5.,BrakeBlend=7.;
}
double FThamesMetro::TrainRate()const
{
    if(Run!=ERun::Road||Step!=EStep::Car||RideSpeed==1)return 1.;
    const double R=Section/Travel+Travel/Accel-Clock;
    return 1.+(RideSpeed-1)*Sat((R-FinalApproach)/BrakeBlend);
}
double FThamesMetro::TravelRemaining()const
{
    if(Run!=ERun::Road||Step!=EStep::Car)return 0.;
    const double R=FMath::Max(0.,Section/Travel+Travel/Accel-Clock);
    if(RideSpeed==1||R<=FinalApproach)return R;
    return FinalApproach+(BrakeBlend/(RideSpeed-1))*FMath::Loge(TrainRate())
           +FMath::Max(0.,R-FinalApproach-BrakeBlend)/RideSpeed;
}
double FThamesMetro::DwellSeconds()const
{
    const bool End=Stop+Direction<0||Stop+Direction>2;
    if(Step==EStep::Car)return End?0.:(Stop==1?13.:7.2);
    return End?5.6:26.;
}
void FThamesMetro::TrainTime(double dt)
{
    Clock+=dt*TrainRate();
    const bool AtDoor=Step==EStep::Enter||Step==EStep::Leave;
    const bool OnBoard=Step==EStep::Car;
    const FHub& U=Hubs[Hub];
    const double Axis=Direction*RunAxis(Hub);
    const FFrame& Current=U.Stations[Stop];
    auto Change=[this](ERun Target){Run=Target;Clock=0.;};
    switch(Run)
    {
    case ERun::Off: return;
    case ERun::Approach:
        {
            const double T=FMath::Max(0.,ApproachTime-Clock);
            Velocity=Accel*T;
            Rolling=-.5*Accel*T*T;
            CabFrame=Current.Offset(Rolling*Axis,0.);
            if(T<=0.){Door=0.;Change(ERun::Opening);Chime=.61;}
            break;
        }
    case ERun::Opening:
        Door=Ease((Clock-.424)/DoorSeconds);
        if(Door>=1.)Change(ERun::At);
        break;
    case ERun::At:
        {
            if(AtDoor){Clock=0.;break;}
            // Do not strand a player in a reversing service. The end of the playable leg holds
            // for alighting. Continuing passengers at the two intermediate stops stay on board.
            const bool Finished=Stop+Direction<0||Stop+Direction>2;
            if(OnBoard&&Finished)break;
            const double Dwell=DwellSeconds();
            if(Clock>=Dwell){Change(ERun::Closing);Chime=1.61;}
            break;
        }
    case ERun::Closing:
        {
            if(AtDoor){Change(ERun::At);Door=1.;Chime=0.;break;}
            Door=1.-Ease((Clock-1.69)/DoorSeconds);
            if(Clock<3.974)break;
            if(OnBoard&&Stop+Direction>=0&&Stop+Direction<=2)
            {
                Section=U.Span[FMath::Min(Stop,Stop+Direction)];
                if(Stop==2&&Direction<0)StreamTo(Hub);
                Change(ERun::Road);
            }
            else Change(ERun::Passing);
            break;
        }
    case ERun::Road:
        {
            const double A=Travel/Accel;
            const double Total=Section/Travel+A;
            const double T=FMath::Min(Clock,Total);
            const double Brake=Total-T;
            Velocity=FMath::Min(Travel,Accel*FMath::Min(T,Brake));
            Rolling=T<A?.5*Accel*T*T:Brake<A?Section-.5*Accel*Brake*Brake:Travel*(T-.5*A);
            const double F=Ease((Rolling-174.)/(Section-348.));
            const FFrame To=U.Stations[Stop+Direction];
            // Smoothly follow the station tangents through the dark running bore. A vertical
            // clearance term keeps adjacent basements away from the carriage.
            CabFrame.P=FMath::Lerp(Current.Place(Rolling*Axis,0.),To.Place((Rolling-Section)*Axis,0.),F);
            CabFrame.P.Z-=2400.*4.*F*(1.-F);
            CabFrame.A=Current.A+FRotator::NormalizeAxis(To.A-Current.A)*F;
            if(Clock>=Total)
            {
                CabFrame=To;Stop+=Direction;Velocity=Rolling=0.;
                Change(ERun::Opening);Chime=.64;
            }
            break;
        }
    case ERun::Passing:
        {
            Velocity=FMath::Min(Travel,Clock*Accel);
            Rolling=Clock<Travel/Accel?.5*Clock*Clock*Accel:Travel*(Clock-.5*Travel/Accel);
            CabFrame=Current.Offset(Rolling*Axis,0.);
            if(Rolling>214.)
            {
                Change(ERun::Gap);Velocity=Rolling=0.;
                if(Stop!=1)Direction=Stop==2?-1:1;
            }
            break;
        }
    case ERun::Gap:
        if(Clock>4.616)StopAt(Stop,Direction>0);
        break;
    default:break;
    }
}
double FThamesMetro::Progress()const
{
    return Stop+((Run==ERun::Road&&Section>0.)?Direction*Sat(Rolling/Section):0.);
}
double FThamesMetro::Volume()const
{
    if(!Active())return 0.;
    return Step==EStep::Car?1.:Step==EStep::Platform?.73:Step==EStep::Enter||Step==EStep::Leave?.94:.13;
}
