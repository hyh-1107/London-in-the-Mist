// Apply in component space after ground and bicycle contacts. This layer changes
// joint centres and intervals, never the size of a person, the bicycle or the head as a unit.
namespace Body199
{
using FChain199 = Floor183::FChain;
// The elbow has one free rotation around the shoulder-to-wrist line. As the
// inside hand reaches across a jacket, move the bend plane around the cloth.
// This does not change wrist/finger transforms or either segment length.
inline void OpenReach199(FChain199& B,int Side,double Grip)
{
    if(Grip<=0.)return;
    const int X=53*Side;
    const double D=Side?-1.:1.;
    const FTransform& Waist=B[4];
    const FVector Outward=Waist.GetRotation().GetAxisX()*D;
    const FVector Forward=Waist.GetRotation().GetAxisY();
    const FVector Up=Waist.GetRotation().GetAxisZ();
    const FVector Shoulder=B[20+X].GetLocation();
    const FVector Elbow=B[24+X].GetLocation();
    const FVector Wrist=B[29+X].GetLocation();
    const FVector Relative=Wrist-Waist.GetLocation();
    const double WX=FVector::DotProduct(Relative,Outward);
    const double WY=FVector::DotProduct(Relative,Forward);
    if(WX>=27.||WY>=37.||WY<=-9.)return;
    const double EY=FVector::DotProduct(Elbow-Waist.GetLocation(),Forward);
    const FVector Axis=(Wrist-Shoulder).GetSafeNormal();
    if(Axis.IsNearlyZero())return;
    const FVector Pivot=Shoulder+Axis*FVector::DotProduct(Elbow-Shoulder,Axis);
    const FVector Radial=Elbow-Pivot;
    const double Radius=Radial.Size();
    if(Radius<=2.3)return;
    const FVector Unit=Radial/Radius;
    const FVector Aim=.93*Outward+1.07*Forward-.946*Up;
    const double Phi=-D*FMath::Atan2(FVector::DotProduct(Axis,FVector::CrossProduct(Unit,Aim)),FVector::DotProduct(Unit,Aim));
    if(Phi<=0.||Phi>=3.03)return;
    // Couple the first reach to the room in front of the waist. Zero the
    // adjustment on a free swing, a near-straight elbow or a reversed pole.
    const double Hold=FMath::SmoothStep(0.,.934,Grip);
    const double Across=1.-FMath::SmoothStep(.55,27.,WX);
    const double Gate=Hold*Across/FMath::Max(1.e-6,Hold+Across-Hold*Across);
    const double Amount=Gate*(1.-FMath::SmoothStep(21.,37.,WY))*FMath::SmoothStep(-9.,9.,WY)*
        (1.-FMath::SmoothStep(9.,23.,EY))*FMath::SmoothStep(2.3,8.,Radius);
    const double Angle=Amount*(1.-FMath::SmoothStep(2.46,3.03,Phi))*FMath::Min(Phi,1.47);
    if(Angle<1.e-8)return;
    const FVector Mid=Pivot+FQuat(Axis,-D*Angle).RotateVector(Radial);
    const FQuat Upper=FQuat::FindBetweenVectors(Elbow-Shoulder,Mid-Shoulder).GetNormalized();
    const FQuat Fore=FQuat::FindBetweenVectors(Wrist-Elbow,Wrist-Mid).GetNormalized();
    const FQuat Join=FQuat::Slerp(Upper,Fore,.56).GetNormalized();
    Path198::Spin(B,20+X,23+X,Shoulder,Upper);
    // Ease the last two twist bones back toward the fixed palm while keeping
    // all their joint centres on the forearm axis.
    for(int j=24;j<=28;++j){
        auto& Link=B[j+X];
        const FQuat Swing=j==25?Join:Fore;
        const FQuat Spin=j<27?Swing:FQuat::Slerp(FQuat::Identity,Swing,j==27?.86:.58).GetNormalized();
        Link.SetLocation(Mid+Swing.RotateVector(Link.GetLocation()-Elbow));
        Link.SetRotation((Spin*Link.GetRotation()).GetNormalized());
    }
}
inline void Landmarks(FChain199& B,const FCut& P,double Ride,double LGrip,double RGrip)
{
    const auto Pos=[&B](int i){return B[i].GetLocation();};
    const auto Move=[&B](int i,const FVector& V){B[i].AddToTranslation(V);};
    const double Sit=FMath::SmoothStep(.025,.952,Ride);
    const FVector Seat=FVector::UpVector*(P.Leg*(1.-Sit));
    const FVector Back=(Pos(7)-Pos(1)).GetSafeNormal()*P.Back;
    const FVector Neck=(Pos(11)-Pos(9)).GetSafeNormal()*P.Neck;
    const FVector Upper=Seat+Back;
    const FVector Cranium=Upper+Neck;
    const FVector Across=(Pos(20)-Pos(73)).GetSafeNormal();
    const FVector Hips=(Pos(47)-Pos(100)).GetSafeNormal();
    constexpr double Arc[8]={0.,0.,.13,.308,.514,.672,.852,1.};
    for(int i=1;i<=7;++i)Move(i,Seat+Back*Arc[i]);
    Move(8,Upper);
    Move(9,Upper);
    Move(10,Upper+.5*Neck);
    for(int i=11;i<=15;++i)Move(i,Cranium);
    Move(16,Seat+.53*Back);
    for(int s=0;s<2;++s){
        const double Sign=s?-1.:1.;
        const int X=53*s;
        for(int j=59;j<=65;++j)Move(X+j,Cranium);
        const FVector Shoulder=Sign*Across*P.Shoulder+FVector::UpVector*P.Slope;
        const FVector ArmA=(Pos(X+24)-Pos(X+20)).GetSafeNormal()*(.532*P.Reach);
        const FVector ArmB=(Pos(X+29)-Pos(X+24)).GetSafeNormal()*(.468*P.Reach);
        const FVector Cap=Upper+Shoulder;
        const double Grip=FMath::SmoothStep(.002,.985,FMath::Max(s?RGrip:LGrip,Sit));
        const FVector Rest=Sign*P.WristEase*Across;
        const FVector Palm=(Cap+ArmA+ArmB+Rest)*(1.-Grip);
        const FVector Hinge=FMath::Lerp(Cap+ArmA+.57*Rest,.48*Cap,Grip);
        Move(X+17,Upper+Shoulder*.284);
        Move(X+18,Upper+Shoulder*.729);
        Move(X+19,Upper+Shoulder*.946);
        constexpr double ArmLerp[4]={0.,.102,.308,.595};
        constexpr double ForeLerp[5]={0.,.019,.261,.591,.88};
        for(int j=0;j<4;++j)Move(X+20+j,FMath::Lerp(Cap,Hinge,ArmLerp[j]));
        for(int j=0;j<5;++j)Move(X+24+j,FMath::Lerp(Hinge,Palm,ForeLerp[j]));
        // Finger, palm and wrist receive one rigid translation. Held handlebars get zero.
        for(int j=29;j<=46;++j)Move(X+j,Palm);
        OpenReach199(B,s,FMath::Max(Sit,s?RGrip:LGrip));
        const FVector Widen=Sign*Hips*P.Hip;
        const FVector Hip=Seat+Widen*(1.-.75*Sit);
        constexpr double LegLerp[8]={1.,.957,.87,.733,.493,.477,.344,.126};
        for(int j=0;j<8;++j)Move(X+47+j,Hip*LegLerp[j]);
        // 55..58, their rotations and the root stay untouched even at a stair or a moving pedal.
        Move(X+66,Seat+Widen*.49+.102*Back);
        for(int j=67;j<=69;++j)Move(X+j,Seat+Widen*.46);
    }
}
inline void Project(FPoseContext& Out,int Which,double Seat,double L,double R)
{
    if(Which<0||Which>=int(UE_ARRAY_COUNT(People)))return;
    FChain199 B;
    if(!Floor183::FK(Out,B))return;
    Landmarks(B,People[Which],Seat,L,R);
    Path198::Write(Out,B);
}
}
