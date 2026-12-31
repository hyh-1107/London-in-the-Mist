// Evaluate the four tracks directly from UE animation assets. One normalized phase
// ties left and right contacts together even when the two clips differ in length.
#include "Gait183.h"
#include "Travel198.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AnimNodeBase.h"
#include "AnimationRuntime.h"
#include "Ground183.inl"
#include "Live198.inl"
#include "Resident199.h"
#include "Proportion199.inl"
#include "CityPose104.inl"

bool UTravel198::ShoePair107(TArrayView<const FTransform> Pose,bool Female,float* Out)const
{
    if(!bValid||Crossing>.001f||Pose.Num()!=123||!Out)return false;
    // Same weighted heel, sole and toe pins as the ground IK. Query after
    // RefreshStudy on the game thread, without a trace or copying the pose.
    const double L=Female?Floor183::Contact(Pose,55,Sole183::FL):Floor183::Contact(Pose,55,Sole183::ML);
    const double R=Female?Floor183::Contact(Pose,108,Sole183::FR):Floor183::Contact(Pose,108,Sole183::MR);
    Out[0]=float(L)-FitHeight[0]*(1.f-Air);
    Out[1]=float(R)-FitHeight[1]*(1.f-Air);
    return FMath::IsFinite(Out[0])&&FMath::IsFinite(Out[1]);
}

struct FTwoStepProxy183 final: FAnimInstanceProxy
{
    explicit FTwoStepProxy183(UAnimInstance* In) : FAnimInstanceProxy(In) {}
    UAnimSequence* Line[4]={};
    UAnimSequence* Film=nullptr;
    double Seconds=0;
    FTransitPose198 Snapshot;
    bool Finch=false;
    int32 Which=INDEX_NONE;
    float LGrip=0.f,RGrip=0.f;
    Floor183::FMap LastPose[2];
    float Moved=0,StepSeconds=0,Loading=0;
    FVector Pin[2]={FVector::ZeroVector,FVector::ZeroVector};
    float At=0.f,Walk=0.f,Run=0.f,Bike=0.f,Air=0.f;
    virtual void PreUpdate(UAnimInstance* In,float DT) override
    {
        FAnimInstanceProxy::PreUpdate(In,DT);
        const UStride183* Graph=CastChecked<UStride183>(In);
        for(int32 i=0;i<4;++i)Line[i]=Graph->Takes.IsValidIndex(i)?Graph->Takes[i].Get():nullptr;
        Loading=Graph->Loading;StepSeconds=Graph->ElapsedFrame;Moved=Graph->DistanceStep;
        Film=Graph->JourneySequence.Get();Seconds=Graph->SampleTime;
        Finch=Graph->bFemale;
        Snapshot=Graph->LivePose;
        Which=Graph->Resident199;
        LGrip=Graph->Grip199[0];RGrip=Graph->Grip199[1];
        for(int s=0;s<2;++s)Pin[s]=Graph->RootDelta[s];
        At=Graph->Phase;Walk=Graph->Walking;Run=Graph->Running;Bike=Graph->Riding;Air=Graph->Breath;
    }
    void Sample(UAnimSequence* Seq,FPoseContext& Out)
    {
        Out.ResetToRefPose();
        FAnimationPoseData PoseData(Out);
        FAnimExtractContext Context(double(At)*Seq->GetPlayLength(),false);
        Context.bLooping=true;
        Seq->GetAnimationPose(PoseData,Context);
    }
    void ReadTime(FPoseContext& Out,float Frame){
        Out.ResetToRefPose();
        FAnimationPoseData Data(Out);
        FAnimExtractContext Context(double(Frame)/60.,false);
        Context.bLooping=false;
        Film->GetAnimationPose(Data,Context);
    }
    bool FromControls(FPoseContext& Out){
        if(!Snapshot.bGround||Snapshot.bReset)for(auto& H:LastPose)H.Valid=false;
        Floor183::FTarget Targets[2];
        float Total=0.f;
        for(int k=0;k<Snapshot.Count;++k){
            const FSample198& Cue=Snapshot.Pieces[k];
            if(k==0){
                ReadTime(Out,Cue.Frame);
                if(Snapshot.bGround)Floor183::Accumulate(Out,Cue.Weight,Finch,Targets);
            }else{
                FPoseContext Next(Out);
                ReadTime(Next,Cue.Frame);
                if(Snapshot.bGround)Floor183::Accumulate(Next,Cue.Weight,Finch,Targets);
                const float T=Cue.Weight/(Total+Cue.Weight);
                for(auto I:Out.Pose.ForEachBoneIndex())Out.Pose[I].BlendWith(Next.Pose[I],T);
            }
            Total+=Cue.Weight;
        }
        Out.Pose.NormalizeRotations();
        if(Snapshot.bGround){
            Path198::Press(Out,Snapshot,Targets);
            Floor183::Project(Out,Finch,Targets,Pin,Run,Walk,At,Loading,LastPose,Moved,StepSeconds,Snapshot.Lateral);
        }
        Path198::Detail(Out,Snapshot,Finch);
        Body199::Project(Out,Which,Bike,Snapshot.Hold[0],Snapshot.Hold[1]);
        if(Snapshot.City.Active())City104::Project(Out,Snapshot.City);
        Out.Pose.NormalizeRotations();
        return true;
    }
    virtual bool Evaluate(FPoseContext& Out) override
    {
        if(Film&&Snapshot.Count>0)return FromControls(Out);
        if(Film){
            for(auto& H:LastPose)H.Valid=false;
            Out.ResetToRefPose();
            FAnimationPoseData PoseData(Out);
            FAnimExtractContext Context(Seconds,false);
            Context.bLooping=false;
            Film->GetAnimationPose(PoseData,Context);
            Body199::Project(Out,Which,Bike,LGrip,RGrip);
            Out.Pose.NormalizeRotations();
            return true;
        }
        for(const UAnimSequence* A:Line)if(!A){Out.ResetToRefPose();return true;}
        const float Amount[4]={FMath::Max(0.f,1.f-Walk-Run-Bike),Walk,Run,Bike};
        Floor183::FTarget Feet[2];
        const bool Solve=Bike<.001f && (StepSeconds>0.f||Walk+Run>.000001f||!Pin[0].IsNearlyZero()||!Pin[1].IsNearlyZero());
        if(!Solve)for(auto& Foot:LastPose)Foot.Valid=false;
        float Total=0;
        for(int i=0;i<4;++i)
        {
            const float Weight=Amount[i];
            if(Weight<.000001f)continue;
            if(Total<.000001f){Sample(Line[i],Out);if(Solve)Floor183::Accumulate(Out,Weight,Finch,Feet);}
            else
            {
                FPoseContext Other(Out);Sample(Line[i],Other);
                if(Solve)Floor183::Accumulate(Other,Weight,Finch,Feet);
                const float Ratio=Weight/(Total+Weight);
                for(auto Index:Out.Pose.ForEachBoneIndex())
                    Out.Pose[Index].BlendWith(Other.Pose[Index],Ratio);
            }
            Total+=Weight;
        }
        if(Solve)Floor183::Project(Out,Finch,Feet,Pin,Run,Walk,At,Loading,LastPose,Moved,StepSeconds);
        if(Amount[0]>.00001f&&FMath::Abs(Air)>.00001f)
        {
            const auto& Container=Out.Pose.GetBoneContainer();
            const FReferenceSkeleton& Ref=Container.GetReferenceSkeleton();
            auto Breath=[&](const FName Name,float Degrees,float Lift)
            {
                const int32 MeshIndex=Ref.FindBoneIndex(Name);
                if(MeshIndex==INDEX_NONE)return;
                auto I=Container.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIndex));
                if(!I.IsValid())return;
                const double Size=Amount[0]*Air;
                FTransform& Local=Out.Pose[I];
                Local.AddToTranslation(FVector(0,0,Size*Lift));
                Local.ConcatenateRotation(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Size*Degrees)));
                Local.NormalizeRotation();
            };
            Breath(TEXT("Thoracic"),.46f,.15f);
            Breath(TEXT("Chest"),.22f,.105f);
            Breath(TEXT("Cervical"),-.49f,-.09f);
            Breath(TEXT("Occipital"),-.18f,-.08f);
        }
        Body199::Project(Out,Which,Bike,Bike,Bike);
        Out.Pose.NormalizeRotations();
        return true;
    }
};
FAnimInstanceProxy* UStride183::CreateAnimInstanceProxy(){return new FTwoStepProxy183(this);}
void UStride183::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy){delete static_cast<FTwoStepProxy183*>(Proxy);}
