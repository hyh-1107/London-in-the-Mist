// Extra poses share the same 123 bones, sleeves, faces and first-person body as the gait.
// Keep this pass after shape correction. No UObject access from the anim thread.
namespace City104
{
using FBody=Floor183::FChain;
static FQuat Pitch(double a){return FQuat(FVector::ForwardVector,a);}
static FQuat Bank(double a){return FQuat(FVector::RightVector,a);}
static FQuat Turn(double a){return FQuat(FVector::UpVector,a);}
static void Spine(FBody& B,int First,FVector V,FQuat Q,bool Arms)
{
    for(int j=First;j<=16;j++) Path198::Spin(B,j,j,V,Q);
    for(int X:{0,53}){
        if(Arms)Path198::Spin(B,17+X,46+X,V,Q);
        Path198::Spin(B,59+X,65+X,V,Q);
    }
}
// A soft pole defines an anatomical knee or elbow as the joint approaches extension.
// End rotation is independent of the two long bones, preserving shoes on the pavement.
static void Reach(FBody& B,int S,bool Arm,FVector Aim,FVector Pole,double W,FQuat TurnEnd)
{
    if(W<.00001)return;
    const int H=(Arm?20:47)+53*S,E=H+4,K=E+(Arm?5:4),End=K+(Arm?17:3);
    const FVector A=B[H].GetLocation(),M=B[E].GetLocation(),C=B[K].GetLocation();
    const double U=(M-A).Size(),V=(C-M).Size();
    FVector L=FMath::Lerp(C,Aim,W)-A;
    if(U<1.||V<1.||L.IsNearlyZero())return;
    const double D=FMath::Clamp(L.Size(),FMath::Abs(U-V)+.2,U+V-.07);
    const FVector Ax=L.GetSafeNormal();
    const FVector Old=FVector::VectorPlaneProject(M-A,(C-A).GetSafeNormal()).GetSafeNormal();
    const FVector NewPole=FVector::VectorPlaneProject(Pole,Ax).GetSafeNormal();
    FVector Side=FVector::VectorPlaneProject(Old*(1.-W)+W*NewPole,Ax).GetSafeNormal();
    if(Side.IsNearlyZero())Side=NewPole;
    if(Side.IsNearlyZero())Side=FVector::CrossProduct(Ax,FVector::ForwardVector).GetSafeNormal();
    const double Along=(U*U+D*D-V*V)/(D*2.);
    const FVector Joint=A+Along*Ax+Side*FMath::Sqrt(FMath::Max(0.,U*U-Along*Along));
    const FVector Tip=A+D*Ax;
    const FQuat R=FQuat::FindBetweenVectors(M-A,Joint-A).GetNormalized();
    const FQuat T=FQuat::FindBetweenVectors(C-M,Tip-Joint).GetNormalized();
    const FQuat Join=FQuat::Slerp(R,T,.53).GetNormalized();
    Path198::Spin(B,H,E-1,A,R);
    for(int k=E;k<K;k++)Path198::Displace(B[k],M,k==E+1?Join:T,Joint);
    const auto Hand=FQuat::Slerp(FQuat::Identity,TurnEnd,W).GetNormalized();
    for(int k=K;k<=End;k++)Path198::Displace(B[k],C,Hand,Tip);
}
// Solve a gliding arm as two directions, not a wrist target of fixed length.
// A fixed target folded taller characters and the independent wrist turn broke
// the line of the forearm. Both links and the hand now keep their rest lengths.
static void Glide105(FBody& B,int Side,double Weight,double Travel,double Drop,double Climb,double T)
{
    const int H=20+Side*53,E=H+4,W=E+5;
    const double X=Side?-1.:1.;
    const double Wind=.032*FMath::Sin(1.68*T+X*.9);
    const double Lift=FMath::Clamp(Climb,-1.,1.);
    const double Spread=FMath::Clamp(.41+.32*Travel+.47*Drop+.09*Lift+Wind,.26,.98);
    const double Sweep=.19+.34*Travel-.07*Drop-.035*X*FMath::Sin(1.31*T);
    const FVector Arm(X*Spread,-Sweep,-.90+.40*Travel+.72*Drop+.075*Lift);
    const FVector Fore(X*(Spread-.074),-Sweep+.36+.09*Drop,-.95+.34*Travel+.87*Drop+.05*Lift);
    const FVector S0=B[H].GetLocation(),El=B[E].GetLocation(),Hand=B[W].GetLocation();
    const FVector U=El-S0,V=Hand-El;
    if(U.SizeSquared()<1.||V.SizeSquared()<1.)return;
    const FQuat Upper=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(U.GetSafeNormal(),Arm.GetSafeNormal()),Weight).GetNormalized();
    const FQuat Lower=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(V.GetSafeNormal(),Fore.GetSafeNormal()),Weight).GetNormalized();
    const FVector NewEl=S0+Upper.RotateVector(U);
    const FQuat Joint=FQuat::Slerp(Upper,Lower,.50).GetNormalized();
    Path198::Spin(B,H,E-1,S0,Upper);
    for(int k=E;k<=W+17;k++)
        Path198::Displace(B[k],El,k==E+1?Joint:Lower,NewEl);
}
static void Project(FPoseContext& Out,const FCityCue104& C)
{
    FBody B;if(!Floor183::FK(Out,B))return;
    const auto At=[&](int j){return B[j].GetLocation();};
    const double Float=C.Flight,Fall=(1.-Float)*C.Fall,Air=Float+Fall,Drive=Float*C.AirSpeed;
    const double Sit=C.Seat*(1.-Air),Read=C.Phone*(1.-Air),Rain=C.Canopy*(1.-Air)*(1.-Sit);
    const double T=C.Phase,Breath=FMath::Sin(2.21*T),Jump=C.Jump*(1.-Air);
    const double Rise=At(1).Z;
    const double H=FMath::Clamp((Rise-90.)*.43,-7.,5.);
    const double G=FMath::SmoothStep(.02,.38,4.*Sit*(1.-Sit));
    FVector Shift=FVector(0.,-2.*Sit+4.*G,(54.4-Rise)*Sit+1.1*Breath*Float);
    for(int J=1;J<B.Num();++J)B[J].AddToTranslation(Shift);
    const double Slope=-.45*Drive-.058*Float-.09*Fall-.116*Sit-.19*G-.071*Read-.086*Jump;
    Spine(B,2,At(1),Pitch(Slope)*Bank(.029*Float*FMath::Sin(T*1.3)),true);
    Spine(B,9,At(9),Pitch(-Slope*.72-.324*Read-.066*Sit)*Turn(.042*Sit*FMath::Sin(.84*T)),false);
    for(int s=0;s<2;++s){
        const double X=s?-1.:1.;
        const int i=53*s;
        const auto Hand=[&](FVector Spot,FVector Pole,double Amount,FQuat Q){Reach(B,s,true,Spot,Pole,Amount,Q);};
        if(C.CompactRun>.0001f){
            // Preserve the arc of the elbow, hand, sleeve and fingers as one chain.
            // Catch only the forward half. A hand holding an umbrella stays on its handle.
            const FVector Shoulder=At(20+i);
            const double Advance=At(29+i).Y-Shoulder.Y;
            const double Pull=C.CompactRun*(s?1.-Rain:1.)*FMath::SmoothStep(1.,34.,Advance);
            if(Pull>0.)Path198::Spin(B,20+i,46+i,Shoulder,Pitch(-.081*Pull));
        }
        if(Sit>.0001){
            const FVector Ankle(11.*X,38.8+X*4.6+H,9.2);
            Reach(B,s,false,Ankle,FVector(.124*X,1.,.73),Sit,Turn(-X*.12));
            const FVector Knee=At(51+i);
            Hand(Knee+FVector(5.8*X,-4.,12.7),FVector(X*.56,-.95,-.92),Sit,Pitch(.98)*Turn(.25*X));
            // Keep the shirt hem close to the crease rather than stretching through the leg.
            for(int k=66;k<=69;++k)B[k+i].AddToTranslation(FVector(.5*X,3.6,4.2)*Sit);
        }
        if(Air+Jump>.0001){
            const double Weight=FMath::Min(1.,Air+Jump);
            if(Jump>.0001){
                const FVector Wing(X*41.,-7.+X*Jump*9.,-27.+4.*Jump);
                Hand(At(20+i)+Wing,FVector(.14*X,-1.,-.51),Jump,Pitch(.48*X)*Bank(-.7*X));
            }
            if(Air>.0001)Glide105(B,s,Air,Drive,Fall,C.Rise,T);
            const FVector Hip=At(47+i);
            Reach(B,s,false,Hip+FVector(5.6*X,-11.-28.*Drive+X*(7.+4.*Jump),-71.+8.*X-3.5*Drive),
                FVector(.08*X,.95,-.13),Weight,Pitch(-.33-.27*Drive));
        }
        if(C.Stunt==3&&C.Trick>0.)Hand(At(20+i)+FVector(X*49.,3.,15.),FVector(.29*X,-1.,-.62),C.Trick,Pitch(.47)*Bank(-.94*X));
        if(s&&Rain>.0001){
            const FVector Grip(-25.,29.3,At(6).Z-10.+.24*Breath);
            Hand(Grip,FVector(-.65,-.62,-.98),Rain,Pitch(1.62)*Turn(.36));
        }
        if(Read>.0001&&(!s||Rain<.99)){
            const double Tap=s?C.Tap:0.;
            const double Z=At(6).Z-13.+.32*Breath+3.2*Tap;
            const FVector Spot=s?FVector(-6.4+Tap,32.+2.*Sit,Z):FVector(9.1,35.3+Sit,Z);
            Hand(Spot,FVector(.64*X,-.7,-1.),Read*(s?1.-Rain:1.),Pitch(1.76)*Turn(.65*X));
        }
    }
    Path198::Write(Out,B);
}
}
