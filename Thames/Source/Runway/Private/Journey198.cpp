#include "Journey198.h"
#include "Gait183.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"

FString AWalkStudy183::CastId() const
{
    return FString::Printf(TEXT("%s%d"),bFinch?TEXT("F"):TEXT("M"),FMath::Clamp(CastNumber,1,4));
}
bool AWalkStudy183::LoadJourney()
{
    const FString Part=TEXT("Trip_")+CastId();
    Journey=LoadObject<UJourney198>(nullptr,*((CastNumber==4?TEXT("/Game/Residents199/"):TEXT("/Game/Motion198/"))+Part+TEXT(".")+Part));
    return Journey && Journey->Sequence && Journey->Frames()>1 && Journey->Frequency>0 &&
           Journey->RiderId==FName(*CastId()) && Jacket->GetSkeletalMeshAsset() &&
           Jacket->GetSkeletalMeshAsset()->GetSkeleton()==Journey->Sequence->GetSkeleton();
}
void AWalkStudy183::BicycleAt(const FVector& Offset,double Turn,double Wheel,double LeanAngle,double Steer)
{
    if(!bShowBike)return;
    const FQuat Lean(FVector::RightVector,FMath::DegreesToRadians(LeanAngle));
    const FQuat ForkTurn(FVector::UpVector,FMath::DegreesToRadians(Steer));
    const FVector Pivot(0.,40.53,87.);
    const FVector ForkShift=Pivot-ForkTurn.RotateVector(Pivot);
    const double A=Turn*UE_TWO_PI;
    FVector Center(0.,4.825,30.5),Foot(14.2228,16.6*FMath::Sin(A),16.6*FMath::Cos(A));
    const FVector Bases[7]={FVector::ZeroVector,FVector::ZeroVector,FVector(0,-45.355,34.),FVector(0,59.83,34.),Center,Center+Foot,Center-Foot};
    for(int i=0;i<7;++i){
        auto* Part=Bicycle[i].Get();
        const bool Rim=(i==2||i==3);
        const FQuat Roll(FVector::ForwardVector,Rim?-Wheel:i==4?-A:0.);
        if(!Part->IsVisible())Part->SetVisibility(true);
        const bool Fork=(i==1||i==3);
        const FQuat Local=Fork?ForkTurn*Roll:Roll;
        const FVector Centre=Fork?ForkShift+ForkTurn.RotateVector(Bases[i]):Bases[i];
        Part->SetRelativeTransform(FTransform(Lean*Local,Offset+Lean.RotateVector(Centre),Rim?FVector(1.,1./.965,1.):FVector::OneVector));
    }
}
void AWalkStudy183::ShapeCloth(const float* X)
{
    static const FName Darts[]={TEXT("CrookL"),TEXT("CrookR"),TEXT("CuffL"),TEXT("CuffR"),TEXT("WindBack"),TEXT("RibL"),TEXT("RibR"),TEXT("Bias")};
    for(int i=0;i<8;++i)Jacket->SetMorphTarget(Darts[i],FMath::Clamp(X[i],0.f,1.f));
}
void AWalkStudy183::RefreshStudy(float Delta)
{
    Jacket->TickAnimation(FMath::Max(0.f,Delta),false);
    Jacket->RefreshBoneTransforms();
    Jacket->RefreshFollowerComponents();
    for(auto& Piece:Ensemble)if(Piece->IsVisible()){
        Piece->UpdateBounds();Piece->MarkRenderTransformDirty();Piece->MarkRenderDynamicDataDirty();
    }
}
bool AWalkStudy183::AtFrame(float Frame)
{
    if(!Ready() || !Journey || !Journey->Read(Frame,Current))return false;
    Cursor=FMath::Clamp(Frame,0.f,float(Journey->Frames()-1));
    auto* Graph=CastChecked<UStride183>(Jacket->GetAnimInstance());
    Graph->JourneySequence=Journey->Sequence;
    Graph->LivePose.Count=0;
    Graph->Riding=Current[19];
    Graph->Grip199[0]=Current[22];Graph->Grip199[1]=Current[23];
    Graph->SampleTime=double(Cursor)/Journey->Frequency;
    const FVector Origin(Current[0],Current[1],Current[2]);
    if(bTravel)SetActorLocationAndRotation(StudyOrigin.TransformPosition(Origin),StudyOrigin.GetRotation());
    BicycleAt(FVector(0.,Current[3],0.)-Origin,Current[4],Current[5],Current[6]);
    ShapeCloth(Current+8);
    Ensemble[1]->SetMorphTarget(TEXT("SShutL"),Current[7]);
    Ensemble[1]->SetMorphTarget(TEXT("SShutR"),Current[7]);
    RefreshStudy(0);
    return true;
}