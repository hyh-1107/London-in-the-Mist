#include "ThamesRig.h"
#include "ThamesBrace102.h"
#include "ThamesStudioBind102.h"
#include "ThamesContact102.h"
#include "ThamesWalker.h"
#include "Components/PoseableMeshComponent.h"

namespace ThamesPose102
{
    namespace J=ThamesStudio102;
    constexpr float Tau=2.f*PI;
    static float Ease(float A,float B,float X)
    {
        const float T=FMath::Clamp((X-A)/(B-A),0.f,1.f);
        return T*T*(3.f-2.f*T);
    }
    static float Toward(float V,float Target,float Rate,float Dt)
    {
        return FMath::Lerp(V,Target,1.f-FMath::Exp(-Rate*Dt));
    }
    static FQuat Bend(float D){return FQuat(FVector::XAxisVector,FMath::DegreesToRadians(double(D)));}
    static FQuat Bank(float D){return FQuat(FVector::YAxisVector,FMath::DegreesToRadians(double(D)));}
    static FQuat Twist(float D){return FQuat(FVector::ZAxisVector,FMath::DegreesToRadians(double(D)));}
    static FQuat Aim(const FVector& A,const FVector& B)
    {
        return FQuat::FindBetweenNormals(A.GetSafeNormal(),B.GetSafeNormal());
    }
    struct FTravellerFrame
    {
        const FVector* Rest;
        explicit FTravellerFrame(bool Female):Rest(J::Rest(Female)){}
        FTransform Space[J::Count];
        FVector At(int I)const{return Space[I].GetTranslation();}
        void Set(int I,const FVector& P,const FQuat& Q,const FVector& Scale=FVector::OneVector)
        {
            Space[I]=FTransform(Q.GetNormalized(),P,Scale);
        }
        void Pivot(int I,int Parent,const FQuat& Q)
        {
            Set(I,Space[Parent].TransformPosition(Rest[I]-Rest[Parent]),Q);
        }
        // Geometric two-link solve in character space. Keep a little flexion
        // even at full extension; the elbow/knee plane never inverts.
        void Chain(int A,int B,int C,const FVector& Start,FVector Goal,const FVector& Pole,const FQuat& EndRot)
        {
            const FVector U=Rest[B]-Rest[A],V=Rest[C]-Rest[B];
            const double M=U.Size(),N=V.Size();
            const FVector Axis=(Goal-Start).GetSafeNormal();
            const double Length=FMath::Clamp((Goal-Start).Size(),FMath::Abs(M-N)+.25,M+N-.08);
            const double Mid=(M*M+Length*Length-N*N)/(2.*Length);
            const FVector Side=FVector::VectorPlaneProject(Pole,Axis).GetSafeNormal();
            const FVector Joint=Start+Axis*Mid+Side*FMath::Sqrt(FMath::Max(0.,M*M-Mid*Mid));
            Goal=Start+Axis*Length;
            Set(A,Start,Aim(U,Joint-Start));
            Set(B,Joint,Aim(V,Goal-Joint));
            Set(C,Goal,EndRot);
        }
    };
    // The graded rider shares the roadster frame. Foot targets are resolved
    // from the crank pins, and hand targets from the steering pivot.
    static void Roadster(FTravellerFrame& Pose,const FThamesCycle& Bike,float Time,bool Female,FThamesRig& Rider)
    {
        const auto* Rest=Pose.Rest;
        const float Push=Bike.Effort;
        const float Wave=FMath::Sin(Bike.CrankAngle),Pump=Push*Wave;
        const float Rise=Push*(.73f+.72f*FMath::Cos(2.*Bike.CrankAngle));
        const float Stand=float(Bike.Drive.stand);
        const float PedalLean=5.f*Stand;
        const float Breath=FMath::Sin(Time*1.76f);
        const float Pitch=-(Female?26.2f:23.7f)-PedalLean-.51f*Rise;
        const bool Trike=Bike.Drive.model99==4;
        const bool Tall=Bike.Drive.model99==7;
        const double Support=Trike?0.:Bike.Support;
        // The hip origin is inside the pelvis. The lower surface at the
        // sit bones lies 14-16 cm below that joint, not eleven. Dismount to
        // the front of the saddle before putting the right shoe down.
        const double H=(Female?102.57:103.05)+Bike.Size102().SeatRise-(Trike?(Female?1.06:1.44):0.);
        const double HipY=-13.1+3.9*Stand+17.2*Support;
        FVector PSeat((1.06+1.71*Stand)*Pump-2.84*Support,HipY,H+Rise*.31+5.54*Stand-(Female?9.86:5.28)*Support);
        const FQuat PelvisRoll=Bank(-2.7f*Pump)*Bend(-5.f);
        FQuat Shoe[2];
        FVector Targets[2];
        for(int i=0;i<2;i++){
            const int S=i?-1:1,Hip=i?J::HipR:J::HipL;
            const double L=(Rest[Hip+1]-Rest[Hip]).Size()+(Rest[Hip+2]-Rest[Hip+1]).Size()-.35;
            const FVector Offset=PelvisRoll.RotateVector(Rest[Hip]-Rest[J::Pelvis]);
            const FVector Ball(0.,Female?10.51:11.38,-Rest[Hip+2].Z-.86);
            // The toe naturally points down towards the bottom of the stroke.
            const float Reach=float(Ease(32.f,13.f,float(Bike.Sole102(S).Z)-(Tall?3.5f:0.f)));
            const float Toe=-(7.4f+5.11f*S*Wave)-Reach*((Female?6.8f:1.31f)+(Tall?14.f:0.f)+Stand*5.f);
            Shoe[i]=Bend(FMath::Lerp(Toe,-27.f,S<0?float(Support):0.f));
            Targets[i]=Bike.Sole102(S)-Shoe[i].RotateVector(Ball);
            if(S<0)Targets[i]=FMath::Lerp(Targets[i],FVector(-20.,1.2,Female?13.36:14.16),Support);
            const double Span=FMath::Max(0.,L*L-FVector::DistSquared2D(PSeat+Offset,Targets[i]));
            PSeat.Z=FMath::Min(PSeat.Z,Targets[i].Z+FMath::Sqrt(Span)-Offset.Z);
        }
        Pose.Set(J::Root,FVector::ZeroVector,FQuat::Identity);
        Pose.Set(J::Pelvis,PSeat,PelvisRoll);
        Pose.Pivot(J::Lumbar,J::Pelvis,Bend(.64f*Pitch)*Bank(-Pump));
        Pose.Pivot(J::Spine,J::Lumbar,Bend(.92f*Pitch)*Twist(2.6f*Pump));
        Pose.Pivot(J::Chest,J::Spine,Bend(Pitch+.5f*Breath)*Bank(2.8f*Pump)*Twist(3.7f*Pump));
        Pose.Pivot(J::Neck,J::Chest,Bend(-13.f)*Twist(float(Bike.Steer)*.21f));
        Pose.Pivot(J::Head,J::Neck,Bend(-3.8f+.85f*Breath)*Twist(float(Bike.Steer)*.54f)*Bank(float(Bike.Roll)*.52f));
        for(int Side=0;Side<2;++Side)
        {
            const int S=Side?-1:1,Hip=Side?J::HipR:J::HipL,Knee=Hip+1,Ankle=Hip+2;
            const FVector Start=Pose.Space[J::Pelvis].TransformPosition(Rest[Hip]-Rest[J::Pelvis]);
            const FQuat Foot=Shoe[Side];
            const FVector Target=Targets[Side];
            Pose.Chain(Hip,Knee,Ankle,Start,Target,FVector(S*(Female?.271:.22),1,0),Foot);
            Pose.Pivot(Ankle+1,Ankle,Foot);
            Rider.CrankGap=FMath::Max(Rider.CrankGap,float(FVector::Distance(Pose.At(Ankle),Target)));
            const int Collar=Side?J::CollarR:J::CollarL,Upper=Collar+1,Elbow=Collar+2,Wrist=Elbow+1,Palm=Wrist+1;
            Pose.Pivot(Collar,J::Chest,Bend(-18.f)*Twist(2.f*Pump));
            const FVector Shoulder=Pose.Space[Collar].TransformPosition(Rest[Upper]-Rest[Collar]);
            const FTransform Bar=Bike.Bar102(S,Female,Rider.bEye);
            FQuat Hand=Bar.GetRotation();
            if(Bike.Trick99==3)Hand=FQuat::Slerp(Hand,Twist(-S*76.f)*Bend(81.f),Bike.Stunt99);
            FVector WristTarget=Bar.GetLocation()-Hand.RotateVector(Rest[Palm]-Rest[Wrist]);
            if(Bike.Trick99==3)WristTarget=FMath::Lerp(WristTarget,Shoulder+FVector(S*48.,5.,16.),Bike.Stunt99);
        Pose.Chain(Upper,Elbow,Wrist,Shoulder,WristTarget,FVector(S*(Rider.bEye?.70:.67),-1,Rider.bEye?-2.78:-.83),Hand);
            Pose.Pivot(Palm,Wrist,Hand);
            Rider.GripGap=FMath::Max(Rider.GripGap,float(FVector::Distance(Pose.At(Wrist),WristTarget)));
            const int Tail=Side?J::TailR:J::TailL;
            for(int N=0;N<3;++N)
            {
                const int I=Tail+N;
                const double U=FMath::Clamp((Rest[J::Pelvis].Z-Rest[I].Z)/(Female?39.3:42.9),0.,1.);
                FVector P=FMath::Lerp(Pose.At(J::Pelvis),Pose.At(Knee),U);
                P.Y-=3.8*U;P.X=S*(10.6+1.8*U)+1.2*Pump;P.Z+=.4*U;
                Pose.Set(I,P,Bend(29.f+float(U)*5.f-4.f*S*Wave)*Bank(-2.f*S),FVector(1.05,.96-.2*U,1.));
            }
        }
        Pose.Pivot(J::Satchel,J::Lumbar,Bend(-9.f)*Bank(-2.f*Pump));
        Pose.Space[J::Satchel].AddToTranslation(FVector(.28*Pump,2.28,-1.4));
        Pose.Pivot(J::Scarf,J::Chest,Pose.Space[J::Chest].GetRotation());
        Pose.Set(J::Handle,Pose.At(J::PalmR),FQuat::Identity,FVector(.0001));
        Pose.Set(J::Silk,Pose.At(J::PalmR),FQuat::Identity,FVector(.0001));
    }
    struct FStep
    {
        FVector Ankle;
        float Angle=0, Plant=0;
    };
    // Cyclic ankle path. In early recovery the heel folds behind the shin;
    // it must already be descending when the foot passes below the hip.
    static FVector3f RunningFoot(float F)
    {
        // Each control is (forward cm, extra clearance cm, toe pitch degrees).
        static const FVector3f Keys[]={
            {29,0,6},{1,0,0},{-27,0,-6},{-49,1,-29},
            {-58,11,-44},{-56,20,-53},{-43,22,-50},{-25,16,-43},
            {-5,9,-29},{15,5,-15},{32,3,-3},{40,1,8}
        };
        constexpr int N=UE_ARRAY_COUNT(Keys);
        const float U=N*F;const int I=FMath::FloorToInt(U);
        const FVector3f A=Keys[(I+N-1)%N],B=Keys[I%N],C=Keys[(I+1)%N],D=Keys[(I+2)%N];
        return FMath::CubicInterp(B,.5f*(C-A),C,.5f*(D-B),U-I);
    }
    // Distance / full stride advances phase. In support the shoe travels
    // backwards at ground speed. In recovery the toe leaves before the heel lands.
    static FStep Step(float Phase,float Run,float Cycle,float Drive,float Lift,float Seat,float Turn,int S)
    {
        FStep Out;
        const float Duty=.513f;
        const float F=FMath::Frac(Phase+(S<0?.5f:0.f));
        const float Contact=FMath::Clamp(F/Duty,0.f,1.f);
        const float Fly=FMath::Clamp((F-Duty)/(1.f-Duty),0.f,1.f);
        const float Arch=FMath::Sin(Fly*PI);
        const float Extent=FMath::Min(43.f,Cycle*Duty*.5f);
        const float Slide=1.f-2.f*Contact+2.f*Ease(0.f,.91f,Fly);
        const float Toe=Ease(.68f,1.f,Contact)*(1.f-Ease(.06f,.62f,Fly));
        const float Heel=1.f-Ease(0,.25f,Contact)+Ease(.69f,1.f,Fly);
        const float Kick=Arch*Arch*(1.f+.62f*FMath::Cos(Fly*PI));
        const FVector3f Jog=Run>.001f?RunningFoot(F):FVector3f::ZeroVector;
        const float Up=Drive*FMath::Lerp(7.6f*Kick+Toe,FMath::Max(0.f,Jog.Y),Run);
        const float Pitch=Drive*FMath::Lerp(9.f*Heel-23.f*Toe-Arch*6.f,Jog.Z,Run);
        const float Walk=FMath::Min(Extent,36.5f)*Slide-2.9f*FMath::Sin(2.f*PI*Fly)*Arch;
        const float Reach=Drive*FMath::Lerp(Walk,Jog.X+5.f,Run);
        const float HeelRoll=FMath::Max(.128f*Pitch,-.245f*Pitch);
        Out.Plant=FMath::Lerp(1.f-Ease(0,.12f,Fly)+Ease(.88f,1.f,Fly),1.f-Ease(.2f,.34f,F)+Ease(.9f,1.f,F),Run);
        Out.Angle=FMath::Lerp(Pitch,-18.f+6.f*S,Lift)*(1.f-Seat);
        const FVector Standing(S*(8.05f-Drive*1.55f+FMath::Lerp(Arch,.65f,Run)*Drive+.8f*Lift),
            -5.f+Reach+1.65f*S*(1.f-Drive)+Lift*(S>0?14.f:-16.f)+Turn*S*3.f,
            9.+Up+HeelRoll+Lift*(S>0?11.:15.));
        Out.Ankle=FMath::Lerp(Standing,FVector(10.15*S,48.+4.*S,9.),double(Seat));
        return Out;
    }
}

void FThamesRig::Release()
{
    Whole.Release();Hands.Release();Body.Reset();bWasVisible=false;
}
bool FThamesRig::Present(FThamesCast102& Model,const FVector& Origin,float Yaw,float Speed,float Delta,float Air,float Land,bool bRain)
{
    if(!Model.Ready())return false;
    const bool Sex=Model.Last.Female();
    if(Sex!=bWoman){bWasVisible=false;Pinned[0]=Pinned[1]=false;}
    Body=Model.Leader();bWoman=Sex;bEye=Model.bView;
    bLongCoat102=Model.Last[ThamesAtelier102::Shell]==4;
    bFrontCamera102=!bEye&&Model.Last[ThamesAtelier102::Bag]==1;
    const bool Ok=Pose(Origin,Yaw,Speed,Delta,Air,Land,bRain);
    if(Ok&&!bEye){
        Model.LastBlink+=Delta;
        Model.Expression(Shut,Smile,OpenLip,Alert);
    }
    Model.Show(Ok);
    if(auto* Rain=Model.Parts[FThamesCast102::Brolly].Get()){
        const bool Active=Ok&&!Bike.Active&&Opening>.184f&&Seat<.22f;
        if(Active!=Rain->IsVisible())Rain->SetVisibility(Active);
    }
    return Ok;
}

void FThamesRig::Hide()
{
    Whole.Show(false);Hands.Show(false);
    if(Body.IsValid()&&Body->IsVisible())Body->SetVisibility(false);
    bWasVisible=false;
}

bool FThamesRig::Pose(const FVector& Origin,float Yaw,float Speed,float Delta,float Air,float Land,bool bRain)
{
    using namespace ThamesPose102;
    UPoseableMeshComponent* Mesh=Body.Get();
    if(!Mesh||Mesh->BoneSpaceTransforms.Num()!=int32(J::Count))return false;
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_TravellerRig);
    const float Dt=FMath::Clamp(Delta,.0001f,.08f);
    const float Metres=bFixture?StudioSpeed*Dt*.01f:float(FVector::Dist2D(Origin,LastOrigin))*.01f;
    const bool Reset=!bWasVisible||Metres>(Bike.Active?5.1f:1.4f)||Delta>.24f;
    const float Rate=Reset?0.f:FMath::FindDeltaAngleDegrees(LastYaw,Yaw)/Dt;
    if(Reset)
    {
        Drive=Run=Turn=Lean=Impact=0;Opening=bRain?1.f:0.f;Lift=Air;LastSpeed=Speed;
        Phase=.24f;Pace=0;Direction=0.f;StanceYaw102=0.f;Pinned[0]=Pinned[1]=false;
        StepHeight[0]=StepHeight[1]=0.;Slope[0]=Slope[1]=0.;PivotW=0.f;
        for(int I=0;I<J::Count;++I)
            if(Mesh->GetBoneName(I)!=FName(J::Names[I]))return false;
    }
    FTravellerFrame Frame(bWoman);
    const auto* Rest=Frame.Rest;
    GripGap=CrankGap=FootGap=FootSlip=0.f;
    float RootTurn=0.f;
    if(Bike.Active)
    {
        StanceYaw102=0.f;
        Clock=FMath::Fmod(Clock+Dt,3600.f);
        LastOrigin=Origin;LastYaw=Yaw;
        TrailPin[0]=TrailPin[1]=FVector::ZeroVector;Pinned[0]=Pinned[1]=false;SettlePhase[0]=SettlePhase[1]=0.;
        Roadster(Frame,Bike,Clock,bWoman,*this);
    }
    else
    {
    const float Travel=Reset?0.f:FMath::Min(100.f*Metres,Dt*760.f);
    const float Azimuth=Metres>.00018f&&!Reset&&!bFixture?FMath::FindDeltaAngleDegrees(Yaw,float((Origin-LastOrigin).Rotation().Yaw)):0.f;
    const float Retreat=Ease(109.f,152.f,FMath::Abs(Azimuth));
    ReverseW=Toward(ReverseW,Retreat,19.f,Dt);
    const float Orientation=FMath::Lerp(Azimuth,FMath::UnwindDegrees(Azimuth+180.f),Retreat);
    Direction=Toward(Direction,FMath::Clamp(Orientation,-92.f,92.f),15.f,Dt);
    TurnSpeed=Toward(TurnSpeed,Rate,11.f,Dt);
    const float PivotAlpha=Ease(23.f,103.f,FMath::Abs(TurnSpeed))*Ease(Travel/Dt,103.f,28.f);
    PivotW=Toward(PivotW,PivotAlpha,PivotAlpha>PivotW?15.f:8.6f,Dt);
    PivotPhase=FMath::Frac(PivotPhase+FMath::Min(330.f,FMath::Abs(TurnSpeed))*Dt/133.f);
    HeadTwist=Toward(HeadTwist,FMath::Clamp(LookAngle*.52f,-33.f,33.f),9.f,Dt);
    const float Velocity=FMath::Min(Travel/Dt,720.f);
    const float Forward=FMath::Min(FMath::Max(Speed,0.f),Velocity+24.f);
    // A controlled backing step connects the last safe standing point to a bench.
    const float Backstep=FMath::Min(Velocity,181.f)*Transfer;
    const float Moving=FMath::Max(Forward*(1.f-Transfer),Backstep);
    Pace=Toward(Pace,Moving,19.f,Dt);
    Run=Toward(Run,Ease(233,454,Pace)*(1.f-Transfer),11.f,Dt);
    Drive=Toward(Drive,Ease(2,84,Moving),Moving>31?15.f:12.f,Dt);
    Turn=Toward(Turn,FMath::Clamp(Rate/400.f,-1.f,1.f),10.f,Dt);
    Lift=Toward(Lift,Air,Air>Lift?20.f:17.f,Dt);
    Impact=Toward(Impact,Land,25.f,Dt);
    Lean=Toward(Lean,FMath::Clamp((Moving-LastSpeed)/FMath::Max(Dt*2200.f,1.f),-1.f,1.f),8.f,Dt);
    LastSpeed=Moving;LastYaw=Yaw;
    // Flight is a separate continuous pose. A camera cut settles directly in
    // the current pose; the gait oscillator cannot turn altitude into a stride.
    const float Soar=bFlying100?1.f:0.f;
    Hover100=Reset?Soar:Toward(Hover100,Soar,Soar>Hover100?8.f:12.f,Dt);
    Wind100=Reset?AirDrive100:Toward(Wind100,AirDrive100,6.3f,Dt);
    Heave100=Reset?AirClimb100:Toward(Heave100,AirClimb100,6.f,Dt);
    Plunge100=Reset?AirFall100:Toward(Plunge100,AirFall100,AirFall100>Plunge100?8.f:18.f,Dt);
    const float Float=Hover100,Jet=Wind100*Float,Drop=Plunge100*(1.f-Float);
    const float Wings=FMath::Clamp(Float+Drop,0.f,1.f);
    const float R=Run*(1.f-Seat)*(1.f-Wings);
    const float D=Drive*(1.f-.78f*Lift)*(1.f-Seat)*(1.f-Wings);
    const double BodyRatio=(Rest[J::HipL].Z-Rest[J::AnkleL].Z)/85.1;
    const float Cycle=FMath::Lerp(FMath::Lerp(87.f,176.f,Ease(15,211,Pace)),323.f,R)*float(BodyRatio);
    const float StrideOut=Ease(2.f,74.f,Pace);
    
    RestStep=Toward(RestStep,Moving>=5.f?0.f:1.f,8.4f,Dt);
    const float TravelStep=FMath::Min(Travel,Moving*Dt*1.25f);
    const bool Reverse=Transfer>.01f&&FVector::DotProduct(Origin-LastOrigin,FRotator(0.,Yaw,0.).Vector())<0;
    LastOrigin=Origin;
    Phase=FMath::Frac(1.f+Phase+(Reverse?-1.f:1.f)*TravelStep/Cycle*(1.f-.94f*Lift)*(1.f-Seat));
    namespace Mo=ThamesStride102;
    const auto Take=Mo::Cross(Phase,Pace,FMath::Abs(Turn),ReverseW);
    const float DrivePose=FMath::Clamp(Drive*StrideOut*(1.f-Lift)*(1.f-Seat)*(1.f-Wings),0.f,1.f);
    Clock=FMath::Fmod(Clock+Dt,3600.f);
    Opening=FMath::FInterpConstantTo(Opening,bRain?1.f:0.f,Dt,bRain?1.9f:2.42f);
    const float Carry=Ease(.025f,.69f,Opening)*(1.f-Seat);
    const float Read100=Ease(0.f,1.f,Phone100)*(1.f-Wings);
    const float Thumb100=(1.f-Ease(.01f,.28f,Carry))*Read100;
    const float Spread=Ease(.56f,1.f,Opening);
    const float P=Tau*Phase, Wave=FMath::Sin(P), Rhythm=FMath::Cos(2*P);
    const float Breath=FMath::Sin(Clock*1.87f)+.22f*FMath::Sin(Clock*3.01f);
    const float Drift=FMath::Sin(Clock*.93f+.6f)*(1.f-D);
    const float Cross=FMath::Sin(P+.14f+.63f*R)*D;
    const float Brace=4.f*Seat*(1.f-Seat);
    const float Sway=(Cross*(2.75f-1.2f*R)+1.21f*Drift)*(1.f-Seat)+Turn*D*1.4f;
    // Turn the stance in the direction of travel. Twisting only ankle
    // targets by 90 degrees makes the far knee pass through the other leg.
    // This is purely skeletal, never a change of controller or camera yaw.
    const float ToeOut=Direction*D;
    const float GoalYaw=FMath::Clamp(ToeOut*.872f,-75.f,75.f);
    StanceYaw102+=FMath::Clamp((GoalYaw-StanceYaw102)*(1.f-FMath::Exp(-20.f*Dt)),-442.f*Dt,442.f*Dt);
    RootTurn=StanceYaw102*(1.f-Seat)*(1.f-Wings);
    const float CrossStep=FMath::Clamp(ToeOut-RootTurn,-13.2f,13.2f);
    const float YawTwist=FMath::Lerp(FMath::Cos(P+.14f+.79f*R)*(5.1f+3.8f*R)*D,Take[Mo::HipTurn]*DrivePose,.82f)+CrossStep*.33f-Turn*PivotW*5.f;
    const float Tilt=-(2.8f*D+4.4f*R-Take[Mo::Lean]*DrivePose*.48f+Lean*4.1f+6.f*Lift+7.f*Impact+16.f*Brace+4.3f*Seat+Float*(3.5f-3.f*Heave100)+Jet*31.f+Drop*4.f);
    FStep Feet[2]={Step(Phase,R,Cycle,D,Lift,Seat,Turn,1),Step(Phase,R,Cycle,D,Lift,Seat,Turn,-1)};
    if(bMeasureFeet&&!Bike.Active){
        for(int S=0;S<2;++S)Sole107[S]=float(5.*(1.-Feet[S].Plant));
        StepPhase107=Phase;SoleSource107=2;
    }
    for(int Side=0;Side<2;++Side){
        auto& F=Feet[Side];const int S=Side?-1:1;
        const int Track=Side?Mo::RSide:Mo::LSide;
        const double RigHeight=Rest[Side?J::AnkleR:J::AnkleL].Z;
        const double FootT=FMath::Frac(PivotPhase+(Side?.5f:0.f));
        const double PivotLift=PivotW*FMath::Max(0.,-FMath::Sin(Tau*FootT));
        const double SkinT=FMath::Clamp(double(DrivePose*1.05f),0.,1.);
        // Strike and lift measured independently. Apply time warping to
        // reach only, retaining the source kick on the recovery half-cycle.
        const double StrideScale=FMath::Clamp(Cycle/FMath::Lerp(152.f,294.f,R),.61f,1.18f);
        const double Support=1.-FMath::SmoothStep(1.65,5.65,double(Take[Track+5]));
        const double ReachBlend=(.47+.19*R+.29*ReverseW)*SkinT;
        F.Ankle.Y=FMath::Lerp(F.Ankle.Y,Take[Track+4]*StrideScale-3.6,ReachBlend);
        F.Ankle.X=FMath::Lerp(F.Ankle.X,S*FMath::Clamp(double(Take[Track+3]),5.84,16.4),.28*SkinT);
        F.Angle=FMath::Lerp(F.Angle,FMath::Clamp(Take[Track+6],-47.f,19.f),float(.49*SkinT));
        const double Roll=FMath::Max(.119f*F.Angle,-.216f*F.Angle);
        const double Clearance=FMath::Max(Roll,double(Take[Track+5])*.74);
        F.Ankle.Z=FMath::Lerp(F.Ankle.Z-9.,Clearance,SkinT*.736)+RigHeight+.24;
        // Heel strike -> flat foot -> toe roll. Drive support velocity from
        // distance covered, not from the amplitude of the reference capture.
        // A 323 cm sprint cannot have the contact time of a 176 cm walk.
        const float Tread=FMath::Frac(Phase+(Side?.5f:0.f)+.16f)-.16f;
        const float Strike=.004f+.013f*R;
        // Cross-steps release earlier than a forward stride. At full strafe
        // the heel must lift before the ankle tries to drag the hip sideways.
        const float Lateral=FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Direction*Drive)));
        const float Off=FMath::Lerp(.405f,.198f,R)*(1.f-.207f*Lateral);
        const float SoleW=Ease(Strike-.094f,Strike+.006f,Tread)*(1.f-Ease(Off-.014f,Off+.135f,Tread));
        const float DirW=1.f-2.f*ReverseW;
        const float Extension=FMath::Clamp(((Strike+Off)*.5f-Tread)*Cycle,-42.f+Lateral*11.f,41.f-10.f*Lateral);
        const float FollowThrough=FMath::Lerp(-4.6f,-.75f,R)+Extension*DirW;
        const float Tension=DrivePose*SoleW;
        F.Ankle.Y=FMath::Lerp(F.Ankle.Y,double(FollowThrough),double(Tension));
        const float HeelExit=Ease(Off-.048f,Off+.075f,Tread);
        const float Flex=FMath::Lerp(4.f,-2.2f,Ease(Strike-.01f,Off-.085f,Tread))-HeelExit*13.5f;
        F.Angle=FMath::Lerp(F.Angle,Flex,Tension);
        const double SoleGap=FMath::Max(.123*F.Angle,-.222*F.Angle);
        F.Ankle.Z=FMath::Lerp(F.Ankle.Z,RigHeight+.15+SoleGap,double(Tension));
        F.Ankle=Twist(CrossStep).RotateVector(F.Ankle);
        if(D>.02f)F.Ankle.X=S*FMath::Max(5.58,S*F.Ankle.X);
        F.Ankle.Z+=PivotLift*5.12;F.Ankle.Y+=PivotLift*2.16*S*Turn;
        F.Plant=FMath::Lerp(F.Plant,float(Support),float(SkinT*(.68+.26*ReverseW)));
        const FQuat Base=Twist(Yaw+RootTurn-90.f);
        const bool Free=Seat>.002f||Wings>.02f||Lift>.01f||bFixture||!bMeasureFeet;
        const bool Lock=!Free&&D>.19f&&PivotLift<.1&&Tread>=Strike&&Tread<=Off;
        if(!Free)F.Plant=FMath::Lerp(F.Plant,SoleW,DrivePose);
        const FVector Predict=Origin+Base.RotateVector(F.Ankle);
        // Bleed the last supporting step into a lifted recovery. Do not drag
        // the sole over the ground as the moving pose blends back to neutral.
        auto& Settling=SettlePhase[Side];
        if(Free||Reset||Moving>=9.f||PivotW>.16f)Settling=0.;
        else if(Pinned[Side]&&Settling==0.)Settling=.00001;
        if(Settling>0.){
            auto Recover=Base.UnrotateVector(Anchors[Side]-Predict);Recover.Z=0.;
            if(Recover.SizeSquared()>FMath::Square(47.))Settling=0.;
            else{
                const double Alpha=FMath::Min(1.,Settling+Dt/.216);
                F.Ankle+=Recover*(1.-FMath::SmoothStep(.07,.94,Alpha));
                F.Ankle.Z+=FMath::Sin(Alpha*3.14159265)*FMath::Clamp(1.12+Recover.Size()*.146,1.7,5.24);
                Settling=Alpha>=1.?0.:Alpha;
            }
        }
        bool Engage=Lock&&Settling==0.&&Moving>=9.f;
        auto& CarryXY=TrailPin[Side];
        if(Free||Reset||Settling>0.)CarryXY=FVector::ZeroVector;
        if(Engage&&!Pinned[Side])Anchors[Side]=Predict+CarryXY;
        if(Engage){
            auto Pin=Anchors[Side]-Predict;Pin.Z=0.;
            const FVector LocalAim=Base.UnrotateVector(Anchors[Side]-Origin);
            // At a hard reversal or a very long frame, roll off the planted
            // foot rather than wrenching the pelvis after an obsolete anchor.
            if(Pin.SizeSquared()>30.*30.||FMath::Abs(LocalAim.Y)>45.5||S*LocalAim.X<5.58||S*LocalAim.X>27.6)
                Engage=false;
            else CarryXY=Pin;
        }
        if(!Engage&&!CarryXY.IsNearlyZero()){
            // Inertial release only affects swing, never root or controls.
            CarryXY*=FMath::Exp(-25.*double(Dt));
            F.Ankle.Z+=FMath::Min(2.38,CarryXY.Size()*.19);
        }
        F.Ankle+=Base.UnrotateVector(CarryXY);
        if(!Engage&&D>.02f)F.Ankle.X=S*FMath::Clamp(S*F.Ankle.X,5.58,27.6);
        if(Engage)FootSlip=FMath::Max(FootSlip,float(FVector::Dist2D(Anchors[Side],Origin+Base.RotateVector(F.Ankle))));
        Pinned[Side]=Engage;
        double Height=0.,Grade=0.;
        if(!Free&&Supporter.IsValid()){
            auto* Walker=Supporter.Get();
            FVector P0=Origin+Base.RotateVector(F.Ankle);P0.Z=Origin.Z;
            FVector Sole,Toe;
            if(Walker->Floor(P0,Sole)){
                Height=FMath::Clamp(Sole.Z-Origin.Z,-21.,23.);
                if(Walker->Floor(P0+Base.RotateVector(FVector(0.,15.,0.)),Toe)){
                    const double DZ=Toe.Z-Sole.Z;
                    if(FMath::Abs(DZ)<7.2)Grade=FMath::RadiansToDegrees(FMath::Atan2(DZ,15.));
                    else if(DZ<24.&&DZ>0.&&F.Plant<.64f)Height=FMath::Max(Height,Toe.Z-Origin.Z);
                }
            }
        }
        StepHeight[Side]=Reset?Height:FMath::Lerp(StepHeight[Side],Height,double(1.f-FMath::Exp(-Dt*(Height>StepHeight[Side]?41.f:23.f))));
        Slope[Side]=FMath::Lerp(Slope[Side],Grade,double(1.f-FMath::Exp(-19.f*Dt)));
        F.Angle+=float(Slope[Side])*(.31f+.69f*F.Plant);
        F.Ankle.Z+=(Height>0.?FMath::Max(StepHeight[Side],Height*(.95*F.Plant)):StepHeight[Side])*(1.-Lift);
        FootSensor[Side]=F.Ankle;
        const float Lag=FMath::Sin(Clock*1.52f+.55f*S);
        const FVector Reach(S*(10.8+2.*Jet+Lag),-11.+8.*S-24.*Jet-4.*Heave100+1.7*Lag,
                        14.+(Side?1.:8.)+10.*Jet+.96*Lag+4.*Heave100);
        F.Ankle=FMath::Lerp(F.Ankle,Reach,double(Float));
        F.Angle=FMath::Lerp(F.Angle,-23.f+3.f*S-19.f*Jet,Float);
        F.Plant*=1.f-Float;
        F.Ankle=FMath::Lerp(F.Ankle,FVector(11.*S,-9.+8.*S,13.+2.3*S),double(Drop));
    }
    float H=float(Rest[J::Pelvis].Z)-.79f-D*(2.77f+R*3.46f)+Take[Mo::HipHeight]*DrivePose*.79f;
    H+=float(FMath::Min(StepHeight[0],StepHeight[1])*.63+FMath::Max(StepHeight[0],StepHeight[1])*.22);
    H-=4.4f*Lift+7.4f*Impact;
    H+=Float*(1.7f*Breath+.9f*Drift+2.f*Heave100-2.f*Jet);
    H=FMath::Lerp(H,bWoman?54.88f:56.f,Seat);
    const float PelvisY=FMath::Lerp(-1.f+1.1f*Lean,-1.5f,Seat)-2.3f*Brace;
    // Use the rotated socket on each side, including bank and the offset
    // between the hip and the pelvis. A Y-only limit silently shortened the
    // leg at a sideways plant. First spend the ankle roll, then bend knees.
    const FQuat HipPose=Twist(YawTwist)*Bank(-1.14f*Cross+.53f*DrivePose*Take[Mo::HipBank])*Bend(.17f*Tilt);
    const float IdealHeight=H;
    for(int Side=0;Side<2;++Side)
    {
        auto& Foot=Feet[Side];
        const int Hip=Side?J::HipR:J::HipL;
        const FVector Offset=HipPose.RotateVector(Rest[Hip]-Rest[J::Pelvis]);
        const double Span=(Rest[Hip+1]-Rest[Hip]).Size()+(Rest[Hip+2]-Rest[Hip+1]).Size()-.193;
        const double DistSq=FVector::DistSquared2D(Foot.Ankle,FVector(Sway,PelvisY,0.)+Offset);
        double Limit=Foot.Ankle.Z-Offset.Z+FMath::Sqrt(FMath::Max(0.,Span*Span-DistSq));
        if(Limit<IdealHeight-2.1&&Seat<.002f&&Wings<.02f&&Lift<.01f){
            const double RollUp=FMath::Clamp(double(IdealHeight)-2.1-Limit,0.,4.8);
            Foot.Ankle.Z+=RollUp;
            Foot.Angle-=float(RollUp)*3.96f;
            Limit+=RollUp;
        }
        H=FMath::Min(H,float(Limit));
    }
    Frame.Set(J::Root,FVector::ZeroVector,FQuat::Identity);
    Frame.Set(J::Pelvis,FVector(Sway,PelvisY,H),HipPose);
    const float UpperTwist=(-YawTwist*.33f+.63f*DrivePose*Take[Mo::ChestTurn])+Turn*5.f+.95f*Drift+HeadTwist*.31f;
    Frame.Pivot(J::Lumbar,J::Pelvis,Twist(.43f*YawTwist)*Bend(.44f*Tilt)*Bank(-.72f*Cross));
    Frame.Pivot(J::Spine,J::Lumbar,Twist(.45f*UpperTwist)*Bend(.78f*Tilt+.34f*Breath)*Bank(Cross-5.f*Turn));
    Frame.Pivot(J::Chest,J::Spine,Twist(UpperTwist)*Bend(Tilt+.67f*Breath)*Bank(1.31f*Cross+.39f*DrivePose*Take[Mo::ChestBank]-(6.f+Float*6.f)*Turn+.8f*Drift));
    const float Glance=(1.f-D)*(FMath::Sin(Clock*.72f)*3.4f+FMath::Sin(Clock*1.33f)*1.2f);
    Frame.Pivot(J::Neck,J::Chest,Twist(.32f*UpperTwist+Turn*7.f+HeadTwist*.61f+.44f*Glance)*Bend(.55f*Tilt-8.25f*Read100)*Bank(.82f*Cross-4.f*Turn));
    Frame.Pivot(J::Head,J::Neck,Twist(.11f*UpperTwist-.32f*RootTurn+Turn*12.f+HeadTwist+Glance)*Bend(.13f*Tilt-.78f*D*Rhythm+.63f*Breath-1.9f*Seat-25.3f*Read100+TiltHead*(1.f-Read100))*Twist(-7.f*Read100)*Bank(-1.4f*Turn+.55f*Drift));
    for(int Side=0;Side<2;++Side)
    {
        const int S=Side?-1:1;
        const int Hip=Side?J::HipR:J::HipL,Knee=Hip+1,Ankle=Hip+2,Toe=Hip+3;
        const FVector Joint=Frame.Space[J::Pelvis].TransformPosition(Rest[Hip]-Rest[J::Pelvis]);
        const FStep& Foot=Feet[Side];
        const FQuat Sole=Twist(-S*(4.2f-2.1f*D+2.f*Seat)+CrossStep*.76f);
        Frame.Chain(Hip,Knee,Ankle,Joint,Foot.Ankle,FVector(S*(.09+.14*Seat),1,0),Sole*Bend(Foot.Angle));
        FootGap=FMath::Max(FootGap,float(FVector::Distance(Frame.At(Ankle),Foot.Ankle))*Foot.Plant);
        Frame.Pivot(Toe,Ankle,Sole*Bend(FMath::Lerp(Foot.Angle,FMath::Max(Foot.Angle,0.f),Foot.Plant)));
        const int Collar=Side?J::CollarR:J::CollarL,Upper=Collar+1,Elbow=Collar+2,Wrist=Collar+3,Palm=Collar+4;
        const float Opposite=S*FMath::Cos(P+.03f+.94f*R)*D;
        const float Grip=Side?Carry:0.f;
        Frame.Pivot(Collar,J::Chest,Frame.Space[J::Chest].GetRotation()*Bend(-Opposite*4.f-9.f*Grip)*Bank(S*(-Grip*6.f+Opposite*2.6f)));
        const FVector Shoulder=Frame.Space[Collar].TransformPosition(Rest[Upper]-Rest[Collar]);
        // The trailing arm moves from the shoulder, the elbow leads on recovery.
        const float Swing=-Opposite*(20.f+17.f*R)-6.f*R+1.75f*Drift+Lift*(S>0?23.f:-27.f);
        const float Fold=12.f+R*72.f+(18.f*R-7.f)*Opposite+1.5f*Breath+21.f*Lift+13.f*Impact;
        const FQuat UpperRot=Twist(UpperTwist)*Bend(Swing-4.f)*Bank(-S*(1.5f+2.2f*R+12.f*Lift));
        const FQuat LowerRot=Twist(UpperTwist-S*(2.f+9.f*R))*Bend(Swing+Fold-7.f)*Bank(S*(1.f+8.f*R));
        const FVector Bent=Shoulder+UpperRot.RotateVector(Rest[Elbow]-Rest[Upper]);
        FVector Target=Bent+LowerRot.RotateVector(Rest[Wrist]-Rest[Elbow]);
        // Source capture and pose model have different shoulder widths.
        // Measure the wrist relative to its own clavicle, never to actor origin.
        const int Track=Side?Mo::RSide:Mo::LSide;
        const double Ax=(bWoman?1.078:1.151);
        const FVector ReachTo=Shoulder+Twist(UpperTwist*.45f).RotateVector(
            FVector(S*FMath::Clamp(double(Take[Track])*Ax,2.88,13.47),Take[Track+1]*Ax,Take[Track+2]*Ax));
        Target=FMath::Lerp(Target,ReachTo,double(DrivePose*.76f));
        // A wool hem is wider than the trouser seam. Take the envelope
        // out of the capture before applying the independent prop poses.
        const double HemClearance=bLongCoat102?(bWoman?2.63:1.89):.52;
        Target.X=S*FMath::Max(S*Target.X,(bWoman?24.91:27.31)+HemClearance*(1.-.71*R)+1.38*D-1.61*R);
        Target=FMath::Lerp(Target,FVector(S*(17.+2.*Brace),32.+2.*S,68.8+1.5*S+.31*Breath),double(Seat));
        Target=FMath::Lerp(Target,FVector(-26.+.36*Sway,30.3+.51*Drift,118.9+(bWoman?-7.:0.)+.57*(H-Rest[J::Pelvis].Z)+.4*Breath),double(Grip));
        const float Span=39.f+10.9f*Jet+23.f*Drop+4.2f*FMath::Sin(.94f*Clock+.71f*S)-6.f*Heave100;
        const FVector Glide(S*Span+Sway,Shoulder.Y-14.-15.*Jet+8.*S+Drop*14.,Shoulder.Z-49.+18.*Jet+24.*Drop+2.*Breath+Turn*11.*S);
        Target=FMath::Lerp(Target,Glide,double(Wings));
        const float ReadArm=Side?Thumb100:Read100;
        const double ThumbPress=2.7*Tap100;
        // The bench lowers the hips by 35 cm. Keep the handset at chest height as we sit.
        const double LapDrop=(bWoman?28.:32.6)*Seat+(bWoman?7.8:0.);
        const FVector Held=Side?FVector(-5.65+ThumbPress,31.4+2.2*Seat+ThumbPress,118.5-LapDrop+.42*Breath+3.4*Tap100):
            FVector(9.2+.24*Drift,36.5+2.2*Seat+.36*Breath,118.1-LapDrop+.55*Breath);
        // The left wrist travels from coat to screen. A small inward arc keeps the forearm out of the lap.
        Target=FMath::Lerp(Target,Held,double(ReadArm))+FVector(S*7.,8.,0.)*double(4.f*ReadArm*(1.f-ReadArm));
        const FVector Pole=FMath::Lerp(FVector(S*.24,-1,-.45),FVector(S*.49,-.57,-1),double(FMath::Max(Grip,Seat)));
        FQuat Hand=LowerRot*Bend(-6.f-6.f*R+2.4f*D*Wave);
        Hand=FQuat::Slerp(Hand,Twist(S*29.f)*Bend(48.f),Seat);
        Hand=FQuat::Slerp(Hand,Bend(128.f)*Bank(-10.f),Grip);
        Hand=FQuat::Slerp(Hand,Twist(-S*18.f)*Bank(-S*(19.f+16.f*Jet+Drop*35.f))*Bend(-17.f+Breath*2.f),Wings);
        Hand=FQuat::Slerp(Hand,Twist(-S*18.f)*Bend(Side?115.f+11.f*Tap100:134.f)*Bank(S*22.f),ReadArm);
        Frame.Chain(Upper,Elbow,Wrist,Shoulder,Target,FMath::Lerp(Pole,FVector(S*.77,-.35,-.86),double(ReadArm)),Hand);
        Frame.Pivot(Palm,Wrist,Hand*Bend(-6.f*Seat-3.f*Grip));
    }

    // Three pairs of seam controls carry the long coat around the knees.
    // Set world-space ring centres, then convert to local tracks in one pass.
    for(int Side=0;Side<2;++Side)
    {
        const int S=Side?-1:1,Knee=Side?J::KneeR:J::KneeL,Tail=Side?J::TailR:J::TailL;
        const FVector KN=Frame.At(Knee);
        const float ThighAngle=FMath::RadiansToDegrees(FMath::Atan2(float(KN.Y)-PelvisY,H-float(KN.Z)));
        const float Flutter=S*D*FMath::Sin(P-.63f)+Wings*FMath::Sin(Clock*6.7f+.6f*S);
        for(int N=0;N<3;++N)
        {
            const int I=Tail+N;const float Z=float(Rest[I].Z);
            const float Weight=FMath::Clamp((float(Rest[J::Pelvis].Z)-Z)/(bWoman?39.3f:42.9f),0.f,1.f);
            FVector Point=FMath::Lerp(Frame.At(J::Pelvis),KN,double(Weight));
            Point.X=10.*S+.81*Sway*(1.-Weight)+S*D*Weight+.71*Flutter;
            Point.Y=FMath::Lerp(PelvisY+1.,Point.Y+2.,double(.61f+.18f*Weight))-.96*Flutter*Weight;
            Point.Z+=.95*Weight*D;
            // Fit the two edges separately. The knee lifts the front of the
            // coat; the rear edge trails around the thigh instead of riding up.
            const float FrontY=FMath::Max(17.f+Weight*float(KN.Y)*.86f,12.f-Weight*D);
            const float BackY=-20.f+Weight*(.79f*FMath::Min(float(KN.Y),0.f)-3.f*D-1.5f*Flutter);
            const float FrontZ=H+Z-float(Rest[J::Pelvis].Z)+Weight*FMath::Max(0.f,float(KN.Z)-H+42.f)*.82f;
            const float BackZ=H+Z-float(Rest[J::Pelvis].Z)+Weight*(2.4f*D+1.5f*Flutter);
            const float DY=FrontY-BackY,DZ=FrontZ-BackZ;
            const float Drape=FMath::Clamp(D+.8f*Lift+Wings,0.f,1.f);
            Point.Y=FMath::Lerp(Point.Y,BackY+DY*(20./37.),double(Drape));
            Point.Z=FMath::Lerp(Point.Z,BackZ+DZ*(20./37.),double(Drape));
            const float SeatedY[]={20.f,32.f,44.f},SeatedZ[]={55.3f,55.f,50.4f},SeatedAngle[]={74.f,76.f,29.f};
            const FVector Lap(11.*S,SeatedY[N]+1.2*S,SeatedZ[N]);
            Point.Y-=(5.*Float+9.*Jet+3.*Drop)*Weight;Point.Z+=Weight*(2.2*Jet+6.*Drop+1.5*Wings*Flutter);
            Point=FMath::Lerp(Point,Lap,double(Seat));
            const float Fit=FMath::Lerp(ThighAngle*(.49f-.12f*N),FMath::RadiansToDegrees(FMath::Atan2(DZ,DY)),Drape);
            const float Pitch=FMath::Lerp(Fit,SeatedAngle[N],Seat);
            const float Depth=FMath::Clamp(FMath::Sqrt(DY*DY+DZ*DZ)/37.f,.96f,1.86f);
            const float Width=FMath::Lerp(FMath::Lerp(1.f,Depth,Drape),N==2?.82f:.61f,Seat);
            Frame.Set(I,Point,Twist(YawTwist*(1.f-Weight))*Bend(Pitch)*Bank(-S*D*Weight*2.f),FVector(1.,Width,1.));
        }
    }
    const float Lag=D*FMath::Sin(P-.55f+.64f*R);
    const FVector Bag=Frame.Space[J::Lumbar].TransformPosition(Rest[J::Satchel]-Rest[J::Lumbar]);
    Frame.Set(J::Satchel,Bag+FVector(.75*Lag,-.72*D+3.*Seat,.67*D*Rhythm+.8*Lift),
        Twist(UpperTwist*.58f)*Bank(-1.94f*Lag+Lean)*Bend(Tilt*.42f-2.6f*D+2.f*Seat));
    Frame.Pivot(J::Scarf,J::Chest,Frame.Space[J::Chest].GetRotation()*Bend(.42f*Breath));
    if(Read100>0.f){
        FQuat PhoneRotation=Twist(9.f)*Bend(-28.f-Read100*10.f+.88f*Breath)*Bank(3.f);
        Handset100=FTransform(PhoneRotation,Frame.At(J::PalmL)+FVector(-1.3,1.85,4.53),FVector(FMath::Clamp(Read100*4.8f,.05f,1.f)));
    }
    const FVector GripPoint=Frame.At(J::PalmR)+FVector(1.25,1.12,.2);
    const float Shaft=FMath::Max(.0001f,Ease(.17f,.66f,Opening)*(1.f-Seat));
    const float Breadth=Shaft*(.052f+.948f*Spread);
    const FQuat ShaftRot=Bank(1.3f*Lag+2.1f*Turn)*Bend((1.f-Spread)*-20.f-1.8f*R+.7f*Breath);
    Frame.Set(J::Handle,GripPoint,ShaftRot,FVector(Shaft));
    Frame.Set(J::Silk,GripPoint+ShaftRot.RotateVector((Rest[J::Silk]-Rest[J::Handle])*Shaft),
        ShaftRot,FVector(Breadth,Breadth,Shaft));
    }

    // Complete each independent chain after IK. No simulation feeds translation
    // back into the player root. Facial weights and jaw use this same clock.
    {
        const float T=Clock;
        const float Swing=FMath::Sin(Phase*Tau);
        // A messenger bag bears on the back. The camera uses that same
        // accessory joint but swings from a front lug on the lower sternum.
        // Rotating the latter around the backpack produces a 28 cm lever.
        if(bFrontCamera102){
            const auto& Torso=Frame.Space[J::Spine];
            const auto Belt=Torso.GetRotation();
            const FVector Lug(0.,bWoman?17.2:17.34,bWoman?107.1:115.08);
            const float Spin=Bike.Active?float(FMath::Sin(Bike.CrankAngle)*Bike.Effort):Swing*Drive;
            const float Sway=FMath::Clamp(Spin+.35f*Turn,-1.f,1.f);
            const float Reach=Bike.Active?2.31f+.63f*float(Bike.Drive.stand):.64f+.47f*Drive;
            const FQuat Rot=Belt*Bank(2.24f*Sway)*Bend((Bike.Active?5.f:1.07f)-1.34f*Spin);
            const FVector Pendulum(.52*Sway,Reach,.25*Spin+.77*Lift);
            const FVector Centre=Torso.TransformPosition(Lug-Rest[J::Spine]+Pendulum);
            Frame.Set(J::Satchel,Centre+Rot.RotateVector(Rest[J::Satchel]-Lug),Rot);
        }
        const float Dash=Bike.Active?FMath::Clamp(float(Bike.Effort),0.f,1.f):Drive*Run;
        Exertion=Toward(Exertion,Dash,Exertion>Dash?.68f:2.8f,Dt);
        const float Breath=FMath::Sin(T*(1.71f+Exertion*.031f));
        const float Reading=Bike.Active?0.f:Phone100;
        const float EasePose=1.f-FMath::Clamp(.69f*Drive+.63f*Lift+Hover100,0.f,1.f);
        const float Toss=FMath::Clamp(.34f*FMath::Abs(Turn)+Lean*.18f+.42f*Impact,-1.f,1.f);
        const float BlinkTime=FMath::Fmod(T+WalkKey*.137f,9.39f);
        auto Close=[&](float A,float Period){
            return Ease(0.f,.29f*Period,BlinkTime-A)*(1.-Ease(.48f*Period,Period,BlinkTime-A));};
        Shut=FMath::Max3(float(Close(2.413f,.206f)),float(Close(5.842f,.191f)),float(Close(6.139f,.148f))*.78f);
        Shut=FMath::Lerp(bWoman?.085f:.119f,1.f,Shut);
        Smile=.057f+.047f*Breath+.065f*EasePose*FMath::Max(0.f,FMath::Sin(.415f*T));
        Alert=FMath::Clamp(.16f*Lift+.067f*Breath+.04f*Toss,-.085f,.26f);
        OpenLip=FMath::Clamp(Exertion*(.23f+.121f*FMath::Sin(5.07f*T))+.09f*Lift+.011f*Breath,0.f,.46f);
        if(bFixture){
            // Four independent studio controls. Crossfade between targets so
            // e.g. opening the mouth does not force an eye blink.
            static constexpr float Pose[][4]={{0,0,0,0},{0,.90f,0,.36f},{0,.02f,1.f,.24f},{1.f,.02f,0,0},{1.f,.80f,1.f,.37f}};
            float* Values[4]={&Shut,&Smile,&OpenLip,&Alert};
            for(int m=0;m<4;++m){
                auto& Out=ExpressionA102[m];
                const float Want=PoseSelector102?Pose[PoseSelector102%5][m]:*Values[m];
                Out=FMath::Lerp(Out,Want,1.f-FMath::Exp(-Dt*(m==0?39.f:19.f)));
                if(PoseSelector102||LowPose>.003f)*Values[m]=Out;
            }
        }
        const float Gaze=(Bike.Active?float(Bike.Steer)*.145f:3.1f*Turn+HeadTwist*.24f)*(1.f-Reading);
        const float Saccade=FMath::Sin(.92f*T)*1.66f+FMath::Tanh(FMath::Sin(1.64f*T)*8.f)*.72f;
        const FQuat Brain=Frame.Space[J::Head].GetRotation();
        const float SideLean=Bike.Active?Bike.Roll*.13f:Turn*3.f;
        const float Drift=.67f*Swing*Drive+.37f*Breath+Toss;
        const auto Follow=[&](int I){
            const int Parent=J::Parent[I];Frame.Pivot(I,Parent,Frame.Space[Parent].GetRotation());
        };
        for(int i=J::ScapulaL;i<J::Count;i++)Follow(i);
        Frame.Pivot(J::Jaw,J::Head,Brain*Bend(-2.1f*OpenLip));Follow(J::Lips);
        Frame.Pivot(J::Occipital,J::Neck,FQuat::Slerp(Frame.Space[J::Neck].GetRotation(),Brain,.69));
        const float SpeedWind=Bike.Active?FMath::Clamp(float(Bike.Speed)*.00049f,0.f,1.f):Wind100*.72f;
        Frame.Pivot(J::Crown,J::Head,Brain*Bank(.94f*SideLean)*Bend(1.6f*SpeedWind+.66f*Drift));
        Frame.Pivot(J::Pony,J::Crown,Brain*Bank(-3.7f*Swing*(.25f+Dash)-SideLean)*Bend(-12.f*SpeedWind+5.f*FMath::Sin(T*6.3f)*Dash+2.4f*Toss));
        Frame.Pivot(J::Tassel,J::Scarf,Frame.Space[J::Scarf].GetRotation()*Bend(-13.f*SpeedWind-1.56f*Drift)*Bank(SideLean));
        for(int Side=0;Side<2;Side++)
        {
            const int S=Side?-1:1,Shoulder=Side?J::ShoulderR:J::ShoulderL,Hip=Side?J::HipR:J::HipL;
            const int Elbow=Shoulder+1,Wrist=Elbow+1,Palm=Wrist+1;
            const int Sc=Side?J::ScapulaR:J::ScapulaL,Eye=Side?J::EyeR:J::EyeL;
            auto Rot=[&](int I){return Frame.Space[I].GetRotation();};
            const auto Hinge=[&](int I,int A,int B,float W){
                // Retain the exact long-bone direction; only let axial twist
                // spread into the forearm/sleeve. A full slerp bends the bone.
                const FVector Axis=(Frame.At(B)-Frame.At(A)).GetSafeNormal();
                FQuat SwingRot,TwistRot;
                const auto Rel=(Rot(B)*Rot(A).Inverse()).GetNormalized();
                Rel.ToSwingTwist(Axis,SwingRot,TwistRot);
                Frame.Pivot(I,A,FQuat::Slerp(FQuat::Identity,TwistRot,W)*Rot(A));
            };
            Frame.Pivot(Sc,J::Chest,FQuat::Slerp(Rot(J::Chest),Rot(Shoulder-1),.64));
            Hinge(Sc+1,Shoulder,Elbow,.38f);Hinge(Sc+2,Elbow,Wrist,.44f);
            Hinge(Sc+3,Hip,Hip+1,.32f);Follow(Sc+4);
            // Part the inner trouser on the loaded part of the pedal cycle.
            // The helper has no children in either rigid leg chain. The shin,
            // boot, pedal and knee hinge keep the solver's exact positions.
            if(Bike.Active&&Bike.Drive.model99!=4){
                const double Fall=1.-FMath::SmoothStep(-31.,8.,Frame.At(Hip+1).Z-Frame.At(Hip).Z);
                const double Soft=bWoman?(Bike.Drive.model99==7?3.42:2.81):.84;
                Frame.Space[Sc+3].AddToTranslation(FVector(S*Soft*Fall*(1.-double(Bike.Support)),0.,0.));
            }
            const float Shaft=Side?Ease(.05f,.71f,Opening):0.f;
            const float CycleGrip=Bike.Active?1.f-(Bike.Trick99==3?float(Bike.Stunt99):0.f):0.f;
            const float Fist=FMath::Max(CycleGrip,Shaft);
            const float Wrap=FMath::Max(Fist,(Side?.24f:.72f)*Reading);
            for(int Digit=0;Digit<5;++Digit){
                const int Start=Sc+5+Digit*3;
                for(int Segment=0;Segment<3;Segment++){
                    const int Id=Start+Segment,Parent=J::Parent[Id];
                    // Neutral metacarpal cascade, less bend at the index, increasing
                    // through the last two fingers. Avoid a flat paper-hand at rest.
                    const float Relax=(1.f-FMath::Clamp(Hover100+Plunge100,0.f,1.f))*(1.f-Reading)*(1.f-Seat)*(1.f-Wrap);
                    const float Curve=Segment==0?2.3f:Segment==1?7.9f:4.6f;
                    const float Loose=(3.72f+1.62f*Digit+Dash*9.64f+1.08f*Breath+.69f*S*Drift)*(Segment==1?1.34f:.83f)
                        +Relax*(Curve+.95f*(Digit-1))*(1.f-.37f*Dash);
                    const float Fold=Segment==0?33.f:Segment==1?59.f:32.f;
                    const float Curl=FMath::Lerp(Loose,Fold+1.2f*Digit,Wrap);
                    const float Spread=Segment==0?(1.f-Wrap)*(-8.38f+Digit*3.534f):0.f;
                    const FQuat B=Digit?
                        (Bank(S*Curl)*Bend(Spread)):
                        (Bend(2.f+Wrap*(Segment?15.f:-19.f)+Reading*Tap100*13.f)*Twist(S*Wrap*(Segment?8.f:26.f))*Bank(S*(3.f+Wrap*8.f)));
                    // First phalanx adduction, opposed thumb, angled tips.
                    FQuat Phalanx=B;
                    if(CycleGrip>.0001f){
                        const auto* C=ThamesBrace102::Digit[bWoman?1:0][Digit*3+Segment];
                        const FQuat GripPose=Bank(S*C[0])*Bend(C[1])*Twist(S*C[2]);
                        Phalanx=FQuat::Slerp(B,GripPose,CycleGrip);
                    }
                    Frame.Pivot(Id,Parent,Rot(Parent)*Phalanx);
                }
            }
            const float Converge=Reading*5.1f+float(bFixture)*1.2f;
            Frame.Pivot(Eye,J::Head,Brain*Twist(Gaze+.65f*Saccade+Converge*S)*Bend(-Reading*6.4f+.42f*Breath));
            Frame.Pivot(Eye+1,J::Head,Brain);Frame.Pivot(Eye+2,J::Head,Brain);
            Frame.Set(Eye+3,Frame.At(Eye+3)+FVector(0.,.007,.158*Alert),Brain);
            Frame.Set(Eye+4,Frame.At(Eye+4)+FVector(0.,.02,.08*Smile),Brain);
            Frame.Set(Eye+5,Frame.At(Eye+5)+FVector(.096*S*Smile,0.,.12*Smile),Brain);
            Frame.Pivot(Eye+6,J::Pelvis,FQuat::Slerp(Rot(J::Pelvis),Rot(Hip),Bike.Active?.93:.68));
            if(Bike.Active){
                // Lift the fronts over each moving thigh. Keep the vent
                // halves to the sides of the saddle, bags and back wheel.
                const float Jounce=FMath::Sin(Bike.CrankAngle+.34)*S*Bike.Effort;
                const float LiftKnee=Ease(-23.f,9.f,float(Frame.At(Hip+1).Z-Frame.At(Hip).Z));
                const int Flap=Side?J::TailR:J::TailL;
                const FVector HipPoint=Frame.At(Hip);
                const FQuat LapRot=FQuat::Slerp(Rot(J::Pelvis),Rot(Hip),.904);
                Frame.Set(Eye+6,HipPoint+LapRot.RotateVector(Rest[Eye+6]-Rest[Hip])+
                    FVector(1.51*S,.96,1.5+1.27*LiftKnee),LapRot);
                for(int Q=1;Q<=2;++Q)
                    Frame.Space[Flap+Q].AddToTranslation(FVector(S*Q*1.13,1.18*Q,1.14*Q+.37*Jounce));
                if(bLongCoat102){
                    // The small frame brings the knees almost to chest level.
                    // Lift each front and carry its rear vent outside the crank.
                    const double High=Ease(-16.f,7.f,float(Frame.At(Hip+1).Z-HipPoint.Z));
                    Frame.Space[Eye+6].AddToTranslation(FVector(0.,3.12,4.8)*High+FVector(0.,.22,.44)*LiftKnee);
                    for(int Q=0;Q<3;++Q)
                        Frame.Space[Flap+Q].AddToTranslation(FVector(S*5.27,6.01,-5.71)*High*(.60+.46*Q));
                }
            }else if(bLongCoat102){
                // Front pivots follow the raised thigh, while the opposite
                // panel trails. The pelvis remains the pivot for the welt.
                const FVector HipPoint=Frame.At(Hip);
                const double Reach=Frame.At(Hip+1).Y-HipPoint.Y;
                const double Feed=FMath::SmoothStep(4.,25.,Reach);
                const double Progress=FMath::Lerp(Feed,1.,double(Seat));
                const auto Baseline=Frame.Space[Eye+6];
                const auto Tuck=FQuat::Slerp(Rot(J::Pelvis),Rot(Hip),1.-.069*Seat);
                const FVector DrapePoint=HipPoint+Tuck.RotateVector(Rest[Eye+6]-Rest[Hip])+
                    FVector(S*(1.52*Seat),1.45+1.01*Seat,1.6+2.08*Seat);
                Frame.Set(Eye+6,FMath::Lerp(Baseline.GetLocation(),DrapePoint,Progress),
                    FQuat::Slerp(Baseline.GetRotation(),Tuck,Progress));
                const double Trail=FMath::SmoothStep(6.,18.,-Reach)*(1.-Seat);
                for(int Q=0;Q<3;++Q)
                    Frame.Space[(Side?J::TailR:J::TailL)+Q].AddToTranslation(FVector(.51*S,-2.94,.46)*Trail*(.64+.34*Q));
            }
            if(bLongCoat102)
            {
                // The free vent cannot follow the direction of the thigh alone.
                // A returning heel can be almost level with the knee on the
                // compact trike. Resolve each side in the final IK frame.
                const auto H0=Frame.At(Hip);
                const auto K0=Frame.At(Hip+1);
                const auto A0=Frame.At(Hip+2);
                const int Back=Side?J::TailR:J::TailL;
                const double Hook=K0.Y-A0.Y;
                if(Bike.Active)
                {
                    const double Pull=FMath::SmoothStep(1.,27.,Hook)*(1.+.27*FMath::SmoothStep(-26.,-6.,K0.Z-H0.Z))+
                        .18+.22*FMath::SmoothStep(-36.,-25.,A0.Z-K0.Z);
                    const double Clear=14.6*FMath::SmoothStep(30.,36.,Hook)*FMath::SmoothStep(-26.,-15.,A0.Z-K0.Z);
                    // Longer male femurs pull the inner placket over the belt
                    // and raise the return pedal behind the vent.
                    const double ReturnFold=bWoman?0.:3.6*FMath::SmoothStep(29.,35.,Hook)*FMath::SmoothStep(-30.,-23.,A0.Z-K0.Z);
                    if(!bWoman)
                        Frame.Space[Eye+6].AddToTranslation(FVector(0.,.15,3.5)*(.32+.68*FMath::SmoothStep(-34.,-16.,K0.Z-H0.Z)));
                    static constexpr double Fold[3]={.024,.43,1.};
                    for(int J0=0;J0<3;++J0)
                    {
                        const double F0=Fold[J0];
                        Frame.Space[Back+J0].AddToTranslation(FVector(.48*S*Pull,-13.695*Pull-.55*ReturnFold,1.75*Pull+(Clear+ReturnFold)*F0)*F0);
                    }
                }
                else
                {
                    const double Kick=FMath::SmoothStep(6.2,34.,Hook)*FMath::SmoothStep(2.,23.,H0.Y-A0.Y);
                    const double BendBack=1.-FMath::SmoothStep(4.,20.,K0.Z-A0.Z);
                    static constexpr double Roll[3]={.018,.316,1.},TuckIn[3]={1.,.35,.04};
                    for(int J0=0;J0<3;++J0)
                        Frame.Space[Back+J0].AddToTranslation(
                            FVector(1.28*S,-10.6,6.6+13.6*BendBack)*(Kick*Roll[J0])+
                            FVector(0.,-5.1,-5.6)*(Seat*TuckIn[J0]));
                }
            }
            Frame.Pivot(Eye+7,J::Head,Brain*Bank(SideLean*.55f-.7f*Drift)*Bend(-4.3f*SpeedWind+1.1f*Drift));
        }
    }

    for(int I=0;I<J::Count;++I)
    {
        const int Parent=J::Parent[I];
        FTransform& Local=Mesh->BoneSpaceTransforms[I];
        Local=Parent<0?Frame.Space[I]:Frame.Space[I].GetRelativeTransform(Frame.Space[Parent]);
        Local.NormalizeRotation();
    }
    if(Bike.Active){
        const auto Base=Bike.Cockpit102(Origin,bEye);
        Mesh->SetWorldLocationAndRotation(Base.GetLocation(),Base.GetRotation());
    }else Mesh->SetWorldLocationAndRotation(Origin,FRotator(0.,Yaw+RootTurn-90.,0.));
    Mesh->RefreshBoneTransforms(nullptr);
    Mesh->RefreshFollowerComponents();
    if(!Mesh->IsVisible())Mesh->SetVisibility(true);
    bWasVisible=true;
    return true;
}

FString FThamesRig::Sample() const
{
    namespace J=ThamesStudio102;
    const auto* Mesh=Body.Get();
    FString Row=FString::Printf(TEXT("%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f"),
        Mesh?Mesh->GetNumBones():0,int(bWasVisible),Phase,Drive,Run,Lift,Impact,Seat,Opening);
    if(!Mesh||Mesh->GetNumComponentSpaceTransforms()!=int32(J::Count))return Row;
    for(int I:{J::Pelvis,J::Head,J::AnkleL,J::AnkleR,J::KneeL,J::KneeR,J::ElbowL,J::ElbowR,J::PalmL,J::PalmR,J::Handle,J::HemL,J::HemR,J::Satchel})
    {
        const FVector P=Mesh->GetComponentSpaceTransforms()[I].GetLocation();
        Row+=FString::Printf(TEXT(",%.3f,%.3f,%.3f"),P.X,P.Y,P.Z);
    }
    return Row;
}
