// Component-space corrections on the 123-joint 183 rig. The garment follows
// the chest/arm chain; knees, elbows and deltoids get their own orientation.
namespace Path198
{
using FChain=Floor183::FChain;
void Displace(FTransform& L,const FVector& A,const FQuat& R,const FVector& B){
    L.SetLocation(B+R.RotateVector(L.GetLocation()-A));
    L.SetRotation((R*L.GetRotation()).GetNormalized());
}
void Spin(FChain& B,int First,int Last,const FVector& Pivot,const FQuat& Q){
    for(int k=First;k<=Last;++k)Displace(B[k],Pivot,Q,Pivot);
}
void Write(FPoseContext& Out,const FChain& B){
    const FReferenceSkeleton& Refs=Out.Pose.GetBoneContainer().GetReferenceSkeleton();
    for(int k=1;k<B.Num();++k)
        Out.Pose[FCompactPoseBoneIndex(k)]=B[k].GetRelativeTransform(B[Refs.GetParentIndex(k)]);
}
// Give a fully extended arm the last centimetres of clavicle reach. A straight
// elbow may not flip poles as the fork reverses across the centre.
void Pin(FChain& B,int H,int E,int W,int Last,const FVector& End,const FQuat& RotateHand,bool bArm){
    FVector A=B[H].GetLocation(),M=B[E].GetLocation(),C=B[W].GetLocation();
    const double Upper=(M-A).Length(),Lower=(C-M).Length();
    if(Upper<.1||Lower<.1)return;
    const double Max=Upper+Lower-.012;
    const FVector Axis=(End-A).GetSafeNormal();
    double Reach=(End-A).Length();
    if(bArm&&Reach>Max){
        const FVector Extra=Axis*FMath::Min(Reach-Max,4.5);
        B[H-2].AddToTranslation(Extra*.33);B[H-1].AddToTranslation(Extra*.74);
        A+=Extra;M+=Extra;C+=Extra;
        for(int j=H;j<=Last;++j)B[j].AddToTranslation(Extra);
        Reach=(End-A).Length();
    }
    const double Length=FMath::Clamp(Reach,FMath::Abs(Upper-Lower)+.1,Max);
    const double Near=(Upper*Upper-Lower*Lower+Length*Length)*.5/Length;
    FVector Bend=FVector::VectorPlaneProject(M-A,(C-A).GetSafeNormal()).GetSafeNormal();
    Bend=FVector::VectorPlaneProject(Bend,Axis).GetSafeNormal();
    if(Bend.IsNearlyZero())Bend=FVector::VectorPlaneProject(bArm?-FVector::RightVector:FVector::RightVector,Axis).GetSafeNormal();
    const FVector Mid=A+Near*Axis+FMath::Sqrt(FMath::Max(0.,Upper*Upper-Near*Near))*Bend;
    const FVector Tip=A+Axis*Length;
    const FQuat R1=FQuat::FindBetweenVectors(M-A,Mid-A).GetNormalized();
    const FQuat R2=FQuat::FindBetweenVectors(C-M,Tip-Mid).GetNormalized();
    const FQuat Join=FQuat::Slerp(R1,R2,.56).GetNormalized();
    Spin(B,H,E-1,A,R1);
    for(int i=E;i<W;++i)Displace(B[i],M,i==E+1?Join:R2,Mid);
    for(int i=W;i<=Last;++i)Displace(B[i],C,RotateHand,Tip);
}
void Press(FPoseContext& Out,const FTransitPose198& Live,Floor183::FTarget* Goals)
{
    FChain B;
    if(!Floor183::FK(Out,B))return;
    const double Steer=FMath::DegreesToRadians(double(Live.StepTurn));
    for(int s=0;s<2;++s){
        const int H=47+53*s,A=H+8;
        const int FootEnd=A+3;
        const FQuat Turn(FVector::UpVector,Steer);
        const FVector Pivot=B[H].GetLocation();
        Goals[s].P=Pivot+Turn.RotateVector(Goals[s].P-Pivot);
        Spin(B,H,FootEnd,Pivot,Turn);
        const double Amount=1.-FMath::SmoothStep(.52,7.,Goals[s].Lift);
        const FQuat Sole=FQuat::Slerp(FQuat::Identity,Live.FloorTilt[s],Amount);
        const FVector Contact=B[A].GetLocation();
        Spin(B,A,FootEnd,Contact,Sole);
    }
    Write(Out,B);
}
void Detail(FPoseContext& Out,const FTransitPose198& Live,bool Woman){
    FChain B;if(!Floor183::FK(Out,B))return;
    // Leave room between a straight rail and scarf, camera or hood while
    // stepping across. Pivot above the pelvis so planted feet stay untouched.
    const FQuat Straighten(FVector::ForwardVector,double(Live.EaseBack));
    if(Live.EaseBack>.00001f){
        const FVector Lumbar=B[2].GetLocation();
        Spin(B,3,16,Lumbar,Straighten);
        for(int i=0;i<2;++i){
            const int X=i*53;
            Spin(B,17+X,46+X,Lumbar,Straighten);
            Spin(B,59+X,65+X,Lumbar,Straighten);
        }
    }
    const double Twist=-.28*Live.Roll+.16*Live.Steering+.125*Live.StepTurn;
    const FQuat Shoulders=FQuat(FVector::UpVector,FMath::DegreesToRadians(Twist))*
        FQuat(FVector::ForwardVector,FMath::DegreesToRadians(.44*Live.Breath-.64*Live.Lean-.19*Live.Incline));
    const FVector Back=B[6].GetLocation();
    const FVector Move=FVector(0.,.067*Live.Breath,.17*Live.Breath-.44*Live.Pressure);
    for(int i=6;i<=15;++i)Displace(B[i],Back,Shoulders,Back+Move);
    for(int s=0;s<2;++s){
        const int X=s*53;
        for(int i=X+17;i<X+47;++i)Displace(B[i],Back,Shoulders,Back+Move);
        for(int i=X+59;i<=X+65;++i)Displace(B[i],Back,Shoulders,Back+Move);
    }
    const FVector Neck=B[9].GetLocation();
    const FQuat Head=FQuat(FVector::UpVector,FMath::DegreesToRadians(.57*Live.Look-.27*Twist))*
        FQuat(FVector::ForwardVector,FMath::DegreesToRadians(.345*Live.Glance-.24*Live.Breath));
    Spin(B,9,15,Neck,Head);Spin(B,59,65,Neck,Head);Spin(B,112,118,Neck,Head);
    const FVector Change(Live.DrapeX,Live.DrapeY,Live.DrapeZ);
    B[16].AddToTranslation(Change*.56);
    for(int s=0;s<2;++s){
        const int X=s*53;
        for(int i=0;i<4;++i){
            const double F=i==1||i==3?1.-.91*Live.Handle:.87;
            B[X+66+i].AddToTranslation(F*Change);
        }
        if(Live.Kit.bExternal&&FMath::Abs(Live.ShiftZ)>.001&&Live.Pedal<.9999f){
            // Preserve the original supporting shoe while the hip crosses the top tube.
            const int A=X+55;
            const FVector Plant=B[A].GetLocation();
            const double Weight=(1.-FMath::SmoothStep(11.,42.,Plant.Z))*(1.-Live.Pedal);
            const double Below=FMath::Max(0.,8.55-(Plant.Z+Live.ShiftZ));
            const double Delta=Live.ShiftZ>0.?-Live.ShiftZ*Weight:FMath::Max(-Live.ShiftZ*Weight,Below*(1.-Live.Pedal));
            if(FMath::Abs(Delta)>.0001)
                Pin(B,A-8,A-4,A,A+3,Plant+FVector(0.,0.,Delta),FQuat::Identity,false);
        }
        if(Live.Lift>.0001f&&Live.bGround){
            const int A=X+55;
            const FVector T=B[A].GetLocation()+FVector(0.,s?-2.:2.,s?7.:4.)*Live.Lift;
            Pin(B,A-8,A-4,A,A+3,T,FQuat(FVector::ForwardVector,-.113*Live.Lift),false);
        }
    }
    if(FMath::Max(Live.Hold[0],Live.Hold[1])>.00001f){
        const FQuat Roll(FVector::RightVector,FMath::DegreesToRadians(double(Live.Bank)));
        const FQuat Turn(FVector::UpVector,FMath::DegreesToRadians(double(Live.Steering)));
        const FVector Pivot(0.,40.53,87.);
        for(int i=0;i<2;++i){
            const int X=i*53;
            const double Hold=Live.Hold[i];
            if(Hold<.00001)continue;
            const double S=i?-1.:1.;
            const FVector Wrist=Woman?FVector(S*22.281,29.238,112.335):FVector(S*21.69,27.746,113.39);
            FQuat Rail=FQuat::Identity;
            const FVector Anchor=Live.Kit.bExternal?Live.Kit.Wrist(S,Turn,Wrist,Rail):Pivot+Turn.RotateVector(Wrist-Pivot);
            const FQuat Ref=Roll*Turn*Rail*Roll.Inverse()*Straighten.Inverse()*Shoulders.Inverse();
            const FQuat HandTwist=FQuat::Slerp(FQuat::Identity,Ref,Hold).GetNormalized();
            const FVector Target=Live.Offset+Roll.RotateVector(Anchor);
            Pin(B,20+X,24+X,29+X,46+X,FMath::Lerp(B[29+X].GetLocation(),Target,Hold),HandTwist,true);
            if(Live.Pedal>.00001f){
                const FVector Crank=Live.Kit.bExternal?Live.Kit.Pin(S,Live.Crank):FVector(14.2228*S,4.825+S*16.6*FMath::Sin(Live.Crank),30.5+S*16.6*FMath::Cos(Live.Crank));
                const FVector Sole=Woman?FVector(0.,12.46,-10.29):FVector(0.,13.34,-10.74);
                const FVector Contact=Live.Offset+Roll.RotateVector(Crank);
                const FVector Line=B[55+X].TransformVectorNoScale(Sole);
                FQuat Toe=FQuat::Identity;
                if(Live.Kit.bExternal){
                    // The high-wheeler's crank is farther away. Tip the toe about
                    // the pedal before solving the knee, without stretching bones.
                    const FVector Hip=B[47+X].GetLocation(),Knee=B[51+X].GetLocation();
                    const double Len=(Knee-Hip).Size()+(B[55+X].GetLocation()-Knee).Size()-.17;
                    if((Contact-Line-Hip).Size()>Len){
                        double Lo=0.,Hi=.67;
                        for(int n=0;n<10;++n){
                            const double Test=.5*(Lo+Hi);
                            const FQuat Tilt(FVector::ForwardVector,-Test);
                            if((Contact-Tilt.RotateVector(Line)-Hip).Size()>Len)Lo=Test;else Hi=Test;
                        }
                        Toe=FQuat(FVector::ForwardVector,-Hi*Live.Pedal);
                    }
                }
                const FVector Foot=Contact-Toe.RotateVector(Line);
                const FVector Ank=FMath::Lerp(B[55+X].GetLocation(),Foot,Live.Pedal);
                Pin(B,47+X,51+X,55+X,58+X,Ank,Toe,false);
            }
        }
    }
    Write(Out,B);
}
}
