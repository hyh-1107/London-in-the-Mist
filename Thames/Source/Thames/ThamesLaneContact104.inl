// Sweeps one swept volume per motion frame, not one physics actor per prop.
// Starts in overlap may reverse. The scalar clamps forward travel, it cannot
// authorise a gate, disarm a door, disable floor tests or reposition a rider.
int32 AThamesWalker::LaneContact104(const FVector& At,const FVector& Axis,const FVector& Move,double Grade,bool Fit,double& Fraction,FVector* OutNormal)const
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_CycleStreetContact);
    Fraction=1.;
    const auto& Bike=Life.Rig.Bike;
    const int32 Spec=Bike.Active?Bike.Drive.model99:Options.Bike99;
    const auto& Geo=ThamesCycles102::Item(Spec);
    const bool Ground=!bInAir;
    const double Tilt=Ground?FMath::Clamp(FMath::Tan(FMath::DegreesToRadians(Grade)),-.147,.147):0.;
    const FVector WorldMove(Move.X,Move.Y,Tilt*FVector::DotProduct(Axis,Move));
    const FVector Origin=At+FVector(0.,0.,Ground&&Bike.Active?FMath::Clamp(Bike.Offset100,0.,14.):0.);
    auto Create=[&](double Slope){
        return ThamesLane104::Sweep(AsPoint100(Origin),AsPoint100(Axis),AsPoint100(WorldMove),float(Slope),Fit,
           Spec,float(Geo.Back),float(Geo.BackR),float(Geo.Front),float(Geo.FrontR),float(Geo.SeatRise));
    };
    auto Hit=Create(Tilt);
    if(Deck100&&Deck100->Index.root){
        Hit.Street(Deck100->Index);
        // A supported staircase can reach the front tyre before the centre rises.
        // Validate that flight with the ordinary, full tread profile, then pitch
        // the *same* collision volumes and retest every face. No ignored sites.
        if(Hit.kind==3&&Ground&&Hit.which<=2&&!Fit){
            FTread100 Tread;
            const bool Reverse=FVector::DotProduct(Axis,Move)<0.;
            if(Treads100(At,Reverse?-Axis:Axis,Tread,false)&&Tread.bSteps){
                const double Pitch=FMath::Clamp(FMath::Tan(FMath::DegreesToRadians(Tread.Grade)),-.73,.73);
                if(FMath::Abs(Pitch-Tilt)>.023){
                    Hit=Create(Pitch);
                    Hit.Street(Deck100->Index);
                }
            }
        }
        // On the last part of a descending jump the tyre can already be on
        // the next stair while the rider's centre is still above the flight.
        // Confirm support under both wheels. Only change the orientation of
        // the swept volumes: no lift, added travel or jump recovery here.
        if(Hit.kind==3&&Hit.which==0&&!Fit&&!Ground&&Lift<0.&&!bFreeDrop&&!bRoofWalk&&
           FVector::DotProduct(Axis,Move)>0.){
            FHitResult Support104;
            FTread100 Tread;
            if(Ray(At+FVector(0,0,1.22),At-FVector(0,0,14.),Support104)&&
               Support104.ImpactNormal.Z>=.64&&Treads100(Support104.ImpactPoint,Axis,Tread,true)&&
               Tread.bSteps&&Tread.Front>At.Z+2.&&Tread.Rear<=At.Z+2.&&Tread.Grade>3.){
                const double Pitch=FMath::Clamp(FMath::Tan(FMath::DegreesToRadians(Tread.Grade)),0.,.73);
                Hit=Create(Pitch);
                Hit.Street(Deck100->Index);
                if(bBatch&&Life.bRange104)
                    THAMES_EVENT96(Display,TEXT("APPROACH104 t=%.4f frame=%llu separation=%.3f grade=%.3f support=%.3f,%.3f obstructed=%d"),
                      double(CueAge),static_cast<unsigned long long>(GFrameCounter),At.Z-Support104.ImpactPoint.Z,
                      double(Tread.Grade),double(Tread.Rear),double(Tread.Front),Hit.kind);
            }
        }
    }
    const double Reach=Move.Size2D()+170.;
    if(Life.Junctions105)for(int32 K:Life.Junctions105->NearPoles){
        const auto& Post=Life.Junctions105->Posts[K];
        if(FVector::DistSquared2D(At,Post.At)>FMath::Square(Reach+Post.Radius()))continue;
        Hit.Person(AsPoint100(Post.At),Post.Radius(),Post.Height,-10000-K,3);
    }
    for(const auto& Person:Life.Bodies104){
        if(FVector::DistSquared2D(At,Person.Sole)>FMath::Square(Reach+Person.Radius))continue;
        Hit.Person(AsPoint100(Person.Sole),Person.Radius,Person.Height,Person.Key);
        if(bBatch&&Life.bRange104&&!Fit){
            // Log the rendered pose used by this move. Scene clocks intentionally
            // pause at travel transitions, so do not infer this from wall time.
            const FVector Rel104=Person.Sole-At;
            THAMES_EVENT96(Display,TEXT("NEAR104 t=%.4f frame=%llu who=%d side=%.3f lead=%.3f foot=%.3f rad=%.2f z=%.2f dx=%.3f dy=%.3f air=%d"),
                double(CueAge),static_cast<unsigned long long>(GFrameCounter),Person.Key,
                Rel104.Y*Axis.X-Rel104.X*Axis.Y,FVector::DotProduct(Rel104,Axis),Rel104.Z,double(Person.Radius),double(Person.Height),
                Move.X,Move.Y,int(bInAir));
        }
    }
    for(int32 I:Life.TrafficView104){
        if(I==Life.Support100)continue;
        const auto& R=Life.Runs95[I];
        if(!R.bLive||!R.bShowing||R.Tag!=1||R.bPendingClear96)continue;
        if(FVector::DistSquared2D(At,R.Body.GetLocation())>FMath::Square(Reach+R.Length+R.Width))continue;
        if(At.Z>R.Body.GetLocation().Z+R.Height-9.&&bRoofWalk)continue;
        Hit.Car(AsPoint100(R.Body.GetLocation()),AsPoint100(R.Body.GetUnitAxis(EAxis::Y).GetSafeNormal2D()),
            float(R.Length),float(R.Width),float(R.Height),I);
    }
    if(Hit.kind==0)return 0;
    if(OutNormal)*OutNormal=FVector(Hit.outward.x,Hit.outward.y,0.).GetSafeNormal2D();
    Fraction=FMath::Clamp(double(Hit.limit)-.13/FMath::Max(1.,Move.Size2D()),0.,1.);
    if(bBatch&&Life.bRange104){
        FVector Mark=FVector::ZeroVector;
        double Radius=0.,Length=0.,Bearing=0.;
        if(Hit.kind==2&&Life.Runs95.IsValidIndex(Hit.key)){
            const auto& Target104=Life.Runs95[Hit.key];
            Mark=Target104.Body.GetLocation();Radius=Target104.Width;Length=Target104.Length;
            Bearing=Target104.Body.GetUnitAxis(EAxis::Y).Rotation().Yaw;
        }else if(Hit.kind==3&&Hit.key<=-10000&&Life.Junctions105&&Life.Junctions105->Posts.IsValidIndex(-10000-Hit.key)){
            const auto& Post=Life.Junctions105->Posts[-10000-Hit.key];
            Mark=Post.At;Radius=Length=Post.Radius();
        }else if(Hit.kind==1){
            for(const auto& Target104:Life.Bodies104)if(Target104.Key==Hit.key){
                Mark=Target104.Sole;Radius=Length=Target104.Radius;break;
            }
        }
        THAMES_EVENT96(Display,TEXT("BARRIER104 t=%.4f frame=%llu type=%d id=%d model=%u layer=%u face=%u pad=%d fit=%d air=%d x=%.2f y=%.2f z=%.2f dx=%.3f dy=%.3f yaw=%.3f fraction=%.5f origin=%.2f,%.2f,%.2f half=%.2f,%.2f bearing=%.3f bike=%d"),
            double(CueAge),static_cast<unsigned long long>(GFrameCounter),Hit.kind,Hit.key,Hit.model,Hit.tier,Hit.facet,Hit.which,int(Fit),int(bInAir),
            At.X,At.Y,At.Z,Move.X,Move.Y,Axis.Rotation().Yaw,Fraction,Mark.X,Mark.Y,Mark.Z,Length,Radius,Bearing,Spec);
    }
    return Hit.kind;
}
