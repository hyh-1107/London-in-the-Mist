#include "ThamesCivic104.h"
#include "ThamesLife.h"
#include "ThamesJunction105.h"
#include "ThamesMetro.h"
#include "ThamesEvents96.h"
namespace City104::Motion104
{
    static double S(double T){return FMath::Sin(T*UE_DOUBLE_TWO_PI);}
    static double Unit(double Age){return Age-FMath::FloorToDouble(Age);}
    static double Ramp(double A,double B,double T){
        const double R=FMath::Clamp((T-A)/(B-A),0.,1.);
        return R*R*(3.-2.*R);
    }
    static double Bell(double A,double B,double C,double D,double T){return Ramp(A,B,T)*Ramp(D,C,T);}
    static double Orient(double A,double B,double K){return A+K*FMath::FindDeltaAngleDegrees(A,B);}
    static double Travel(double T,double Edge=.18)
    {
        // Integrate a trapezoidal speed profile. Both ends stop at zero speed.
        T=FMath::Clamp(T,0.,1.);
        if(T<Edge)return .5*T*T/(Edge*(1.-Edge));
        if(T>1.-Edge)return 1.-.5*FMath::Square(1.-T)/(Edge*(1.-Edge));
        return (T-Edge*.5)/(1.-Edge);
    }
    static FVector Flight(const FVector& A,const FVector& B,double T,double Height)
    {
        T=FMath::Clamp(T,0.,1.);
        return FMath::Lerp(A,B,T)+FVector(0.,0.,4.*T*(1.-T)*Height);
    }
}
void FThamesQuarter104::Walk(const City104::FCall& C,double Position,City104::FPlay& V,bool Reverse)const
{
    if(C.N<2||C.Length<.4f)return;
    const double D=FMath::Clamp(Position,0.,1.)*C.Length;
    int32 Lo=C.First,Hi=C.First+C.N-1;
    while(Lo+1<Hi){
        const int32 Mid=(Lo+Hi)/2;
        if(Knots[Mid].AtCm<=D)Lo=Mid;else Hi=Mid;
    }
    const auto& A=Knots[Lo];const auto& B=Knots[Hi];
    const double U=FMath::Clamp((D-A.AtCm)/FMath::Max(.01f,B.AtCm-A.AtCm),0.,1.);
    const FVector Spot(A.At),End(B.At);
    FVector Ahead=(End-Spot).GetSafeNormal2D();
    if(Lo>C.First&&D<A.AtCm+23.){
        const FVector Back=(Spot-FVector(Knots[Lo-1].At)).GetSafeNormal2D();
        Ahead=FMath::Lerp(Back,Ahead,.5+.5*FMath::Min(1.,(D-A.AtCm)/23.));
    }
    if(Hi+1<C.First+C.N&&D>B.AtCm-23.){
        const FVector More=(FVector(Knots[Hi+1].At)-End).GetSafeNormal2D();
        Ahead=FMath::Lerp(Ahead,More,.5*FMath::Max(0.,1.-(B.AtCm-D)/23.));
    }
    V.Origin=FMath::Lerp(Spot,End,U);
    V.Face=Ahead.Rotation().Yaw+(Reverse?180.:0.);
    V.Gait=(Reverse?-D:D)/(C.Job==City104::Act::Run?167.:C.Rules&City104::Junior?97.:126.);
    V.bReversed=Reverse;
}
void FThamesQuarter104::Sample(const City104::FCall& C,City104::FPlay& V,const FThamesLife& Life,double Clock) const
{
    using namespace City104;
    using namespace City104::Motion104;
    const double T=Unit(Clock/C.Period+C.Offset);
    const double Contact=Bell(.04,.151,.246,.339,T);
    const double Exchange=Bell(.43,.51,.687,.74,T);
    const double Drink=Bell(.091,.19,.24,.35,T);
    const double Idle=Bell(.57,.69,.81,.914,T);
    const auto Job=C.Job;
    V.Clock=Clock+C.Offset*3.61;V.Phase=T;
    V.Face=C.Face;V.Aim=C.Aim;V.Origin=FVector(Knots[C.First].At);
    V.Thing=C.Object;
    V.Sit=(C.Rules&Seated)?1.:0.;
    if(C.Signal105>=0&&Life.Junctions105){
        double X=0.,Speed=0.,Turn=0.;bool Returning=false;
        if(!Life.Junctions105->Walk(C.Signal105,Life.Seconds,C.Length,C.Seed,X,Speed,Returning,Turn)){V.bShow=false;return;}
        Walk(C,X,V,Returning);
        V.Face+=Turn;V.Velocity=Speed;
        if(Life.Settings->Weather==5&&(C.Seed&3)!=1)V.Thing=Item::Umbrella;
        return;
    }
    auto WalkLeg=[&](double From,double End,bool Reverse){
        const double A=(T-From)/(End-From);
        const double Fwd=Travel(A);
        Walk(C,Reverse?1.-Fwd:Fwd,V,Reverse);
        V.Velocity=C.Length*FMath::Min(1.,FMath::Clamp(FMath::Min(A,1.-A)/.18,0.,1.))/(C.Period*(End-From)*.82);
    };
    auto OutAndBack=[&](double A,double B,double D,double E,double EndLook){
        if(C.N<2)return;
        double Stance=C.Face;
        if(T<A){
            const double Target=(FVector(Knots[C.First+1].At)-V.Origin).Rotation().Yaw;
            V.Face=Orient(Stance,Target,Ramp(A-.043,A,T));return;
        }
        if(T<B){WalkLeg(A,B,false);return;}
        if(T<D){
            Walk(C,1.,V);
            const double Next=V.Face+180.;
            const double EndPose=Orient(V.Face,EndLook,Ramp(B,B+.047,T));
            V.Face=Orient(EndPose,Next,Ramp(D-.049,D,T));return;
        }
        if(T<E){WalkLeg(D,E,true);return;}
        Walk(C,0.,V,true);V.Face=Orient(V.Face,Stance,Ramp(E,E+.053,T));
    };
    switch(Job)
    {
    case Act::Clerk:case Act::Barista:case Act::Seller:case Act::Host:
        V.Work=FMath::Max(Contact,Exchange);
        V.Look=.18+.81*Contact;
        V.Reach=Bell(.052,.142,.165,.241,T)*.91+Bell(.56,.628,.671,.74,T)*.62;
        V.Chat=Idle;
        V.Face+=S(T)*9.+S(T*2.)*5.;
        V.Lean=Contact*5.;break;
    case Act::Order:case Act::Browse:case Act::CheckIn:case Act::Books:
    case Act::Drink:
    {
        const bool Retail=Job==Act::Browse||Job==Act::Books;
        V.Look=.9*Contact+.72*Exchange;
        V.Work=Job==Act::Drink?Drink:Contact;
        V.Chat=Job==Act::Order||Job==Act::CheckIn?Contact:.5*Exchange;
        V.Reach=Retail?Bell(.023,.084,.122,.197,T):.55*Bell(.03,.084,.135,.171,T);
        V.Lean=4.*Contact;
        const double TimeForWalk=FMath::Clamp(C.Length/(C.Period*83.),.077,.201);
        const double FaceTill=C.Family()==Area::Shop&&Life.Shops.IsValidIndex(C.Number())?
            Life.Shops[C.Number()].Threshold.Rotator().Yaw:C.Face;
        OutAndBack(.315,.315+TimeForWalk,.732,.732+TimeForWalk,FaceTill);
        V.bHold=(!Retail||Job==Act::Books||C.Object==Item::Tote||T>=.073);
        break;
    }
    case Act::Lunch:case Act::Guest:case Act::Seat:case Act::Read:case Act::Table:case Act::BenchRay:
        V.Work=Drink;V.Look=Job==Act::Read?1.:.55*Exchange;
        V.Chat=Job==Act::Guest?Exchange:0.;
        V.Face+=S(T)*1.8;V.Lean=Idle*7.;break;
    case Act::Portrait:case Act::Tourist:case Act::Snap:case Act::Sketch:case Act::Map:
    case Act::Talk:case Act::Greet:case Act::Briefcase:case Act::Picnic:case Act::Watch:
    case Act::Pray:case Act::Scene:case Act::Angler:case Act::Guard:case Act::Conductor:
        V.Work=Bell(.036,.133,.32,.41,T);
        V.Chat=(Job==Act::Talk||Job==Act::Greet||Job==Act::Picnic)?Contact+Exchange:0.;
        V.Look=.45+.5*V.Work;V.Face+=S(T)*(1.-V.Work)*14.;
        V.Lean=(Job==Act::Pray?17.:4.)*Idle;
        if(C.N>1)OutAndBack(.427,.579,.726,.909,C.Face+31.);
        break;
    case Act::Stretch:case Act::Exercise:case Act::Tidy:case Act::Garden:case Act::Keeper:case Act::BirdFeed:
        V.Work=Contact+Exchange;V.Look=V.Work;V.Lean=V.Work*(Job==Act::Stretch?0.:21.);
        V.Reach=Job==Act::BirdFeed?Contact:0.;
        V.Face+=15.*S(T);
        if(C.N>1)OutAndBack(.302,.458,.764,.934,C.Face-28.);
        break;
    case Act::Queue:case Act::WaitLine:case Act::Board:case Act::Platform:case Act::Disembark:
        V.Face+=S(T)*13.+S(2.*T)*3.;V.Chat=.84*Exchange;V.Work=Contact;
        if(C.N>1){
            if(Job==Act::Queue||Job==Act::Board){
                // Unidirectional queue, only behind the barriers. The seam is hidden at the end of the walking path.
                const double D=FMath::FloorToDouble(T*6.),U=Unit(T*6.);
                const double R=Travel((U-.34)/.59);
                Walk(C,(D+R)/6.,V);
                V.Velocity=Bell(.325,.41,.85,.946,U)*C.Length/(C.Period*.5);
                V.bShow=T>.018&&T<.976;
            }else OutAndBack(.31,.494,.693,.925,C.Face);
        }
        break;
    case Act::Walk:case Act::Jog:case Act::Run:case Act::Stroll:case Act::Avenue:case Act::DogWalk:
    case Act::Glide:case Act::Cycle:
        if(C.Rules&Motion){
            Walk(C,T,V);V.Velocity=C.Length/C.Period;
            int32 Loops=FMath::Max(1,FMath::RoundToInt(C.Length/(Job==Act::Run||Job==Act::Jog?169.:127.)));
            V.Gait=T*Loops;
        }else{
            const double D=FMath::Clamp(.5-.84/C.Period,.32,.48);
            if(T<D)WalkLeg(0.,D,false);
            else if(T<.5){Walk(C,1.,V);V.Face+=180.*Ramp(D,.5,T);}
            else if(T<.5+D)WalkLeg(.5,.5+D,true);
            else{Walk(C,0.,V,true);V.Face+=180.*Ramp(.5+D,1.,T);}
        }
        if(Job==Act::Jog||Job==Act::Run)V.Lean+=5.;
        if(C.Family()==Area::Lane&&C.Value>.02)
            V.Origin+=FVector::CrossProduct(FVector::UpVector,FRotator(0.,V.Face,0.).Vector())*(C.Value*100.);
        if(Life.Settings->Weather==5&&Job!=Act::Run&&Job!=Act::Jog&&Job!=Act::DogWalk&&(C.Seed&3)!=1)V.Thing=Item::Umbrella;
        break;
    case Act::Train:
    {
        const auto Rail=Life.Metro104.Pin();
        if(!Rail||!Rail->Ready||!Rail->Active()||Rail->Hub!=C.Number()/1000||
           Rail->Run==FThamesMetro::ERun::Off||Rail->Run==FThamesMetro::ERun::Gap){
            V.bShow=false;break;
        }
        const auto& Frame=Rail->CabFrame;
        const auto Local=V.Origin;
        // Use exactly the cushion lattice that Slot() uses. It moves with the car,
        // including the change of yaw through a tunnel. Let an approaching game
        // character claim any cushion, including a previously occupied one.
        const bool Share=Rail->Step==FThamesMetro::EStep::Car;
        if(Share&&((FMath::Abs(Rail->X-Local.Y*.01)<.46&&FMath::Abs(Rail->Y-Local.X*.01)<.60)
            ||(Rail->Seated&&FMath::Abs(Rail->GoalX-Local.Y*.01)<.27&&FMath::Abs(Rail->GoalY-Local.X*.01)<.29))){
            V.bShow=false;break;
        }
        V.Origin=Frame.Place(Local.Y*.01,Local.X*.01,Local.Z*.01);
        V.Face+=Frame.A+S(T)*3.9;
        V.Aim=V.Origin+FRotator(0,V.Face,0).Vector()*56.+FVector(0,0,112.);
        V.Work=Exchange;V.Look=Contact+.33;V.Lean=6.+Idle*5.;break;
    }
    case Act::RideEye:
    {
        const int32 Pod=C.Number()%100;
        if(!Life.Pods.IsValidIndex(Pod)){V.bShow=false;break;}
        const FVector Pivot=Life.Pods[Pod];
        const FVector Centre=Pivot+Life.SeatOffset(Pivot);
        const auto Plane=Life.EyeAxis.Rotation();
        const FVector Local=V.Origin;
        V.Origin=Centre+Plane.RotateVector(Local);
        V.Face+=Plane.Yaw+11.*S(T);
        V.Aim=V.Origin+FRotator(-.2,V.Face,0).Vector()*830.+FVector(0,0,144.);
        V.Look=1.;V.Work=Contact;V.Chat=.44*Idle;
        // Sightlines from the two ends must remain free, even at 30x.
        if(Life.bRidingCabin&&Life.ActivePivot.Equals(Pivot,.2)&&FVector::Dist2D(Life.Visitor,V.Origin)<95.)V.bShow=false;
        break;
    }
    case Act::Deck:
        if(!Life.bAlongside){V.bShow=false;break;}
        V.Origin=Life.Deck.TransformPosition(V.Origin);
        V.Face+=Life.Deck.Rotator().Yaw+10.*S(T);
        V.Aim=V.Origin+FRotator(0.,V.Face,0.).Vector()*420.+FVector(0.,0.,145.);
        V.Work=Contact;V.Look=1.;V.Chat=.54*Exchange;break;
    case Act::Sport:
    {
        const double Beat=Unit(T*5.);
        const double Rest=Bell(.0,.091,.146,.281,Beat)+.4*Ramp(.911,1.,Beat);
        const double Air=Ramp(.223,.269,Beat)*Ramp(.972,.951,Beat);
        const double Arc=FMath::Clamp((Beat-.238)/.724,0.,1.);
        V.Jump=4.*Arc*(1.-Arc)*Air*(41.+14.*S(T));
        V.Origin.Z+=V.Jump;V.Lean=14.*Rest-7.*Air;V.Work=Rest;V.Bounce=Air;
        V.Face+=7.*S(T)+3.2*S(T*5.);V.Look=.48;break;
    }
    case Act::Nursery:
        OutAndBack(.335,.487,.762,.94,C.Face-18.);
        V.Work=.5+.5*S(T*7.);V.Reach=V.Work*(1.-FMath::Clamp(V.Velocity*.016,0.,1.));
        V.Look=.72;V.Lean=V.Reach*14.;break;
    case Act::Swing:case Act::BabySwing:
        V.Sit=1.;V.Work=S(T)*.5+.5;V.Lean=-7.+8.*S(T);break;
    case Act::Rocker:
        V.Sit=1.;V.Work=Contact;V.Lean=12.+7.*S(T);break;
    case Act::Climb:
        OutAndBack(.07,.42,.57,.92,C.Face);
        V.Face=C.Face;V.Climb=Bell(.015,.079,.926,.992,T);V.Lean=6.;break;
    case Act::DownSlide:
    {
        // Value holds two indices. Walk the ship deck and every board of the
        // sagging bridge before sitting down at the lip of a chute.
        const int32 Code=FMath::RoundToInt(C.Value),Lip=Code/100,Toe=Code%100;
        if(Lip<2||Toe<=Lip||Toe>C.N-2||C.Length<100.){V.bShow=false;break;}
        const double Up=Knots[C.First+1].AtCm,Deck=Knots[C.First+Lip].AtCm-Up;
        const double Rail=Knots[C.First+Toe].AtCm-Up-Deck;
        const double Back=C.Length-Knots[C.First+Toe].AtCm;
        const double A=Up/71.3+.26,B=A+Deck/128.+.55;
        const double Run=FMath::Clamp(.84+Rail/370.,1.112,2.31);
        const double D=B+Run,E=D+.821,F=E+Back/139.+.29;
        const double At=T*F;
        auto Part=[&](int32 From,int32 Stop,double R,double Rate){
            const double P=Knots[C.First+From].AtCm,Q=Knots[C.First+Stop].AtCm;
            Walk(C,FMath::Lerp(P,Q,R)/C.Length,V);
            V.Velocity=Rate;
        };
        if(At<A){
            Part(0,1,Travel(At/A,.111),0.);V.Face=C.Face;
            V.Climb=Bell(0.,.15,A-.25,A+.02,At);V.Lean=5.;
            V.Gait=(Knots[C.First+1].AtCm*Travel(At/A,.111))/52.;
        }else if(At<B){
            const double U=(At-A)/(B-A);
            Part(1,Lip,Travel(U,.147),Deck/(B-A)*Bell(A,A+.164,B-.53,B-.215,At));
            V.Sit=Ramp(B-.546,B,At);
            V.Face=Orient(C.Face,V.Face,Ramp(A,A+.266,At));
        }else if(At<D){
            const double U=(At-B)/Run;
            Part(Lip,Toe,FMath::Lerp(U*U,Ramp(0.,1.,U),.58),0.);
            V.Sit=1.;V.Lean=9.*S(U*.6);V.Work=U;
        }else if(At<E){
            Part(Lip,Toe,1.,0.);
            V.Sit=Ramp(E-.048,D+.069,At);V.Lean=Bell(D,D+.267,E-.18,E,At)*17.;
        }else{
            const double U=(At-E)/(F-E);
            Part(Toe,C.N-1,Travel(U,.08),Back/((F-E)*.92)*Bell(.0,.09,.91,1.,U));
            V.Face=Orient(V.Face,C.Face,Ramp(.93,1.,U));
        }
        // Hips in the seated pose are 55 cm over ground. Move the root so the
        // actual seat touches the slide surface, not a second imaginary chair.
        V.Origin.Z-=V.Sit*46.*C.Height*.759;
        break;
    }
    case Act::Basket:case Act::Block:
    {
        // One ball for two players. Gather, release, ballistic jump shot, through
        // the measured rim, rebound off the court and a return from the receiver.
        if(C.N<2)break;
        const bool Shooter=Job==Act::Basket;
        FVector Throw(Knots[C.First].At),Recover(Knots[C.First+1].At);
        if(!Shooter)Swap(Throw,Recover);
        const FVector Rim=C.Aim;
        FVector Forward=(Rim-Throw).GetSafeNormal2D();
        const FVector Side=FVector::CrossProduct(FVector::UpVector,Forward);
        const FVector F=(Rim-Recover).GetSafeNormal2D();
        V.Aim=Rim;V.Look=.83;V.Face=(Shooter?Forward:F).Rotation().Yaw;
        V.Work=Shooter?Contact:Exchange;
        V.Jump=Shooter?28.*4.*FMath::Max(.0,(T-.217)/.101)*FMath::Max(.0,(.318-T)/.101):
            15.*4.*FMath::Max(.0,(T-.48)/.089)*FMath::Max(.0,(.569-T)/.089);
        V.Origin.Z+=V.Jump;
        if(!Shooter){
            V.Face=Orient(V.Face,(Throw-Recover).Rotation().Yaw,Bell(.5,.593,.83,.973,T));break;
        }
        const double Size=C.Height;
        const FVector Z(0.,0.,1.);
        V.bInAir=true;
        V.Thing=Item::Ball;
        const FVector Palm=Throw+(Forward*32.+Side*29.+Z*103.)*Size;
        const FVector Set=Throw+(Forward*35.+Z*126.)*Size;
        const FVector High=Throw+(Forward*35.+Z*182.)*Size+Z*26.;
        const FVector Drop=FVector(Rim.X,Rim.Y,Recover.Z+12.);
        const FVector Secure=Recover+F*31.+Z*119.;
        const FVector Chest=Recover+(Throw-Recover).GetSafeNormal2D()*39.+Z*126.;
        if(T<.125||T>.875){
            const double Beat=Unit((T<.125?T+.125:T-.875)*16.);
            const double Bounce=FMath::Abs(2.*Beat-1.);
            V.Bounce=Bounce*(2.-Bounce)-.51;
            V.Prop=Palm-Z*(Palm.Z-Throw.Z-12.)*FMath::Square(1.-Bounce);
        }else if(T<.197)V.Prop=FMath::Lerp(Palm,Set,Ramp(.125,.197,T));
        else if(T<.266)V.Prop=FMath::Lerp(Set,High,Ramp(.197,.266,T));
        else if(T<.404)V.Prop=Flight(High,Rim,(T-.266)/.138,112.);
        else if(T<.49){
            const double U=(T-.404)/.086;
            V.Prop=FMath::Lerp(Rim,Drop,.581*U+.419*U*U);
        }else if(T<.57)V.Prop=Flight(Drop,Secure,(T-.49)/.08,36.);
        else if(T<.647)V.Prop=FMath::Lerp(Secure,Chest,Ramp(.57,.647,T));
        else if(T<.811)V.Prop=Flight(Chest,Set,(T-.647)/.164,51.);
        else V.Prop=FMath::Lerp(Set,Palm,Ramp(.811,.875,T));
        break;
    }
    case Act::Football:case Act::Tennis:case Act::Return:case Act::Cricket:case Act::Volley:
    {
        if(C.N<2)break;
        const bool Back=Job==Act::Return||(C.Rules&Fixed)!=0;
        const FVector A=FVector(Knots[C.First].At),B=FVector(Knots[C.First+1].At);
        const FVector F=(B-A).GetSafeNormal2D();
        const FVector Side=FVector::CrossProduct(FVector::UpVector,F);
        const double U=Unit(T+(Back?.5:0.));
        V.Face=F.Rotation().Yaw;V.Look=.68;V.Aim=B+FVector(0,0,95.);
        V.Work=Bell(.05,.104,.149,.239,U);V.Lean=3.+V.Work*5.;
        V.Origin+=Side*(S(U)*14.);
        const bool Pitch=Job==Act::Football;
        const bool TableTennis=C.Value>.5;
        const double Height=Pitch?11.:TableTennis?99.:Job==Act::Cricket?72.:94.;
        const FVector Start=A+F*39.+Side*(Pitch?13.:32.)+FVector(0.,0.,Height);
        const FVector End=B-F*39.-Side*(Pitch?13.:32.)+FVector(0.,0.,Height);
        const double X=Unit(T-.128),P=Unit(X*2.);
        const FVector From=X<.5?Start:End,To=X<.5?End:Start;
        if(Pitch||C.Job==Act::Volley)V.Prop=Flight(From,To,P,Pitch?4.:212.);
        else{
            // One bounce in the receiving half and an asymmetric arc on either side.
            const double Split=TableTennis?.676:Job==Act::Cricket?.766:.794;
            const FVector Bounce=FMath::Lerp(From,To,Split)+FVector(0.,0.,(TableTennis?78.4:3.4)-Height);
            const double Bow=TableTennis?23.:Job==Act::Cricket?65.:151.;
            V.Prop=P<Split?Flight(From,Bounce,P/Split,Bow):Flight(Bounce,To,(P-Split)/(1.-Split),Bow*.159);
        }
        if(Pitch){V.bInAir=!Back;V.bHold=!Back;}
        else if(!Back){V.Bounce=1.;}
        break;
    }
    default:
        V.Work=Contact;V.Chat=.42*Exchange;V.Face+=S(T)*5.;
        break;
    }
}
