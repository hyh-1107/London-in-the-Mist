// Component-space ankle constraints for partial steps. This exact limb layout is
// private to 183. Drop out on an incompatible or a bone-reduced pose.
#include "Sole183.inl"
namespace Floor183 {
using FChain = TArray<FTransform,TInlineAllocator<123>>;
struct FTarget {
    FVector P=FVector::ZeroVector;
    double Lift=0;
};
bool FK(const FPoseContext& Source,FChain& Chain)
{
    const auto& P=Source.Pose;
    const FBoneContainer& Bones=P.GetBoneContainer();
    if(P.GetNumBones()!=123)return false;
    const FReferenceSkeleton& Refs=Bones.GetReferenceSkeleton();
    if(Refs.GetRawBoneNum()!=123||Refs.GetBoneName(55)!=FName(TEXT("AnkleL"))||Refs.GetBoneName(108)!=FName(TEXT("AnkleR")))return false;
    Chain.SetNumUninitialized(123);
    for(int32 j=0;j<123;++j){
        const int32 Parent=Refs.GetParentIndex(j);
        Chain[j]=P[FCompactPoseBoneIndex(j)];
        if(Parent>=0)Chain[j]=Chain[j]*Chain[Parent];
    }
    return true;
}
template<SIZE_T Count,typename BonesT>
double Contact(const BonesT& C,int A,const double (&Pins)[Count][16]){
    double Low=1.e6;
    double Coeff[16];
    for(int i=0;i<4;++i){
        const FVector Axis=C[A+i].InverseTransformVectorNoScale(FVector::UpVector);
        Coeff[4*i]=Axis.X;Coeff[4*i+1]=Axis.Y;Coeff[4*i+2]=Axis.Z;Coeff[4*i+3]=C[A+i].GetLocation().Z;
    }
    for(const auto& Candidate:Pins){
        double Height=0;
        for(int j=0;j<16;++j)Height+=Coeff[j]*Candidate[j];
        Low=FMath::Min(Low,Height);
    }
    return Low;
}
double Sole(const FChain& C,int s,bool bFinch){
    const int a=55+s*53;
    if(bFinch)return s?Contact(C,a,Sole183::FR):Contact(C,a,Sole183::FL);
    return s?Contact(C,a,Sole183::MR):Contact(C,a,Sole183::ML);
}
void Accumulate(const FPoseContext& In,float Weight,bool Finch,FTarget* Goals)
{
    FChain C;
    if(!FK(In,C))return;
    for(int S=0;S<2;++S){
        Goals[S].P+=C[55+S*53].GetLocation()*Weight;
        Goals[S].Lift+=FMath::Max(.012,Sole(C,S,Finch))*Weight;
    }
}
// Track the actual material points touching the ground across engine frames.
// Heel and forefoot need to exchange pressure without treating the boot as a box.
struct FMap {
    FTransform Feet[4];
    FVector Adjustment=FVector::ZeroVector;
    bool Valid=false;
};
template<SIZE_T N>
void Stabilize(FMap& Last,const FChain& C,int Ankle,const double (&Pins)[N][16],
               FVector& Position,float Distance,float Dt,float Lateral)
{
    FTransform B[4];
    const FVector Delta=Position-C[Ankle].GetLocation();
    for(int q=0;q<4;++q){B[q]=C[Ankle+q];B[q].AddToTranslation(Delta);}
    const bool bCanHold=Dt>0.f&&Last.Valid;
    FVector V=FVector::ZeroVector;
    if(bCanHold){
        auto Vertex=[](const FTransform* Bones,const double* Row){
            FVector Out=FVector::ZeroVector;
            for(int j=0;j<4;++j){
                const auto* P=Row+4*j;
                if(P[3]>0)Out+=Bones[j].TransformVectorNoScale(FVector(P[0],P[1],P[2]))+Bones[j].GetLocation()*P[3];
            }
            return Out;
        };
        double Weight=0.,Low=100.;
        FVector Error=FVector::ZeroVector;
        for(const auto& Row:Pins){
            const FVector Now=Vertex(B,Row);
            const FVector Old=Vertex(Last.Feet,Row);
            const double Gap=FMath::Max(Now.Z,Old.Z);
            Low=FMath::Min(Low,Gap);
            if(Gap>.51)continue;
            const double Share=1.-FMath::SmoothStep(.11,.51,Gap);
            Weight+=Share;Error+=(Old-Now-FVector(Lateral,Distance,0))*Share;
        }
        V=Last.Adjustment*FMath::Exp(-Dt*14.*FMath::SmoothStep(.12,1.8,Low));
        if(Weight>1.e-7){
            Error/=Weight;
            Error.Z=0;
            V=FMath::Lerp(V,Error,1.-FMath::SmoothStep(.23,.48,Low));
        }
        V=V.GetClampedToMaxSize(3.62);
    }
    Position+=V;Last.Adjustment=V;Last.Valid=Dt>0.f;
    for(int q=0;q<4;++q){
        Last.Feet[q]=B[q];Last.Feet[q].AddToTranslation(V);
    }
}

void Project(FPoseContext& Output,bool Finch,FTarget* Goals,const FVector* Shift,float Running,float Walking,float Phase,float Loading,FMap* Previous,float Distance,float Dt,float Lateral=0.f)
{
    FChain C;
    if(!FK(Output,C))return;
    // Suppress simultaneous floating due to overlapping release arcs while braking.
    // Flight is retained once the jog is established.
    double Height[2];
    for(int S=0;S<2;++S)
        Height[S]=Goals[S].Lift+Shift[S].Z*(1.-FMath::SmoothStep(0.,4.6,Goals[S].Lift));
    // Carry weight on the rear foot until the new heel finishes its recovery.
    // At speed this constraint fades into the original airborne section.
    const double Carry=FMath::SmoothStep(.25,.78,double(Walking))*(1.-FMath::SmoothStep(.16,.59,double(Running)));
    for(int S=0;S<2;++S)
    {
        const double H=FMath::Fmod(double(Phase)+S*.5,1.);
        const double Rear=FMath::SmoothStep(.258,.405,H)*(1.-FMath::SmoothStep(.488,.528,H));
        Height[S]=FMath::Lerp(Height[S],FMath::Min(.023,Height[S]),Rear*Carry);
    }
    const double Reference=FMath::Min(Height[0]-Shift[0].Z,Height[1]-Shift[1].Z);
    const double ExcessLift=FMath::Max(0.,Reference-.023)*(1.-FMath::SmoothStep(.08,.68,double(Running)));
    // The targets stay in component space as weight transfers onto the lead leg.
    if(Loading>0.f){
        const FVector Sit(0.,-1.41*Loading,-1.37*Loading);
        for(int j=1;j<C.Num();++j)C[j].AddToTranslation(Sit);
    }
    double Drop=0;
    for(int S=0;S<2;++S) {
        const int H=47+53*S,K=H+4,A=H+8;
        FVector& P=Goals[S].P;
        P.X+=Shift[S].X;P.Y+=Shift[S].Y;
        P.Z=C[A].GetLocation().Z+Height[S]-ExcessLift-Sole(C,S,Finch);
        const FVector Upper=C[K].GetLocation()-C[H].GetLocation();
        const FVector Lower=C[A].GetLocation()-C[K].GetLocation();
        const double Length=Upper.Length()+Lower.Length()-.09;
        const FVector D=C[H].GetLocation()-P;
        const double Excess=D.Z-FMath::Sqrt(FMath::Max(1.,Length*Length-D.SizeSquared2D()));
        // Narrow smooth maximum avoids a visible change of slope at full extension.
        const double Kink=FMath::Clamp(.83-FMath::Abs(Drop-Excess),0.,.83);
        Drop=FMath::Max(Excess,Drop)+Kink*Kink/(4.*.83);
    }
    if(Drop>0.)for(int j=1;j<C.Num();++j)C[j].AddToTranslation(FVector(0,0,-Drop));
    for(int S=0;S<2;++S)
    {
        const int H=47+53*S,K=H+4,A=H+8;
        // Lock only inside the current leg's reach. A last millimetre at toe-off
        // must not cause the spine and head to snap downwards.
        {
            FVector& P=Goals[S].P;
            const FVector Base=P;
            if(Finch){
                if(S)Stabilize(Previous[S],C,A,Sole183::FR,P,Distance,Dt,Lateral);
                else Stabilize(Previous[S],C,A,Sole183::FL,P,Distance,Dt,Lateral);
            }else{
                if(S)Stabilize(Previous[S],C,A,Sole183::MR,P,Distance,Dt,Lateral);
                else Stabilize(Previous[S],C,A,Sole183::ML,P,Distance,Dt,Lateral);
            }
    
            const FVector Root=C[H].GetLocation();
            const double Span=(C[K].GetLocation()-Root).Length()+(C[A].GetLocation()-C[K].GetLocation()).Length()-.09;
            const double Radius=FMath::Max((Root-Base).Size2D(),FMath::Sqrt(FMath::Max(0.,Span*Span-FMath::Square(Root.Z-P.Z))));
            FVector Flat=P-Root;Flat.Z=0.;
            if(Flat.SizeSquared()>Radius*Radius){
                const FVector Back=Flat.GetClampedToMaxSize(Radius)-Flat;
                P+=Back;Previous[S].Adjustment+=Back;
                for(auto& T:Previous[S].Feet)T.AddToTranslation(Back);
            }
        }
        const FVector P=C[H].GetLocation(),Q=C[K].GetLocation(),R=C[A].GetLocation(),End=Goals[S].P;
        const double L1=(Q-P).Length(),L2=(R-Q).Length(),Len=FMath::Max(.1,(End-P).Length());
        const FVector Along=(End-P)/Len;
        const double KneeLine=(L1*L1-L2*L2+Len*Len)/(2.*Len);
        const FVector Old=(R-P).GetSafeNormal();
        FVector Bend=FVector::VectorPlaneProject(Q-P,Old).GetSafeNormal();
        Bend=FVector::VectorPlaneProject(Bend,Along).GetSafeNormal();
        if(Bend.IsNearlyZero())Bend=FVector::VectorPlaneProject(FVector::RightVector,Along).GetSafeNormal();
        const FVector Target=P+Along*KneeLine+Bend*FMath::Sqrt(FMath::Max(0.,L1*L1-KneeLine*KneeLine));
        const FQuat Upper=FQuat::FindBetweenVectors(Q-P,Target-P).GetNormalized();
        const FQuat Lower=FQuat::FindBetweenVectors(R-Q,End-Target).GetNormalized();
        const FQuat Cap=FQuat::Slerp(Upper,Lower,.545).GetNormalized();
        for(int j=H;j<K;++j){
            C[j].SetLocation(P+Upper.RotateVector(C[j].GetLocation()-P));
            C[j].SetRotation((Upper*C[j].GetRotation()).GetNormalized());
        }
        for(int j=K;j<A;++j){
            const FQuat Offset=j==K+1?Cap:Lower;
            C[j].SetLocation(Target+Offset.RotateVector(C[j].GetLocation()-Q));
            C[j].SetRotation((Offset*C[j].GetRotation()).GetNormalized());
        }
        for(int j=A;j<A+4;++j) C[j].AddToTranslation(End-R);
    }
    const auto& Refs=Output.Pose.GetBoneContainer().GetReferenceSkeleton();
    for(int j=1;j<C.Num();++j)
        Output.Pose[FCompactPoseBoneIndex(j)]=C[j].GetRelativeTransform(C[Refs.GetParentIndex(j)]);
}
}
