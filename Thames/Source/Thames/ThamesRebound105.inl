// A short, swept tyre slip. Never set the rider's position in the collision response.
// All displacement, including the lateral and outward impulse, goes through the
// same step, handlebar, tyre, street and pedestrian tests as ordinary cycling.
bool AThamesWalker::Deflect105(const FVector& Motion,const FVector& Wall,int32 Kind,bool Shield,bool Air)
{
    auto& Bike=Life.Rig.Bike;
    const double Before=Bike.Speed;
    if(Before<84.||Bike.Reverse99>.01||Motion.IsNearlyZero())return false;
    FVector N=Wall.GetSafeNormal2D();
    const FVector V=Motion.GetSafeNormal2D();
    const FVector Facing=FRotator(0.,Bike.Heading,0.).Vector();
    const FVector Right(-Facing.Y,Facing.X,0.);
    // Physical volume tests supply a SAT normal. Where the supporting ground,
    // door or front fork rejected the motion first, recover the near face.
    if(N.IsNearlyZero()&&!Air){
        FHitResult H;
        const FVector Hub=Feet+FVector(0,0,75.);
        if(GetWorld()->SweepSingleByChannel(H,Hub,Hub+Facing*94.+V*12.,FQuat::Identity,ECC_Visibility,
             FCollisionShape::MakeCapsule(14.f,45.f),FCollisionQueryParams(SCENE_QUERY_STAT(Thames_Rebound),true,this)))
            N=H.Normal.GetSafeNormal2D();
    }
    if(N.IsNearlyZero())N=-V;
    if(FVector::DotProduct(N,V)>0.)N=-N;
    const double Direct=FMath::Clamp(-FVector::DotProduct(V,N),0.,1.);
    FVector Along(-N.Y,N.X,0.);
    const double Grazing=FVector::DotProduct(Along,V);
    const bool First=Bike.Skid105<.01;
    const double Steer=FMath::Abs(Bike.Steer)>.7?Bike.Steer:(First?1.:FVector::DotProduct(Right,Bike.Slip105));
    if(FMath::Abs(Grazing)>.19?Grazing<0.:FVector::DotProduct(Along,Right)*Steer<0.)Along=-Along;
    const double Restitution=Shield?.46:.27;
    FVector Escape=(Along*(1.-.35*Direct)+N*(.12+Restitution*Direct)).GetSafeNormal2D();
    if(!Air){
        // Only choose the other shoulder on nearly head-on hits. A step or
        // person beside the bike can rule out both exits, in which case stop.
        auto Free=[&](const FVector& D){
            double Fraction=1.,Slope=0.;FVector Next;
            const FVector Probe=D*FMath::Min(8.,.026*Before);
            return !LaneContact104(Feet,Facing,Probe,Bike.Grade,false,Fraction)
                &&Step(Feet,Probe,Next)&&FMath::Abs(Next.Z-Feet.Z)<=22.65
                &&CycleClear(Next,Facing,Slope,false)&&!Life.TrafficAhead(Feet,Next);
        };
        if(!Free(Escape)){
            Escape=(-Along*.8+N*.49).GetSafeNormal2D();
            if(Direct<.85||!First||!Free(Escape)){
                Escape=N;
                if(!Free(Escape))return false;
            }
        }
    }
    const double Ratio=FMath::Clamp((Shield?.99:.93)-(Shield?.18:.48)*FMath::Square(Direct)
                        -(Kind==5?.13:Kind==6?.055:0.),.31,.98);
    // The same contact can span multiple frames. Charge the primary impulse
    // once; resolving a notch must not apply the full penalty per triangle.
    Bike.Speed=Before*(First?Ratio:(Direct>.81?.76:.95));
    Bike.Slip105=Escape;
    Bike.Skid105=First?.285:FMath::Max(.135,Bike.Skid105);
    Bike.Stuck100=0.;
    const double Side=FVector::DotProduct(Escape,Right);
    if(First){
        Bike.YawKick105=Side*(5.+9.*Direct);
        Bike.Knock105=FMath::Clamp(Before*(.24+.76*Direct)/940.,.09,1.);
        ++Bike.Impulse105;
        if(bBatch)THAMES_EVENT96(Display,TEXT("GLANCE105 t=%.4f code=%d air=%d shield=%d before=%.2f after=%.2f nx=%.3f ny=%.3f sideways=%.3f x=%.2f y=%.2f"),
            double(CueAge),Kind,int(Air),int(Shield),Before,Bike.Speed,N.X,N.Y,Side,Feet.X,Feet.Y);
    }
    const FVector Impulse=Escape*Bike.Speed;
    Speed.X=Impulse.X;Speed.Y=Impulse.Y;
    return true;
}
