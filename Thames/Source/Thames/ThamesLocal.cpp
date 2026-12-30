#include "ThamesWalker.h"
#include "ThamesMetro.h"
#include "ThamesRills.h"

void FThamesLife::IndexLocal(const FInstance& Item)
{
    Concourse.Register(Item.Local,Item.At,Item.Pivot);
    Lift.Register(Item.Local,Item.At);
    if(Item.Local==1)
    {
        Shop=FTransform(Item.At.GetRotation(),Item.Pivot);
        bBookshop=true;
    }
    if(Item.Local>=100 && Item.Local<500)
    {
        const int32 J=(Item.Local-100)/4;
        if(J>=Flock.Num())Flock.SetNum(J+1);
        Flock[J].Start=Item.At.GetLocation();
        Flock[J].End=Item.Pivot;
    }
}

void FThamesLife::StepLocal(double Delta,const FVector& Eye)
{
    Concourse.Step(Delta,bVisitor,Visitor);
    if(Delta>0.&&!Shops.IsEmpty())AnimateEntries(Delta);
    if(bBookshop && Delta>0.)
    {
        if(bVisitor&&FVector::DistSquared(Visitor,Shop.GetLocation())<FMath::Square(360.))HoldDoor=2.4;
        else if((HoldDoor-=Delta)<0.)bOpen=false;
        OpenAmount=FMath::Clamp(OpenAmount+Delta*(bOpen?1.35:-1.05),0.,1.);
    }
    Startled=0;
    if(bStreet95&&!Settings->Shows95(2))return;
    for(int32 I=0;I<Flock.Num();++I)
    {
        FRoost& B=Flock[I];
        if(FVector::DistSquared(Eye,B.Start)>FMath::Square(6800.)||Delta<=0.)continue;
        const double L=(B.End-B.Start).Size();
        if(L<1.)continue;
        const FVector Here=FMath::Lerp(B.Start,B.End,B.Run);
        const double Gap104=FVector::DistSquared(Eye,Here);
        if(Gap104>FMath::Square(7500.))continue;
        if(bRange104)BirdMax104=FMath::Max(BirdMax104,Gap104);
        const double Reach=143.+(I*23)%76;
        if(bVisitor&&FVector::DistSquared(Visitor,Here)<FMath::Square(Reach))
        {
            // Choose the farther end of the pre-traced path. Keep a dead band at the mid-point.
            const double Gap=(Visitor-B.Start).Size()-(Visitor-B.End).Size();
            if(FMath::Abs(Gap)>13.||B.Hold<=0.)B.Target=Gap>0.?0.:1.;
            B.Hold=3.75+I%5*.79;
        }
        if(B.Hold>0.){B.Hold-=Delta;++Startled;}
        else
        {
            const double Phase=Seconds*(.22+.027*(I%4))+I*7.9123;
            B.Target=.064*FMath::Clamp(2.6*FMath::Sin(Phase),0.,1.);
        }
        double Diff=B.Target-B.Run;
        const bool Wants=FMath::Abs(Diff)*L>.5;
        const double Heading=Wants?(Diff<0.?UE_DOUBLE_PI:0.):(I%2==0?.39:-.55)*FMath::Sin(Seconds*.72+I*1.187);
        const double Turn=FMath::FindDeltaAngleRadians(B.Yaw,Heading);
        B.Yaw+=FMath::Clamp(Turn,-Delta*8.65,Delta*8.65);
        B.Yaw=FMath::UnwindRadians(B.Yaw);
        const double Pace=B.Hold>0.?83.+(I*13)%33:29.;
        const double Rate=Pace*Delta/L;
        const double Step=(Wants&&FMath::Abs(Turn)<.52)?FMath::Clamp(Diff,-Rate,Rate):0.;
        B.Run+=Step;
        B.Move=FMath::FInterpTo(B.Move,(Step!=0.||FMath::Abs(Turn)>.56)?1.:0.,Delta,16.);
        B.Stride=FMath::Fmod(B.Stride+UE_DOUBLE_TWO_PI*(FMath::Abs(Step)*L/14.68+(FMath::Abs(Turn)>.56?Delta*3.55:0.)),UE_DOUBLE_TWO_PI);
    }
}

bool FThamesLife::PlaceLocal(const FInstance& Item,FTransform& T,const FVector& Eye) const
{
    const int32 Key=Item.Local;
    if(Key>=800&&Key<800+2*Shops.Num())return SetLeaf(Key,T);
    if(Key>=610&&Key<=617)return PlaceLaunch(Item,T);
    if(Key>=700&&Key<714)return ThamesRills::Place(Key-700,Seconds,T);
    if(Key>=680&&Key<=685){Concourse.Place(Key,T);return true;}
    if(Lift.Place(Key,T))return true;
    if(Key>=640&&Key<660)
    {
        if(FVector::DistSquared(T.GetLocation(),Eye)>FMath::Square(16560.))return false;
        // No translation at the feet. The clip above the waist and a gaze
        // following the customer are independent, including in pause mode.
        const FVector Customer=T.GetRotation().UnrotateVector(Eye-T.GetLocation());
        const double Dist=Customer.Size2D();
        const double Rad=FMath::Atan2(Customer.Y,Customer.X);
        const double Visit=(1.-FMath::SmoothStep(220.,540.,Dist))*
            (1.-FMath::SmoothStep(.42,1.37,FMath::Abs(Rad)))*
            (1.-FMath::SmoothStep(72.,195.,FMath::Abs(Customer.Z-147.)));
        const double Beat=Seconds*(.955+.041*(Key%5))+Key*1.0653;
        const double Idle=.060*FMath::Sin(Beat*.901)+.088*FMath::Sin(Beat*.364+2.);
        const double Attend=.39*Rad+.026*FMath::Sin(Beat*1.04);
        const double Turn=FMath::Lerp(Idle,Attend,Visit);
        T.SetRotation((T.GetRotation()*FQuat(FVector::UpVector,Turn)).GetNormalized());
        return true;
    }
    if(Key==1||Key==2)
    {
        const double U=OpenAmount*OpenAmount*(3.-2.*OpenAmount);
        T.SetRotation(T.GetRotation()*FQuat(FVector::UpVector,(Key==1?-1.:1.)*1.432*U));
        return true;
    }
    if(Key>=100 && Key<500)
    {
        if((bStreet95&&!Settings->Shows95(2))||FVector::DistSquared(Eye,T.GetLocation())>FMath::Square(6800.))return false;
        const int32 I=(Key-100)/4,Part=(Key-100)%4;
        const FRoost& B=Flock[I];
        T.SetLocation(FMath::Lerp(B.Start,B.End,B.Run));
        if(FVector::DistSquared(Eye,T.GetLocation())>FMath::Square(7500.))return false;
        T.SetRotation(T.GetRotation()*FQuat(FVector::UpVector,B.Yaw));
        const double Size=T.GetScale3D().X;
        const double P=Seconds*(2.13+.233*(I%5))+I*1.223;
        const double Peck=FMath::Pow(FMath::Max(0.,FMath::Cos(P)),5.)*(1.-B.Move)*(B.Hold>0.?0.:1.);
        const double S=B.Stride;
        if(Part<2)
        {
            const bool Head=Part==1;
            const double Nod=Head?(Peck*1.493+.065*FMath::Sin(P*1.517)+B.Move*.075):.411*Peck;
            const FQuat Sweep(FVector::UpVector,Head?.284*FMath::Sin(.66*P)*(1.-Peck):0.);
            const FQuat Bend=Sweep*FQuat(FVector::RightVector,Nod);
            const FVector Joint(2.2,0.,11.2);
            const FVector Gait((Head?.99:.25)*FMath::Sin(2.*S)*B.Move,0.,B.Move*.53*FMath::Abs(FMath::Cos(S)));
            T.AddToTranslation(T.GetRotation().RotateVector((Joint-Bend.RotateVector(Joint)+Gait)*Size));
            T.SetRotation((T.GetRotation()*Bend).GetNormalized());
        }
        else
        {
            const double Wave=(Part==2?1.:-1.)*B.Move;
            const FQuat Toe(FVector::RightVector,FMath::Sin(S)*.56*Wave);
            const FVector Hip(.2,0.,6.2);
            const FVector Offset(0.,0.,FMath::Max(0.,Wave*FMath::Cos(S))*1.27);
            T.AddToTranslation(T.GetRotation().RotateVector((Hip-Toe.RotateVector(Hip)+Offset)*Size));
            T.SetRotation((T.GetRotation()*Toe).GetNormalized());
        }
    }
    return true;
}

bool AThamesWalker::AtDoor() const
{
    if(bFlying||bWaiting||bTour||bInAir)return false;
    if(!Life.Shops.IsEmpty())return Life.DoorFacing(Feet,Look.Vector())!=INDEX_NONE;
    if(!Life.bBookshop)return false;
    const FVector D=Life.Shop.InverseTransformPosition(Feet);
    return D.X<=46. && D.X>=-225. && FMath::Abs(D.Y)<143. && FMath::Abs(D.Z)<54. &&
        FVector::DotProduct(Life.Shop.GetUnitAxis(EAxis::X),Look.Vector())>.17;
}

FString AThamesWalker::Interaction() const
{
    if(Resting())return TEXT("E    起身    ·    鼠标环顾    V  切换视角");
    if(Metro)
    {
        const auto Fare=Metro->Prompt();
        if(!Fare.IsEmpty())return Fare;
    }
    if(!Riding()){const FString Home=HomeHint96();if(!Home.IsEmpty())return Home;}
    if(Riding()||NearbyRide()!=EVisit::Shore)return RidePrompt();
    if(AtDoor())
    {
        if(Life.bFrozen)return TEXT("F9    恢复城市时间");
        const int32 Number=Life.DoorFacing(Feet,Look.Vector());
        if(Life.Shops.IsValidIndex(Number))
        {
            const auto& S=Life.Shops[Number];
            return FString::Printf(TEXT("E    %s    ·    %s"),S.bOpen?TEXT("关门"):(S.bSlider?TEXT("打开移门"):TEXT("开门")),*S.Name);
        }
        return Life.bOpen?TEXT("E    关门     ·     Foyles 书店"):TEXT("E    推开玻璃门     ·     Foyles 书店");
    }
    if(const FString LocalStampHint=WalkUpHint98();!LocalStampHint.IsEmpty())return LocalStampHint;
    if(FindBench()!=INDEX_NONE)return TEXT("E    坐在长椅上");
    if(!Life.bAlongside&&!bFlying&&!bInAir&&!bTour&&!bCamera&&UI.Idle100<6.4&&
        FVector::DistSquared(Feet,FVector(-5094.69,4850.446,266.))<410.*410.)
        return TEXT("伦敦眼码头    ·    观景平台    /    游船暂停载客");
    return FString();
}

bool AThamesWalker::Use(bool bLongCruise)
{
    if(Resting()){LeaveBench();return true;}
    if(Metro&&Metro->Use())return true;
    if(!Riding()&&HomeUse96())return true;
    if(Riding())
    {
        if(AboardMode==EVisit::Lift)
        {
            if(!Life.bFrozen)Life.Lift.OtherEnd();
        }
        else if(AboardMode==EVisit::Eye)Leave(true);
        else if(!Life.bSailing)
        {
            if(Life.bArrived)Leave(true);
            else if(!Life.bFrozen)Life.BeginCrossing(bLongCruise);
        }
        return true;
    }
    const EVisit Choice=NearbyRide();
    if(Choice==EVisit::Lift)
    {
        TakeLift(Life.Lift.Nearest(Feet,Look.Vector()));
        return true;
    }
    if(Choice!=EVisit::Shore)
    {
        if(!Life.bFrozen)Board(Choice);
        return true;
    }
    if(AtDoor()&&!Life.bFrozen)
    {
        const int32 Number=Life.DoorFacing(Feet,Look.Vector());
        if(Life.Shops.IsValidIndex(Number)){Life.ToggleEntry(Number);return true;}
        Life.bOpen=!Life.bOpen;
        Life.HoldDoor=2.4;
        return true;
    }
    if(UseWalkUp98())return true;
    return SitOnBench();
}
