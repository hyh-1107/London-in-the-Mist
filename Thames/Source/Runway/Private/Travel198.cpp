#include "Travel198.h"
#include "Gait183.h"
#include "Journey198.h"
#include "Optic198.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimSequence.h"

bool FDrive198::Valid()const
{
    return Kit.Valid()&&!ParkedGround.ContainsNaN()&&FMath::IsFinite(ParkedFacing)&&Delta>=0.f&&FMath::IsFinite(Delta)&&
        !Ground.ContainsNaN()&&
        FMath::IsFinite(Facing)&&
        !Velocity.ContainsNaN()&&
        FMath::IsFinite(LookYaw)&&
        FMath::IsFinite(LookPitch)&&
        FMath::IsFinite(Air)&&
        FMath::IsFinite(Landing)&&
        FMath::IsFinite(FloorL)&&
        FMath::IsFinite(FloorR)&&
        !NormalL.ContainsNaN()&&
        !NormalR.ContainsNaN()&&
        FMath::IsFinite(BikeSpeed)&&
        FMath::IsFinite(CrankRadians)&&
        FMath::IsFinite(WheelRadians)&&
        FMath::IsFinite(SteerDegrees)&&
        FMath::IsFinite(RollDegrees)&&
        FMath::IsFinite(GradeDegrees)&&
        FMath::IsFinite(PedalLoad)&&
        FMath::IsFinite(SeatShock);
}

namespace Travel198
{
inline float Ease(float T,float A=0.f,float B=1.f){
    float U=FMath::Clamp((T-A)/(B-A),0.f,1.f);
    return U*U*U*(U*(U*6.f-15.f)+10.f);
}
inline float Wrap(float T){return T-FMath::FloorToFloat(T);}
inline float Decay(float Dt,float Rate){return 1.f-FMath::Exp(-Dt*Rate);}
inline float Value(const UJourney198& J,int Index,int Track){
    return J.Signals[Index*UJourney198::Stride+Track];
}
float Find(const UJourney198& J,int Low,int High,int Track,float Phase){
    while(High>Low+1){
        const int Mid=(Low+High)/2;
        if(Value(J,Mid,Track)>Phase)High=Mid;else Low=Mid;
    }
    const float A=Value(J,Low,Track),B=Value(J,High,Track);
    return Low+FMath::Clamp((Phase-A)/FMath::Max(.0000001f,B-A),0.f,1.f);
}
float Mark(const UJourney198& J,float Cue){
    return Find(J,0,J.Frames()-1,21,Cue);
}
struct FGroup
{
    const UJourney198& J;
    FTransitPose198& Graph;
    float Signal[24]={};
    float Total=0.f;
    void Sample(float Frame,float Weight){
        if(Weight<=.000001f)return;
        check(Graph.Count<UE_ARRAY_COUNT(Graph.Pieces));
        float Sampled[24];
        J.Read(Frame,Sampled);
        FSample198& P=Graph.Pieces[Graph.Count++];
        P.Frame=Frame;P.Weight=Weight;
        for(int i=0;i<24;++i)Signal[i]+=Sampled[i]*Weight;
        Total+=Weight;
    }
    // Blend two complete neighbouring passages at the same foot/crank phase.
    // At the wrap both sides select exactly the same point, with zero weight slope.
    void Orbit(const FOrbit198& Arc,float Phase,float Amount){
        if(Amount<.000001f)return;
        const float T=Wrap(Phase-Arc.From);
        const float S=Ease(T,0.f,Arc.Overlap);
        Sample(Arc.Locate(J,Arc.From+T),Amount*S);
        if(S<1.f)Sample(Arc.Locate(J,Arc.From+T+1.f),Amount*(1.f-S));
    }
};
}
bool FOrbit198::Init(const UJourney198& J,int Number){
    using namespace Travel198;
    Begin=INDEX_NONE;End=INDEX_NONE;Channel=Number<2?17:4;
    for(int i=0;i<J.Frames();++i){
        const float* X=J.Signals.GetData()+i*24;
        const bool Accept=Number==0?(X[21]<164.f&&X[18]<.02f&&X[20]<.03f):
            Number==1?X[18]>.98f:Number==2?X[21]>=599.f&&X[21]<=682.f:X[21]>=716.f&&X[21]<=779.f;
        if(!Accept)continue;
        if(Begin<0)Begin=i;
        if(End>=0&&(i!=End+1||X[Channel]<=Value(J,End,Channel)))return false;
        End=i;
    }
    if(Begin<0||End<=Begin)return false;
    const float Start=Value(J,Begin,Channel);
    const float Span=Value(J,End,Channel)-Start;
    if(Span<1.06f)return false;
    Overlap=FMath::Min(.84f,(Span-1.f)*.93f);
    From=Start+(Span-1.f-Overlap)*.5f;
    return true;
}
float FOrbit198::Locate(const UJourney198& J,float Phase)const{
    return Travel198::Find(J,Begin,End,Channel,Phase);
}
UTravel198::UTravel198(){PrimaryComponentTick.bCanEverTick=false;}
void UTravel198::Reset(){
    bValid=false;bLeaving=false;Cached=nullptr;
    Vehicle=FTransform::Identity;Lift=0.;
    Time=0;Phase=.259f;Go=Run=Speed=Brake=StepYaw=Crossing=Stood=Stop=Steer=Roll=0.f;
    Shift=Crank=LastInput=Wheel=Breeze=Air=Tuck=0.f;
    Spring=SpringRate=Prior=FVector::ZeroVector;
    for(int s=0;s<2;++s){FitHeight[s]=0.f;FitNormals[s]=FQuat::Identity;}
}
bool UTravel198::Drive(const FDrive198& In)
{
    using namespace Travel198;
    auto* A=Cast<AWalkStudy183>(GetOwner());
    if(!A||!A->Ready()||!A->Journey||!In.Valid()||!A->bUseJourney)return false;
    auto* Anim=Cast<UStride183>(A->Jacket->GetAnimInstance());
    if(!Anim)return false;
    const UJourney198& J=*A->Journey;
    if(!J.Sequence||J.Frequency!=60||J.Frames()!=1296||J.RiderId!=FName(*A->CastId()))return false;
    if(Cached.Get()!=&J||In.bReset){
        Reset();
        for(int q=0;q<4;++q)if(!Loop[q].Init(J,q))return false;
        Cached=A->Journey;
    }
    const bool Cut=!bValid;
    const float Dt=FMath::Min(In.Delta,.1f);
    const bool Woman=A->bFinch;
    const FQuat Heading=FRotator(0.,In.Facing-90.,0.).Quaternion();
    const FVector V=Heading.UnrotateVector(In.Velocity.GetClampedToMaxSize(5000.));
    const float Road=FMath::Clamp(FMath::Abs(In.BikeSpeed),0.f,8000.f);
    const float Park=Wrap(Value(J,0,4))*UE_TWO_PI;
    const float StandSide=Value(J,0,0);
    const float One=In.bOnBike?1.f:0.f;
    if(Cut||!In.bShowTransfer){
        Crossing=One;bLeaving=false;
    }else{
        if(Crossing<=0.f)bLeaving=false;
        if(Crossing>=1.f)bLeaving=true;
        // Reversing an interrupted mount retraces the same contact arc.
        const float Rush=Ease(FMath::Max(Road,Speed),18.f,310.f);
        const float Duration=FMath::Lerp(bLeaving?2.12f:1.98f,bLeaving?.92f:1.03f,Rush);
        Crossing=FMath::FInterpConstantTo(Crossing,One,Dt,1.f/Duration);
    }
    const float WeightOnFoot=1.f-Ease(Crossing,0.f,.16f);
    const float InSaddle=Ease(Crossing,.797f,1.f);
    const float Transfer=1.f-WeightOnFoot-InSaddle;
    const float U=bLeaving?1227.f-191.f*Crossing:392.f+159.f*Crossing;
    const float Effort=In.bPedalling?FMath::Clamp(In.PedalLoad,0.f,1.f):0.f;
    auto Damp=[=](float Old,float Target,float Rate){return Cut?Target:FMath::Lerp(Old,Target,Decay(Dt,Rate));};
    const float Motion=FMath::Min(780.f,float(V.Size2D()))*WeightOnFoot;
    const float PrevSpeed=Speed;
    Speed=Damp(Speed,Motion,Motion>Speed?17.f:21.f);
    const float TargetWalk=FMath::SmoothStep(1.f,94.f,Speed);
    const float TargetRun=FMath::SmoothStep(Woman?148.f:157.f,Woman?276.f:295.f,Speed);
    Go=Damp(Go,TargetWalk,16.f);Run=Damp(Run,TargetRun,11.f);
    const float Pace=Go*(1.f-Run);
    const float Sprint=Go*Run;
    const float Size=FMath::Lerp(Woman?124.4f:133.25f,Woman?199.1f:220.8f,Run);
    const float Rate=FMath::Clamp(Speed/(Size*FMath::Max(.44f,Go)),.51f,2.47f);
    const float Adjust=Speed<.1f?0.f:Ease(Go,.0f,.18f);
    Phase=Wrap(Phase+Dt*Rate*Adjust);
    const float Impact=FMath::Clamp(In.Landing,0.f,1.f);
    Brake=Damp(Brake,FMath::Clamp((PrevSpeed-Speed)/FMath::Max(1.f,Dt*1200.f),0.f,1.f),11.f);
    const float Side=float(V.X);
    const float Axis=FMath::RadiansToDegrees(FMath::Atan2(-Side,float(V.Y)));
    const float Course=Motion<1.f?0.f:FMath::Clamp(FMath::UnwindDegrees(Axis),-180.f,180.f);
    // Backpedal on foot instead of swivelling the entire person through the camera.
    const float StepFace=FMath::Abs(Course)>101.f?FMath::UnwindDegrees(Course+180.f):Course;
    StepYaw=Damp(StepYaw,FMath::Clamp(StepFace,-67.f,67.f)*Go,13.f);
    if(FMath::Abs(Course)>101.f)Phase=Wrap(Phase-2.f*Dt*Rate*Adjust);
    const float StandBoost=(In.bBoost?.95f:0.f)+.53f*Ease(Effort,.55f,1.f);
    const float DriveHard=FMath::Min(1.f,StandBoost)*Ease(Road,85.f,425.f)*float(In.bPedalling)*InSaddle;
    Stood=Damp(Stood,DriveHard,DriveHard>Stood?6.8f:8.7f);
    const bool Slow=In.bFootDown&&Road<24.f&&!In.bPedalling;
    Stop=Cut?float(Slow):FMath::FInterpConstantTo(Stop,float(Slow),Dt,Slow?1.95f:2.04f);
    const float Settle=Ease(Stop,.04f,.965f);
    const float Cruise=InSaddle*(1.f-Settle);
    Steer=Damp(Steer,FMath::Clamp(In.SteerDegrees,-31.f,31.f)*Cruise,25.f);
    Roll=Damp(Roll,FMath::Clamp(In.RollDegrees,-34.f,34.f)*Cruise,18.f);
    const float Grade=FMath::Clamp(In.GradeDegrees,-34.f,50.f)*Ease(Crossing,.44f,.98f);
    const float Actual=FMath::UnwindRadians(In.CrankRadians);
    if(Cut||Crossing==0.f){
        LastInput=Actual;Crank=Crossing==0.f||Slow?Park:Actual;
    }
    // Follow *delta* crank travel. At an arbitrary rider handoff or after a
    // standing start a fixed phase offset is preferable to a backwards snap.
    const float Change=FMath::FindDeltaAngleRadians(LastInput,Actual);
    LastInput=Actual;
    Crank=FMath::UnwindRadians(Crank+Change*Cruise);
    if(Slow||InSaddle<1.f){
        const float BringHome=1.f-FMath::Min(InSaddle,1.f-Ease(Stop,.0f,.59f));
        Crank+=FMath::FindDeltaAngleRadians(Crank,Park)*FMath::Max((1.f-InSaddle)*Decay(Dt,11.f),Decay(Dt,9.f)*BringHome);
    }
    Wheel=FMath::UnwindRadians(In.WheelRadians);
    const float Revolutions=Wrap(Crank/UE_TWO_PI);
    Time+=Dt;
    const float Seconds=float(FMath::Fmod(Time,4096.));
    const float Breath=FMath::Sin(Seconds*(Woman?1.84f:1.55f)+A->CastNumber*.67f);
    const float Relax=1.f-Go;
    auto& P=Anim->LivePose;
    P=FTransitPose198();
    P.City=In.City;
    // Same gait envelope as the two locomotion clips. No extra oscillator or foot-speed change.
    P.City.CompactRun*=WeightOnFoot*Sprint*(1.f-FMath::Clamp(In.City.Jump+In.City.Seat+In.City.Flight+In.City.Fall+In.City.Phone,0.f,1.f));
    FGroup Mix{J,P};
    Mix.Sample(8.f+5.2f*Breath,WeightOnFoot*Relax);
    Mix.Orbit(Loop[0],Phase,WeightOnFoot*Pace);
    Mix.Orbit(Loop[1],Phase,WeightOnFoot*Sprint);
    Mix.Sample(Travel198::Mark(J,U),Transfer);
    Mix.Sample(Travel198::Mark(J,1040.5f+1.5f*Breath),InSaddle*Settle);
    Mix.Orbit(Loop[2],Revolutions,Cruise*(1.f-Stood));
    Mix.Orbit(Loop[3],Revolutions,Cruise*Stood);
    if(P.Count==0||FMath::Abs(1.f-Mix.Total)>.0001f)return false;
    const float K=Ease(Crossing,.01f,.17f);
    float Bridge[24];J.Read(Travel198::Mark(J,U),Bridge);
    // The pawn owns collision and paths. Only the body moves over the frame.
    const FVector Place(Bridge[0]*Transfer,(Bridge[1]-Bridge[3])*Transfer,0.);
    const FVector Beside(K*FMath::Lerp(StandSide,Bridge[0],1.f-WeightOnFoot)*(1.f-InSaddle),Place.Y,0.);
    const FVector StartOffset=(Beside-FVector(StandSide*K*(1.f-Ease(Crossing,.03f,.78f)),0.,0.));
    const float Sag=FMath::Clamp(In.SeatShock,-12.f,12.f)*InSaddle;
    const FQuat Tilt=Heading*FQuat(FVector::RightVector,FMath::DegreesToRadians(-Roll))*
                  FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Grade));
    const FVector BesideBike(FMath::Lerp(StandSide,Bridge[0],1.f-WeightOnFoot)*(1.f-InSaddle),Place.Y,0.);
    const FQuat Parked=FRotator(0.,In.ParkedFacing-90.,0.).Quaternion();
    const bool AtRest=In.bParked&&Crossing<1.f;
    const FVector Base=In.Ground+Tilt.RotateVector(StartOffset)+FVector(0,0,Sag);
    const float Dock=AtRest?Ease(Crossing,.0f,.11f):0.f;
    const FQuat Body=FQuat::Slerp(Tilt,Parked,Dock).GetNormalized();
    const FVector Footing=FMath::Lerp(Base,In.ParkedGround+Parked.RotateVector(BesideBike),Dock);
    // A low saddle pulls hips down; off the tall saddle a stopped rider slides
    // forward to reach the road. Keep the cycle origin on its own contact plane.
    const double SaddleFit=In.Kit.Rise>0.&&Woman?(A->CastNumber==3?.68:.32):0.;
    Lift=In.Kit.bExternal?(In.Kit.Rise-SaddleFit)*Ease(Crossing,.39f,.91f)*(In.Kit.Rise>0.?.23+.77*Cruise:1.):0.;
    ClampPoint=In.Kit.bExternal?In.Kit.ClampPoint+FVector(0.,0.,SaddleFit):FVector(0.,42.65,103.1);
    const FVector LiftVector(0.,0.,Lift);
    const FVector Where=Footing+Body.RotateVector(LiftVector);
    A->SetActorLocationAndRotation(Where,Body);
    A->bPlay=false;A->bTravel=false;
    A->SetActorTickEnabled(false);
    A->bShowBike=Crossing>.00001f||AtRest;
    if(!In.Kit.bExternal&&A->bShowBike&&A->Bicycle[0]->GetStaticMesh()==nullptr)return false;
    if(!A->bShowBike||In.Kit.bExternal){for(auto& Part:A->Bicycle)if(Part->IsVisible())Part->SetVisibility(false);}
    const float ParkTurn=Park/UE_TWO_PI;
    float Turn=ParkTurn;
    Turn+=Transfer*FMath::FindDeltaAngleRadians(Park,Bridge[4]*UE_TWO_PI)/UE_TWO_PI;
    Turn+=Cruise*FMath::FindDeltaAngleRadians(Park,Crank)/UE_TWO_PI;
    const float LeanAngle=Mix.Signal[6]*(1.f-.45f*Cruise*float(!In.bPedalling));
    const FVector BarOffset=AtRest?Body.UnrotateVector(In.ParkedGround-Where):-BesideBike-LiftVector;
    const FQuat RelativeFrame=AtRest&&Dock<1.f?(Body.Inverse()*Parked).GetNormalized():FQuat::Identity;
    Vehicle=FTransform(RelativeFrame*FQuat(FVector::RightVector,FMath::DegreesToRadians(double(LeanAngle))),BarOffset);
    if(A->bShowBike&&!In.Kit.bExternal){
        A->BicycleAt(BarOffset,Turn,Wheel,LeanAngle,Steer);
        if(AtRest&&Dock<1.f){
            const FQuat BikeRelative=Body.Inverse()*Parked;
            for(auto& Part:A->Bicycle){
                FTransform B=Part->GetRelativeTransform();
                B.SetLocation(BarOffset+BikeRelative.RotateVector(B.GetLocation()-BarOffset));
                B.SetRotation((BikeRelative*B.GetRotation()).GetNormalized());
                Part->SetRelativeTransform(B);
            }
        }
    }
    for(int j=0;j<24;++j)A->Current[j]=Mix.Signal[j]/Mix.Total;
    auto* State=A->Current;
    A->Cursor=Mix.Signal[21];
    State[0]=float(-BarOffset.X);State[1]=float(-BarOffset.Y);State[2]=State[3]=0.f;
    State[4]=Turn;State[5]=Wheel;State[6]=LeanAngle;
    State[16]=FMath::Lerp(Speed,Road,InSaddle)*.01f;
    State[17]=Phase;State[18]=Sprint*WeightOnFoot;
    State[20]=1.f-Go*WeightOnFoot;
    // A marker is a composition hint, not the live clock.
    const float Coming=AtRest?392.f-308.f*Ease(float(BarOffset.Size2D()),42.f,370.f):84.f;
    State[21]=Crossing<=0.f?Coming:FMath::Lerp(U,754.f,InSaddle);
    P.bGround=Crossing<.00001f;P.bReset=Cut||Dt==0.f;
    P.Steering=Steer;P.Pedal=Ease(InSaddle,.63f,.998f)*(1.f-Ease(Settle,.006f,.48f));
    P.Handle=Ease(InSaddle,.28f,.96f);P.Crank=Turn*UE_TWO_PI;
    P.Bank=LeanAngle;P.Offset=BarOffset;
    P.Kit=In.Kit;P.ShiftZ=Lift;
    // The authored left and right fingers close at different times. A bike
    // with a different rake/height needs its actual contact point even before
    // the rider sits down. Keep the old path on the reference vehicle.
    for(int j=0;j<2;++j){
        const float Touch=In.Kit.bExternal&&A->bShowBike?Ease(State[22+j],.56f,.997f):0.f;
        P.Hold[j]=FMath::Max(P.Handle,Touch);
    }
    if(In.Kit.bExternal&&In.Kit.GripA.Y<35.){
        const float Holding=FMath::Max(P.Hold[0],P.Hold[1]);
        P.EaseBack=Holding*(1.f-Cruise)*(Woman?.142f:.162f);
    }
    P.Breath=Breath*(Relax*WeightOnFoot+.46f*InSaddle);
    P.Look=FMath::Clamp(In.LookYaw,-80.f,80.f);
    P.Glance=FMath::Clamp(In.LookPitch,-58.f,58.f);
    P.Roll=Roll;P.Incline=Grade;
    P.StepTurn=StepYaw*WeightOnFoot;
    P.Lateral=P.bGround?Side*Dt:0.f;
    Air=Damp(Air,FMath::Clamp(In.Air,0.f,1.f),17.f);
    P.Lift=Air*WeightOnFoot;
    P.Pressure=FMath::Min(.7f,Impact)*InSaddle;
    P.Lean=FMath::Clamp(Brake*1.14f+Impact*1.5f+float(In.bBraking)*Cruise,0.f,2.f);
    for(int s=0;s<2;++s){
        const float Height=FMath::Clamp(s?In.FloorR:In.FloorL,-18.f,18.f);
        const FVector GroundNormal=(s?In.NormalR:In.NormalL).GetSafeNormal();
        FVector Local=Heading.UnrotateVector(GroundNormal);
        if(Local.Z<.68)Local=FVector::UpVector;
        const FQuat Q=FQuat::FindBetweenNormals(FVector::UpVector,Local);
        FitHeight[s]=Damp(FitHeight[s],Height,22.f);
        FitNormals[s]=FQuat::Slerp(FitNormals[s],Q,Cut?1.f:Decay(Dt,18.f)).GetNormalized();
        P.Support[s]=FitHeight[s]*(1.f-Air);
        P.FloorTilt[s]=FitNormals[s];
    }
    // A lightly damped secondary response to real braking, side loads and
    // landing. It runs in addition to the resident's authored garment motion.
    const FVector Movement=InSaddle>.5f?Heading.RotateVector(FVector(0.,Road,0.)):In.Velocity;
    FVector Accel=Cut||Dt<=.00001f?FVector::ZeroVector:Heading.UnrotateVector(Movement-Prior)/Dt;
    Prior=Movement;
    Accel=Accel.GetClampedToMaxSize(2350.);
    const double Length[2][4]={{1.08,.74,.51,.711},{.54,1.24,.49,.618}};
    const double Mass=Length[Woman?1:0][A->CastNumber-1];
    const double Natural=FMath::Lerp(24.,14.,Mass*.74);
    const FVector Aim=FVector(-Accel.X*.00094-.037*Roll,-Accel.Y*.00112,-Accel.Z*.00071+Impact*.81)*Mass;
    const int Count=FMath::Max(1,FMath::CeilToInt(Dt*180.f));
    const double H=double(Dt)/Count;
    for(int k=0;k<Count;++k){
        SpringRate+=((Aim-Spring)*FMath::Square(Natural)-SpringRate*(1.27*Natural))*H;
        Spring+=SpringRate*H;
    }
    P.DrapeX=float(Spring.X);P.DrapeY=float(Spring.Y);P.DrapeZ=float(Spring.Z);
    Breeze=Damp(Breeze,Ease(Road,260.f,1390.f)*Cruise,8.9f);
    State[12]=FMath::Clamp(State[12]+Breeze*.19f-.035f*P.DrapeY,0.f,1.f);
    State[15]=FMath::Clamp(State[15]+.062f*P.DrapeX+.065f*Effort,0.f,1.f);
    A->ShapeCloth(State+8);
    const float Now=Wrap((Seconds+.467f+.1f*A->CastNumber)/(Woman?3.81f:4.36f));
    State[7]=Ease(Now,.35f,.366f)*(1.f-Ease(Now,.37f,.403f));
    if(In.City.Gesture==3)State[7]=1.f;
    // Reset expression controls when returning to live locomotion.
    if(In.City.Gesture!=PrevExpression104){
        PrevExpression104=In.City.Gesture;
        for(int J104:{1,2}){
            A->Ensemble[J104]->SetMorphTarget(TEXT("SJoy"),In.City.Gesture==1?.94f:In.City.Gesture==4?.65f:0.f);
            A->Ensemble[J104]->SetMorphTarget(TEXT("SLipsOpen"),In.City.Gesture==2?.83f:In.City.Gesture==4?.37f:0.f);
            A->Ensemble[J104]->SetMorphTarget(TEXT("SSurprise"),In.City.Gesture==4?.55f:0.f);
        }
    }
    A->Ensemble[1]->SetMorphTarget(TEXT("SShutL"),State[7]);
    A->Ensemble[1]->SetMorphTarget(TEXT("SShutR"),State[7]);
    Anim->JourneySequence=J.Sequence;Anim->SampleTime=0;
    Anim->Walking=Pace;Anim->Running=Sprint;Anim->Riding=State[19];Anim->Phase=Phase;
    Anim->ElapsedFrame=Cut?0.f:Dt;Anim->DistanceStep=float(V.Y)*Dt;
    Anim->bFemale=Woman;
    Anim->Loading=.83f*Brake+Impact*1.33f;
    for(int s=0;s<2;++s)Anim->RootDelta[s]=FVector(0.,0.,P.Support[s]);
    A->RefreshStudy(Dt);
    bValid=true;
    return true;
}
