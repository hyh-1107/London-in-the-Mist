// Included within ThamesStreets. All route coordinates are cm. The observer
// can watch an arrival indefinitely; no actor teleports at the end of a road.
static bool OffView104(const FThamesLife& L,const FVector& Point)
{
    const FVector Ray=Point-L.Sight104;
    return Ray.SizeSquared()>FMath::Square(27200.)||
        (Ray.SizeSquared()>FMath::Square(3820.)&&FVector::DotProduct(Ray,L.Watch104)<-.58*Ray.Size());
}
static int32 Point104(const Run& R,double X)
{
    const int32 K=FMath::FloorToInt(X/R.Pitch);
    return R.bClosed104?K%R.Course.Num():FMath::Clamp(K,0,R.Course.Num()-1);
}
static bool Blocks104(const Run& A,const Run& B,double Gap=38.)
{
    const FVector Delta=B.Body.GetLocation()-A.Body.GetLocation();
    if(FMath::Abs(Delta.Z)>FMath::Max(A.Height,B.Height)+18.)return false;
    if(Delta.SizeSquared2D()>FMath::Square(A.Length+B.Length+A.Width+B.Width+Gap))return false;
    auto Clear=[&](const Run& U,const Run& V){
        const FVector F=U.Body.GetUnitAxis(EAxis::Y),X=U.Body.GetUnitAxis(EAxis::X);
        const FVector Other=V.Body.GetUnitAxis(EAxis::Y);
        const double C=FMath::Abs(FVector::DotProduct(F,Other)),S=FMath::Abs(FVector::DotProduct(X,Other));
        return FMath::Abs(FVector::DotProduct(Delta,F))>U.Length+C*V.Length+S*V.Width+Gap||
            FMath::Abs(FVector::DotProduct(Delta,X))>U.Width+S*V.Length+C*V.Width+Gap;
    };
    return !Clear(A,B)&&!Clear(B,A);
}
static bool Parked104(const Run& R,const FThamesLife& World)
{
    // Only the later arrival defers. Preserve an already visible passage.
    for(int32 I:World.Motors104){
        const Run& B=World.Runs95[I];
        if(&B==&R||!B.bLive||B.bPendingClear96||B.bDepart104)continue;
        if(!B.bShowing&&R.Number104<I)continue;
        if(Blocks104(R,B,R.bDepart104?125.:46.))return true;
    }
    return false;
}
static void Seek104(Run& R,double Stamp)
{
    R.Pause=0.;R.Gate104=-1.;R.bWrapped104=false;
    R.bDepart104=false;R.bWaiting=false;
    R.Distance=Depart104(R,Stamp).Distance;
    R.Speed=R.Pace104*R.StreetSpeed104[Point104(R,R.Distance)];
    R.Body=Pose(R,R.Distance,Stamp);
    R.Ahead104=R.Distance;
}
static void Move104(Run& R,double Dt,double Stamp,FThamesLife& World)
{
    const bool Reset=R.LastClock<0.||Stamp<R.LastClock-.01||Stamp-R.LastClock>Dt+.84;
    if(Reset){
        Seek104(R,Stamp);
        if(World.Junctions105){
            World.Junctions105->Start(R,Stamp);
            R.Ahead104=R.Distance;R.Body=Pose(R,R.Distance,Stamp);
        }
        R.LastClock=Stamp;
        if(Parked104(R,World)){R.bDepart104=true;++World.StartDefers104;}
        return;
    }
    R.LastClock=Stamp;
    if(Dt<=0.)return;
    if(R.bWrapped104){
        // The end is a legal stop. Wait for wrap only after it is out of
        // view or behind the camera. The new departure is gated separately.
        if(!OffView104(World,R.Body.GetLocation())||World.Support100==R.Number104||World.Approach100==R.Number104)return;
        R.bShowing=false;R.bDepart104=true;R.bWrapped104=false;
        R.Distance=0.;R.Speed=0.;R.Ahead104=0.;R.Gate104=-1.;R.Pause=0.;
        R.Body=Pose(R,0.,Stamp);
    }
    if(R.bDepart104){
        if(!OffView104(World,R.Body.GetLocation())||Parked104(R,World))return;
        R.bDepart104=false;++World.Releases104;
    }
    if(R.Pause>0.){R.Pause=FMath::Max(0.,R.Pause-Dt);return;}
    // Only admitted, nearby departures reach this function.
    const FVector Here=R.Body.GetLocation();
    const int32 K=Point104(R,R.Distance);
    double Room=R.bClosed104?1.e8:R.Loop-R.Distance;
    double Desired=R.StreetSpeed104[K]*R.Pace104;
    const double Slow=R.Nominal>550.?211.:199.;
    for(int32 Ahead=3;Ahead<=26;Ahead+=4){
        const int32 Next=Point104(R,R.Distance+R.Pitch*Ahead);
        const double Goal=R.StreetSpeed104[Next]*R.Pace104;
        Desired=FMath::Min(Desired,FMath::Sqrt(Goal*Goal+2.*Slow*(Ahead-2)*R.Pitch));
    }
    // Sample a short hold before a stop line, with one committed approach
    // per passage. Yield markings never trigger an abrupt mid-turn halt.
    if(R.Gate104<0.&&R.Ahead104<R.Distance+2.){
        double First=R.Distance+2560.;int32 Decision=-1;
        for(int32 I=0;I<R.Give104.Num();++I){
            if(World.Junctions105&&R.Rule104[I]==1)continue;
            double Next=double(R.Give104[I])*R.Pitch;
            if(R.bClosed104)Next+=FMath::CeilToDouble((R.Distance-Next)/R.Loop)*R.Loop;
            if(Next-R.Distance<1460.||Next>=First)continue;
            First=Next;Decision=I;
        }
        if(Decision>=0){
            const bool Sign=R.Rule104[Decision]==1;
            const FVector At=Sample(R,First);
            // Old archives with no signal table retain their fallback only.
            const double Clock=FMath::Fmod(Stamp+FMath::Abs(FMath::RoundToDouble(At.X/5300.)*7.+FMath::RoundToDouble(At.Y/5300.)*3.),25.);
            bool Cross=FMath::Abs(R.Body.GetUnitAxis(EAxis::Y).X)>.71;
            if(Sign?((Clock<11.45)==Cross||Clock>23.7):(((Decision+R.Number104)&1)==0)){
                R.Gate104=First;R.NextStop=Sign?2.88+FMath::Fmod(Clock,1.63):.742;
            }
            R.Ahead104=First+30.;
        }else R.Ahead104=R.Distance+505.;
    }
    if(R.Gate104>=R.Distance)Room=FMath::Min(Room,R.Gate104-R.Distance);
    if(World.Junctions105)Room=FMath::Min(Room,World.Junctions105->Allow(R,Stamp));
    const bool Waiting=R.bWaiting;R.bWaiting=false;
    if(!R.bPendingClear96){
        const FVector Front=R.Body.GetUnitAxis(EAxis::Y);
        if(World.bVisitor&&World.Support100!=R.Number104&&World.Approach100!=R.Number104){
            const FVector L=R.Body.InverseTransformPositionNoScale(World.Visitor);
            if(L.Z>-133.&&L.Z<R.Height+15.&&L.Y>0.&&L.Y<2490.){
                const FVector CP=Sample(R,R.Distance+L.Y);
                const double Span=R.Width+68.+(World.BikeHere104()?86.:0.);
                if(FMath::Abs(L.X)<Span||FVector::DistSquared2D(CP,World.Visitor)<FMath::Square(Span)){
                    Room=FMath::Min(Room,FMath::Max(0.,L.Y-R.Length-(World.BikeHere104()?192.:113.)));R.bWaiting=true;
                }
            }
        }
        for(int32 I:World.Motors104){
            const Run& O=World.Runs95[I];
            if(!O.bLive||&O==&R||O.bPendingClear96||O.bDepart104)continue;
            const FVector Vec=O.Body.GetLocation()-Here;
            if(Vec.SizeSquared2D()>FMath::Square(2850.)||FMath::Abs(Vec.Z)>169.)continue;
            const double Along=FVector::DotProduct(Vec,Front);
            const FVector ODir=O.Body.GetUnitAxis(EAxis::Y);
            const double Facing=FVector::DotProduct(Front,ODir);
            const double Back=FVector::DotProduct(-Vec,ODir);
            const double Offset=FMath::Abs(FVector::DotProduct(Vec,R.Body.GetUnitAxis(EAxis::X)));
            if(Along<0.)continue;
            const double Lane=R.Width+O.Width+18.;
            const bool InLine=Offset<Lane||FVector::DistSquared2D(Sample(R,R.Distance+Along),O.Body.GetLocation())<FMath::Square(Lane);
            if(Facing>.675){
                if(!InLine)continue;
                const double Following=Along-R.Length-O.Length-93.;
                Room=FMath::Min(Room,FMath::Max(0.,Following));R.bWaiting=true;
            }else if(Facing<-.84){
                if(!InLine||Offset>Lane-22.)continue;
                // Slow at a narrow passing place. Aligned overtaking on
                // the opposite lane is never interpreted as a rear-end event.
                Desired=FMath::Min(Desired,252.);
            }else{
                // Closest approach, filtered by first-arrival precedence.
                if(Back<-O.Length-Lane||Back>2450.)continue;
                const double Cross=Front.X*ODir.Y-Front.Y*ODir.X;
                if(FMath::Abs(Cross)<.08)continue;
                const double In=(Vec.X*ODir.Y-Vec.Y*ODir.X)/Cross;
                const double Out=(Vec.X*Front.Y-Vec.Y*Front.X)/Cross;
                if(In<R.Length*.35||In>2190.||Out< -O.Length-Lane||Out>2080.)continue;
                const double ETA=(In-R.Length)/FMath::Max(132.,R.Speed);
                const double Their=(Out-O.Length)/FMath::Max(132.,O.Speed);
                if(Their>ETA+1.67||Their+(2.*O.Length+Lane)/FMath::Max(106.,O.Speed)<ETA-.42)continue;
                const bool Clear=Out-O.Length>R.Width+53.;
                if(Clear&&O.bWaiting&&O.Speed<12.)continue;
                if(Clear&&I>=6&&(In-R.Length+74.<Out-O.Length||(FMath::Abs(In-R.Length-Out+O.Length)<74.&&R.Number104<I)))continue;
                Room=FMath::Min(Room,FMath::Max(0.,In-R.Length-O.Width-113.));
                R.bWaiting=true;
            }
        }
    }
    if(!Waiting&&R.bWaiting)++World.Yields104;
    Desired=FMath::Min(Desired,FMath::Sqrt(2.*Slow*FMath::Max(Room,0.)));
    const double Prev=R.Speed;
    R.Speed=FMath::Clamp(Desired,FMath::Max(0.,Prev-460.*Dt),Prev+191.*Dt);
    R.Distance+=FMath::Clamp((Prev+R.Speed)*.5*Dt,0.,FMath::Max(Room,0.));
    if(Room<.11)R.Speed=0.;
    if(R.Gate104>=0.&&R.Distance>=R.Gate104-.31){
        R.Distance=R.Gate104;R.Gate104=-1.;R.Pause=R.NextStop;R.Speed=0.;++World.Rules104;
    }
    if(!R.bClosed104&&R.Distance>=R.Loop-.21){
        R.Distance=R.Loop;R.Speed=0.;R.bWrapped104=true;++World.ParkCount104;
    }
    R.Body=Pose(R,R.Distance,Stamp);
}
