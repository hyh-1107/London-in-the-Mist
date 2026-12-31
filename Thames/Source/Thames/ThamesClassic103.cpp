#include "ThamesRig.h"
// City 101B silhouette with the current crank, seat and steering points.
// Only this path uses the original local bind coordinates.
#include "ThamesRigBind.h"
#include "Components/PoseableMeshComponent.h"

namespace ThamesClassic103
{
    namespace J=ThamesRig88;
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
        FTransform Space[J::Count];
        FVector At(int I)const{return Space[I].GetTranslation();}
        void Set(int I,const FVector& P,const FQuat& Q,const FVector& Scale=FVector::OneVector)
        {
            Space[I]=FTransform(Q.GetNormalized(),P,Scale);
        }
        void Pivot(int I,int Parent,const FQuat& Q)
        {
            Set(I,Space[Parent].TransformPosition(J::Bind[I]-J::Bind[Parent]),Q);
        }
        // Geometric two-link solve in character space. Keep a little flexion
        // even at full extension; the elbow/knee plane never inverts.
        void Chain(int A,int B,int C,const FVector& Start,FVector Goal,const FVector& Pole,const FQuat& EndRot)
        {
            const FVector U=J::Bind[B]-J::Bind[A],V=J::Bind[C]-J::Bind[B];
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
    // The same 35-joint scan rides the roadster. Foot targets are resolved
    // from the crank pins, and hand targets from the steering pivot.
    static void Roadster(FTravellerFrame& Pose,const FThamesCycle& Bike,float Time)
    {
        const float Push=Bike.Effort;
        const float Wave=FMath::Sin(Bike.CrankAngle),Pump=Push*Wave;
        const float Rise=Push*(.73f+.72f*FMath::Cos(2.*Bike.CrankAngle));
        const float Stand=float(Bike.Drive.stand);
        const float PedalLean=5.f*Stand;
        const float Breath=FMath::Sin(Time*1.76f);
        const float Pitch=-22.f-PedalLean-.55f*Rise;
        Pose.Set(J::Root,FVector::ZeroVector,FQuat::Identity);
        Pose.Set(J::Pelvis,FVector((1.7+2.2*Stand)*Pump-3.*Bike.Support,-13.4+2.8*Stand,98.8+Bike.Size102().SeatRise+Rise+5.1*Stand-4.4*Bike.Support),Bank(-2.7f*Pump)*Bend(-5.f));
        Pose.Pivot(J::Lumbar,J::Pelvis,Bend(.64f*Pitch)*Bank(-Pump));
        Pose.Pivot(J::Spine,J::Lumbar,Bend(.92f*Pitch)*Twist(2.6f*Pump));
        Pose.Pivot(J::Chest,J::Spine,Bend(Pitch+.5f*Breath)*Bank(2.8f*Pump)*Twist(3.7f*Pump));
        Pose.Pivot(J::Neck,J::Chest,Bend(-13.f)*Twist(float(Bike.Steer)*.21f));
        Pose.Pivot(J::Head,J::Neck,Bend(-3.8f+.85f*Breath)*Twist(float(Bike.Steer)*.54f)*Bank(float(Bike.Roll)*.52f));
        for(int Side=0;Side<2;++Side)
        {
            const int S=Side?-1:1,Hip=Side?J::HipR:J::HipL,Knee=Hip+1,Ankle=Hip+2;
            const FVector Start=Pose.Space[J::Pelvis].TransformPosition(J::Bind[Hip]-J::Bind[J::Pelvis]);
            const FQuat Foot=Bend(FMath::Lerp(-5.2f-4.4f*S*Wave,-26.f,S<0?float(Bike.Support):0.f));
            FVector Target=Bike.Platform(S)-Foot.RotateVector(FVector(0,12.7,-10.2));
            if(S<0)Target=FMath::Lerp(Target,FVector(-23.,-6.,18.),Bike.Support);
            Pose.Chain(Hip,Knee,Ankle,Start,Target,FVector(S*.22,1,0),Foot);
            Pose.Pivot(Ankle+1,Ankle,Foot);
            const int Collar=Side?J::CollarR:J::CollarL,Upper=Collar+1,Elbow=Collar+2,Wrist=Elbow+1,Palm=Wrist+1;
            Pose.Pivot(Collar,J::Chest,Bend(-18.f)*Twist(2.f*Pump));
            const FVector Shoulder=Pose.Space[Collar].TransformPosition(J::Bind[Upper]-J::Bind[Collar]);
            const FQuat Hand=Twist(float(Bike.Steer)+S*8.f)*Bend(46.f);
            FVector WristTarget=(Bike.Bar102(S,false,false).GetLocation()/FThamesCycle::Scale102())+FVector(0,0,1.9)-Hand.RotateVector(J::Bind[Palm]-J::Bind[Wrist]);
            if(Bike.Trick99==3)WristTarget=FMath::Lerp(WristTarget,Shoulder+FVector(S*48.,5.,16.),Bike.Stunt99);
        Pose.Chain(Upper,Elbow,Wrist,Shoulder,WristTarget,FVector(S*.67,-1,-.83),Hand);
            Pose.Pivot(Palm,Wrist,Hand*Bend(-15.f));
            const int Tail=Side?J::TailR:J::TailL;
            for(int N=0;N<3;++N)
            {
                const int I=Tail+N;
                const double U=(92.-J::Bind[I].Z)/42.;
                FVector P=FMath::Lerp(Pose.At(J::Pelvis),Pose.At(Knee),U);
                P.Y-=3.8*U;P.X=S*(10.6+1.8*U)+1.2*Pump;P.Z+=.4*U;
                Pose.Set(I,P,Bend(29.f+float(U)*5.f-4.f*S*Wave)*Bank(-2.f*S),FVector(1.05,.96-.2*U,1.));
            }
        }
        Pose.Pivot(J::Satchel,J::Lumbar,Bend(-10.f)*Bank(-2.f*Pump));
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

bool FThamesRig::Classic103(const FVector& Origin,float Yaw,float Speed,float Delta,float Air,float Land,bool bRain)
{
    using namespace ThamesClassic103;
    UPoseableMeshComponent* Mesh=Body.Get();
    if(!Mesh||Mesh->BoneSpaceTransforms.Num()!=int32(J::Count))return false;
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_TravellerRig);
    const float Dt=FMath::Clamp(Delta,.0001f,.08f);
    const float Metres=float(FVector::Dist2D(Origin,LastOrigin))*.01f;
    const bool Reset=!bWasVisible||Metres>1.4f||Delta>.24f;
    const float Rate=Reset?0.f:FMath::FindDeltaAngleDegrees(LastYaw,Yaw)/Dt;
    if(Reset)
    {
        Drive=Run=Turn=Lean=Impact=0;Opening=bRain?1.f:0.f;Lift=Air;LastSpeed=Speed;
        Phase=.24f;Pace=0;
        for(int I=0;I<J::Count;++I)
            if(Mesh->GetBoneName(I)!=FName(J::Names[I]))return false;
    }
    FTravellerFrame Frame;
    if(Bike.Active)
    {
        Clock=FMath::Fmod(Clock+Dt,3600.f);
        LastOrigin=Origin;LastYaw=Yaw;
        Roadster(Frame,Bike,Clock);
    }
    else
    {
    const float Travel=Reset?0.f:FMath::Min(100.f*Metres/.965f,Dt*760.f);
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
    const float Cycle=FMath::Lerp(FMath::Lerp(87.f,142.f,Ease(15,200,Pace)),336.f,R);
    const float TravelStep=FMath::Min(Travel,Moving*Dt*1.25f);
    const bool Reverse=Transfer>.01f&&FVector::DotProduct(Origin-LastOrigin,FRotator(0.,Yaw,0.).Vector())<0;
    LastOrigin=Origin;
    Phase=FMath::Frac(1.f+Phase+(Reverse?-1.f:1.f)*TravelStep/Cycle*(1.f-.94f*Lift)*(1.f-Seat));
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
    const float YawTwist=FMath::Cos(P+.14f+.79f*R)*(5.1f+3.8f*R)*D;
    const float Tilt=-(2.8f*D+9.6f*R+Lean*4.1f+6.f*Lift+7.f*Impact+16.f*Brace+4.3f*Seat+Float*(3.5f-3.f*Heave100)+Jet*31.f+Drop*4.f);
    FStep Feet[2]={Step(Phase,R,Cycle,D,Lift,Seat,Turn,1),Step(Phase,R,Cycle,D,Lift,Seat,Turn,-1)};
    if(bMeasureFeet&&!Bike.Active){
        for(int S=0;S<2;++S)Sole107[S]=float(5.*(1.-Feet[S].Plant));
        StepPhase107=Phase;SoleSource107=2;
    }
    for(int Side=0;Side<2;++Side){
        auto& F=Feet[Side];const int S=Side?-1:1;
        const float Lag=FMath::Sin(Clock*1.52f+.55f*S);
        const FVector Reach(S*(10.8+2.*Jet+Lag),-11.+8.*S-24.*Jet-4.*Heave100+1.7*Lag,
                        14.+(Side?1.:8.)+10.*Jet+.96*Lag+4.*Heave100);
        F.Ankle=FMath::Lerp(F.Ankle,Reach,double(Float));
        F.Angle=FMath::Lerp(F.Angle,-23.f+3.f*S-19.f*Jet,Float);
        F.Plant*=1.f-Float;
        F.Ankle=FMath::Lerp(F.Ankle,FVector(11.*S,-9.+8.*S,13.+2.3*S),double(Drop));
    }
    float H=91.45f-D*(3.8f+R*4.1f)-D*(1.93f*Rhythm+R*3.07f*FMath::Cos(2*P-1.7f));
    H-=4.4f*Lift+7.4f*Impact;
    H+=Float*(1.7f*Breath+.9f*Drift+2.f*Heave100-2.f*Jet);
    H=FMath::Lerp(H,56.f,Seat);
    const float PelvisY=FMath::Lerp(-1.f+1.1f*Lean,-1.5f,Seat)-2.3f*Brace;
    // Keep ankle locations reachable with a slightly bent knee at contact.
    for(const auto& Foot:Feet)
    {
        const float DY=float(Foot.Ankle.Y)-PelvisY;
        const float Limit=float(Foot.Ankle.Z)+FMath::Sqrt(FMath::Max(0.f,82.55f*82.55f-DY*DY));
        H=FMath::Min(H,Limit);
    }
    Frame.Set(J::Root,FVector::ZeroVector,FQuat::Identity);
    Frame.Set(J::Pelvis,FVector(Sway,PelvisY,H),Twist(YawTwist)*Bank(-2.4f*Cross)*Bend(.17f*Tilt));
    const float UpperTwist=-YawTwist*.92f+Turn*6.f+.95f*Drift;
    Frame.Pivot(J::Lumbar,J::Pelvis,Twist(.43f*YawTwist)*Bend(.44f*Tilt)*Bank(-.72f*Cross));
    Frame.Pivot(J::Spine,J::Lumbar,Twist(.45f*UpperTwist)*Bend(.78f*Tilt+.34f*Breath)*Bank(Cross-5.f*Turn));
    Frame.Pivot(J::Chest,J::Spine,Twist(UpperTwist)*Bend(Tilt+.67f*Breath)*Bank(2.5f*Cross-(7.f+Float*6.f)*Turn+.8f*Drift));
    const float Glance=(1.f-D)*(FMath::Sin(Clock*.72f)*3.4f+FMath::Sin(Clock*1.33f)*1.2f);
    Frame.Pivot(J::Neck,J::Chest,Twist(.32f*UpperTwist+Turn*9.f+.44f*Glance)*Bend(.55f*Tilt-8.25f*Read100)*Bank(.82f*Cross-4.f*Turn));
    Frame.Pivot(J::Head,J::Neck,Twist(.11f*UpperTwist+Turn*13.f+Glance)*Bend(.13f*Tilt-.78f*D*Rhythm+.63f*Breath-1.9f*Seat-25.3f*Read100)*Twist(-7.f*Read100)*Bank(-1.4f*Turn+.55f*Drift));
    for(int Side=0;Side<2;++Side)
    {
        const int S=Side?-1:1;
        const int Hip=Side?J::HipR:J::HipL,Knee=Hip+1,Ankle=Hip+2,Toe=Hip+3;
        const FVector Joint=Frame.Space[J::Pelvis].TransformPosition(J::Bind[Hip]-J::Bind[J::Pelvis]);
        const FStep& Foot=Feet[Side];
        const FQuat Sole=Twist(-S*(4.2f-2.1f*D+2.f*Seat));
        Frame.Chain(Hip,Knee,Ankle,Joint,Foot.Ankle,FVector(S*(.09+.14*Seat),1,0),Sole*Bend(Foot.Angle));
        Frame.Pivot(Toe,Ankle,Sole*Bend(FMath::Lerp(Foot.Angle,FMath::Max(Foot.Angle,0.f),Foot.Plant)));
        const int Collar=Side?J::CollarR:J::CollarL,Upper=Collar+1,Elbow=Collar+2,Wrist=Collar+3,Palm=Collar+4;
        const float Opposite=S*FMath::Cos(P+.03f+.94f*R)*D;
        const float Grip=Side?Carry:0.f;
        Frame.Pivot(Collar,J::Chest,Frame.Space[J::Chest].GetRotation()*Bend(-Opposite*4.f-9.f*Grip)*Bank(S*(-Grip*6.f+Opposite*2.6f)));
        const FVector Shoulder=Frame.Space[Collar].TransformPosition(J::Bind[Upper]-J::Bind[Collar]);
        // The trailing arm moves from the shoulder, the elbow leads on recovery.
        const float Swing=-Opposite*(20.f+17.f*R)-6.f*R+1.75f*Drift+Lift*(S>0?23.f:-27.f);
        const float Fold=12.f+R*72.f+(18.f*R-7.f)*Opposite+1.5f*Breath+21.f*Lift+13.f*Impact;
        const FQuat UpperRot=Twist(UpperTwist)*Bend(Swing-4.f)*Bank(-S*(1.5f+2.2f*R+12.f*Lift));
        const FQuat LowerRot=Twist(UpperTwist-S*(2.f+9.f*R))*Bend(Swing+Fold-7.f)*Bank(S*(1.f+8.f*R));
        const FVector Bent=Shoulder+UpperRot.RotateVector(J::Bind[Elbow]-J::Bind[Upper]);
        FVector Target=Bent+LowerRot.RotateVector(J::Bind[Wrist]-J::Bind[Elbow]);
        Target.X=S*FMath::Max(S*Target.X,26.5+3.4*D-6.*R);
        Target=FMath::Lerp(Target,FVector(S*(17.+2.*Brace),32.+2.*S,68.8+1.5*S+.31*Breath),double(Seat));
        Target=FMath::Lerp(Target,FVector(-26.+.36*Sway,30.3+.51*Drift,118.9+.57*(H-91.)+.4*Breath),double(Grip));
        const float Span=39.f+10.9f*Jet+23.f*Drop+4.2f*FMath::Sin(.94f*Clock+.71f*S)-6.f*Heave100;
        const FVector Glide(S*Span+Sway,Shoulder.Y-14.-15.*Jet+8.*S+Drop*14.,Shoulder.Z-49.+18.*Jet+24.*Drop+2.*Breath+Turn*11.*S);
        Target=FMath::Lerp(Target,Glide,double(Wings));
        const float ReadArm=Side?Thumb100:Read100;
        const double ThumbPress=2.7*Tap100;
        // The bench lowers the hips by 35 cm. Keep the handset at chest height as we sit.
        const double LapDrop=32.6*Seat;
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
            const int I=Tail+N;const float Z=float(J::Bind[I].Z);
            const float Weight=(92.f-Z)/42.f;
            FVector Point=FMath::Lerp(Frame.At(J::Pelvis),KN,double(Weight));
            Point.X=10.*S+.81*Sway*(1.-Weight)+S*D*Weight+.71*Flutter;
            Point.Y=FMath::Lerp(PelvisY+1.,Point.Y+2.,double(.61f+.18f*Weight))-.96*Flutter*Weight;
            Point.Z+=.95*Weight*D;
            // Fit the two edges separately. The knee lifts the front of the
            // coat; the rear edge trails around the thigh instead of riding up.
            const float FrontY=FMath::Max(17.f+Weight*float(KN.Y)*.86f,12.f-Weight*D);
            const float BackY=-20.f+Weight*(.79f*FMath::Min(float(KN.Y),0.f)-3.f*D-1.5f*Flutter);
            const float FrontZ=H+Z-92.f+Weight*FMath::Max(0.f,float(KN.Z)-H+42.f)*.82f;
            const float BackZ=H+Z-92.f+Weight*(2.4f*D+1.5f*Flutter);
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
    const FVector Bag=Frame.Space[J::Lumbar].TransformPosition(J::Bind[J::Satchel]-J::Bind[J::Lumbar]);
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
    Frame.Set(J::Silk,GripPoint+ShaftRot.RotateVector((J::Bind[J::Silk]-J::Bind[J::Handle])*Shaft),
        ShaftRot,FVector(Breadth,Breadth,Shaft));
    }
    for(int I=0;I<J::Count;++I)
    {
        const int Parent=J::Parent[I];
        FTransform& Local=Mesh->BoneSpaceTransforms[I];
        Local=Parent<0?Frame.Space[I]:Frame.Space[I].GetRelativeTransform(Frame.Space[Parent]);
        Local.NormalizeRotation();
    }
    Mesh->SetWorldLocationAndRotation(Bike.Active?Bike.OriginAt(Origin):Origin,Bike.Active?Bike.Attitude():FRotator(0.,Yaw-90.,0.));
    Mesh->RefreshBoneTransforms(nullptr);
    if(!Mesh->IsVisible())Mesh->SetVisibility(true);
    bWasVisible=true;
    return true;
}

