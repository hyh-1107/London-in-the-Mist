#include "ThamesWalker.h"
#include "ThamesEvents96.h"
#include "ThamesStudioBind102.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TransitFleet198.h"
#include "Camera/CameraTypes.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"

// One state per local walker. No actor or camera is replicated from this module.
// The original pawn keeps its player controller, streaming sources, collision,
// route logic, gears, timings and save data.
struct FThamesTransit198
{
    TWeakObjectPtr<AWalkStudy183> Skin;
    TSharedPtr<FStreamableHandle> Loading;
    FTransitFleet198 Fleet;
    FOpticView198 View;
    bool bEye=false,bActive=false,bFault=false;
    int32 Index=INDEX_NONE;
    FVector Previous=FVector::ZeroVector;
    int32 Step=0;

    int32 LastMask=-1;
    float UtcPoll=0.f;
    static bool Enabled(){return ThamesAtelier102::Residents199();}
    // Never tint the parent material. The optic proxy shares only this actor's MIDs.
    struct FColour104{
        TWeakObjectPtr<UMaterialInstanceDynamic> Material;
        FName Param;
        FLinearColor Original;
    };
    TArray<FColour104> Tones;
    uint32 Applied=0;
    bool bFitted=false,bStudio=false;
    float Shade=0.f,Soar=0.f,Descent=0.f,Clock104=0.f,Gaze105=0.f;
    TWeakObjectPtr<UPoseableMeshComponent> Rain;
    void Appearance(const FThamesSitter102& Profile,bool Stage){
        using namespace ThamesAtelier102;
        auto* A=Skin.Get();
        if(!A)return;
        const uint32 K=Profile.Key();
        if(bFitted&&bStudio==Stage&&Applied==K)return;
        for(auto& C:Tones)if(auto* M=C.Material.Get())M->SetVectorParameterValue(C.Param,C.Original);
        Tones.Reset();
        FThamesSitter102 Initial;Initial.Dress(Index);
        for(int I=0;I<A->Ensemble.Num();I++){
            auto* C=A->Ensemble[I].Get();
            if(!C||!C->GetSkeletalMeshAsset())continue;
            if(!bFitted||Stage!=bStudio){C->SetLightingChannels(!Stage,false,Stage);C->SetCastShadow(!Stage);}
            if(I>=1&&I<=3)for(int J=Width;J<Fields;J++){
                const FName F(Morph(J));
                if(C->GetSkeletalMeshAsset()->GetMorphTargetIndexMap().Contains(F))C->SetMorphTarget(F,Profile.BoneForm104(J));
            }
            if(Profile==Initial)continue;
            const auto MatNames=C->GetMaterialSlotNames();
            for(int Slot=0;Slot<C->GetNumMaterials();Slot++){
                auto* M=Cast<UMaterialInstanceDynamic>(C->GetMaterial(Slot));if(!M)continue;
                const FName Id=MatNames.IsValidIndex(Slot)?MatNames[Slot]:NAME_None;
                auto Set=[this,M](FName N,const FLinearColor& V){
                    auto& Stored=Tones.AddDefaulted_GetRef();
                    Stored.Material=M;Stored.Param=N;Stored.Original=M->K2_GetVectorParameterValue(N);
                    M->SetVectorParameterValue(N,V);
                };
                if(Profile[Hue]!=Initial[Hue]&&(I==2||I==3||Id==TEXT("Skin")))
                    Set(TEXT("Tress"),Swatch(Hue,Profile[Hue]));
                if(Id==TEXT("Skin")){
                    if(Profile[Pigment]!=Initial[Pigment])
                        Set(TEXT("Blush"),Swatch(Pigment,Profile[Pigment])/(Profile.Female()?FLinearColor(.702f,.379f,.284f):FLinearColor(.659f,.33f,.221f)));
                    if(Profile[Iris]!=Initial[Iris])Set(TEXT("Iris"),Swatch(Iris,Profile[Iris]));
                    if(Profile[Lips]!=Initial[Lips]||Profile[Freckles]!=Initial[Freckles]||Profile[Beard]!=Initial[Beard])
                        Set(TEXT("Mottle"),FLinearColor(float(Profile[Beard]),.245f*Profile[Freckles],.122f*Profile[Lips],1.f));
                }
                if(Id==TEXT("Weave")){
                    const int J=I==0?(Profile[Shell]==0?ShirtDye:OuterDye):I==4?ShirtDye:I==5?LegDye:I==6?BootDye:StrandDye;
                    if(Profile[J]!=Initial[J]||(Bespoke104.IsValidIndex(I)&&!Bespoke104[I].IsEmpty())){
                        const auto Colour=Swatch(J,Profile[J]);
                        Set(TEXT("Wool"),Colour);
                        Set(TEXT("Binding"),Colour*.681f);
                        Set(TEXT("Flax"),Colour*1.31f);
                    }
                }
            }
        }
        if(bStudio!=Stage)for(auto& C:A->Bicycle)if(C)C->SetLightingChannels(!Stage,false,Stage);
        bFitted=true;Applied=K;bStudio=Stage;
        if(ThamesEvents96::Active()&&A->Ensemble.IsValidIndex(1)){
            auto* Head104=A->Ensemble[1].Get();
            if(Head104&&Head104->GetSkeletalMeshAsset()){
                int Matched=0,Weighted=0;float Strength=0.f;
                for(int I=Width;I<Fields;I++){
                    const FName Id(Morph(I));
                    if(Head104->GetSkeletalMeshAsset()->GetMorphTargetIndexMap().Contains(Id))++Matched;
                    const float Weight=Head104->GetMorphTarget(Id);
                    if(FMath::Abs(Weight)>.0001f)++Weighted;
                    Strength+=FMath::Abs(Weight);
                }
                THAMES_EVENT96(Display,TEXT("SCULPT104 fit=%d cast=%d key=%08X controls=%d active=%d weight=%.3f asset=%s"),
                    int(Stage),Index,K,Matched,Weighted,Strength,*Head104->GetSkeletalMeshAsset()->GetName());
            }
        }
    }
    void Props(FThamesRig& Rig,bool First,bool WithPhone){
        namespace Bone=ThamesStudio102;
        auto* A=Skin.Get();if(!A)return;
        auto* Anchor=First?A->Sight->NearRoot.Get():A->GetRootComponent();
        const auto& Pose=A->Jacket->GetComponentSpaceTransforms();
        if(!Anchor||Pose.Num()!=123)return;
        if(WithPhone){
            FVector Palm=Pose[29].GetLocation()+FVector(-5.,3.25,7.2);
            const FQuat Phone=FQuat(FVector::UpVector,.112)*FQuat(FVector::ForwardVector,-.65)*FQuat(FVector::RightVector,.045);
            Rig.Handset100=FTransform(Phone,Palm,FVector(FMath::Clamp(double(Rig.Phone100)*4.8,.05,1.)));
        }
        if(Shade<.045f){if(Rain.IsValid())Rain->SetVisibility(false);return;}
        if(!Rain.IsValid()){
            const FString Part=A->bFinch?TEXT("SK_RainF0"):TEXT("SK_RainM0");
            auto* Asset=Cast<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Thames/People102/")+Part+TEXT(".")+Part).ResolveObject());
            if(!Asset||Asset->GetRefSkeleton().GetNum()!=Bone::Count)return;
            auto* C=NewObject<UPoseableMeshComponent>(A,NAME_None,RF_Transient);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetCanEverAffectNavigation(false);C->SetGenerateOverlapEvents(false);
            C->SetMobility(EComponentMobility::Movable);C->SetSkeletalMesh(Asset);
            C->SetupAttachment(Anchor);C->SetBoundsScale(1.65f);C->RegisterComponent();
            C->SetComponentTickEnabled(false);Rain=C;
            if(auto* M=C->CreateDynamicMaterialInstance(0)){
                M->SetVectorParameterValue(TEXT("Wool"),FLinearColor(.033f,.064f,.09f));
                M->SetVectorParameterValue(TEXT("Trim"),FLinearColor(.221f,.097f,.033f));
                M->SetVectorParameterValue(TEXT("Binding"),FLinearColor(.102f,.116f,.135f));
                M->SetVectorParameterValue(TEXT("Flax"),FLinearColor(.078f,.117f,.14f));
            }
        }
        auto* C=Rain.Get();
        if(C->BoneSpaceTransforms.Num()!=Bone::Count)return;
        if(C->GetAttachParent()!=Anchor)C->AttachToComponent(Anchor,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
        C->SetFirstPersonPrimitiveType(First?EFirstPersonPrimitiveType::FirstPerson:EFirstPersonPrimitiveType::None);
        C->SetCastShadow(!First);
        const auto* Ref=Bone::Rest(A->bFinch);
        const FVector Base=Pose[82].GetLocation()+FVector(1.2,4.7,5.7);
        const double Width=FMath::SmoothStep(.25,.97,double(Shade));
        const double Height=FMath::Max(.003,FMath::SmoothStep(.03,.64,double(Shade)));
        const FQuat Tilt(FVector::ForwardVector,-.25*(1.-Width)-.015*FMath::Sin(Clock104*2.));
        C->BoneSpaceTransforms[Bone::Handle]=FTransform(Tilt,Base-Ref[Bone::PalmR],FVector(Height));
        C->BoneSpaceTransforms[Bone::Silk]=FTransform(FQuat::Identity,Ref[Bone::Silk]-Ref[Bone::Handle],FVector(.05+.95*Width,.05+.95*Width,1.));
        C->RefreshBoneTransforms(nullptr);
        if(!C->IsVisible())C->SetVisibility(true);
    }
    static int32 OverrideIndex(){ 
        FString Want;
        if(FParse::Value(FCommandLine::Get(),TEXT("THResident198="),Want)){
            Want.TrimStartAndEndInline();Want.ToUpperInline();
            if(Want.Len()==2&&(Want[0]=='M'||Want[0]=='F')&&Want[1]>='1'&&Want[1]<='4')
                return Want[1]=='4'?(Want[0]=='F'?7:6):(Want[0]=='F'?3:0)+Want[1]-'1';
        }
        return INDEX_NONE;
    }
    static int32 Choice(int32 Profile){
        static const int32 Override=OverrideIndex();
        return Override==INDEX_NONE?FMath::Clamp(Profile,INDEX_NONE,7):Override;
    }
    void Pause(){
        if(bActive||bEye){
            if(auto* A=Skin.Get()){
                A->Sight->ExternalView();
                A->SetActorHiddenInGame(true);
            }
            Fleet.Hide();
        }
        bEye=bActive=false;
    }
    void Release(){
        Pause();
        Fleet.Hide(true);
        if(auto* A=Skin.Get())A->Destroy();
        Skin.Reset();Loading.Reset();
        Index=INDEX_NONE;bFault=false;Step=0;LastMask=-1;
        Rain.Reset();Tones.Reset();bFitted=bStudio=false;
        Shade=Soar=Descent=Clock104=0.f;
    }
    bool Fallback(const TCHAR* Why){
        THAMES_EVENT96(Warning,TEXT("Transit198 fallback index=%d stage=%s"),Index,Why);
        Pause();bFault=true;
        if(auto* A=Skin.Get())A->SetActorHiddenInGame(true);
        Loading.Reset();
        return false;
    }
    FThamesSitter102 FittedLook104;
    TArray<FString> Bespoke104;
    void PrepareThreads104(const FThamesSitter102& P){
        using namespace ThamesAtelier102;
        FittedLook104=P;
        Bespoke104.Reset();
        FThamesSitter102 Original;Original.Dress(Index);
        if(P.SameClothes104(Original))return;
        Bespoke104.SetNum(10);
        const FString SexKey=P.Female()?TEXT("F"):TEXT("M");
        auto Asset=[&](const TCHAR* Prefix,int Pick){
            return FString(Prefix)+SexKey+(Pick==-1?FString():FString::FromInt(Pick));
        };
        auto Changed=[&](int I){return P[I]!=Original[I];};
        if(Changed(Beard))Bespoke104[2]=Asset(TEXT("Brow"),P[Beard]?P[Beard]:-1);
        if(Changed(Hair))Bespoke104[3]=Asset(TEXT("Locks"),P[Hair]);
        if(Changed(Wardrobe)||Changed(Shell)||Changed(Inner)){
            const int Wrap=P[Shell];
            Bespoke104[0]=Asset(TEXT("Upper"),Wrap?Wrap+5:P[Inner]);
            Bespoke104[4]=Wrap?Asset(TEXT("Bib"),P[Inner]):FString(TEXT("-"));
        }
        if(Changed(Wardrobe)||Changed(Legs))Bespoke104[5]=Asset(TEXT("Leg"),P[Legs]);
        if(Changed(Wardrobe)||Changed(Boots))Bespoke104[6]=Asset(TEXT("Boot"),P[Boots]);
        for(int Item=Bag;Item<=Gloves;Item++){
            if(!Changed(Wardrobe)&&!Changed(Item))continue;
            Bespoke104[7+Item-Bag]=P[Item]?Asset(Item==Bag?TEXT("Case"):Item==Accent?TEXT("Trim"):TEXT("Mitt"),P[Item]):FString(TEXT("-"));
        }
    }
    void Request(int32 Selected,const FThamesSitter102& User){
        if(Index==Selected&&User.SameClothes104(FittedLook104))return;
        Release();Index=Selected;
        PrepareThreads104(User);
        // Keep only one cast member pinned while loading. The release above
        // makes a half-loaded request safe to abandon on rapid avatar changes.
        TArray<FSoftObjectPath> Assets;
        auto Add=[&](FString Path){Assets.Emplace(Path+TEXT(".")+FPaths::GetCleanFilename(Path));};
        const bool Extra=Selected>=6;
        const FString Id=FString::Printf(TEXT("%s%d"),(Selected<3||Selected==6)?TEXT("M"):TEXT("F"),Extra?4:Selected%3+1);
        const FString S=Id.Left(1);
        const FString Wardrobe=TEXT("/Game/Thames/People183/");
        const FString Motion=Extra?TEXT("/Game/Residents199/"):TEXT("/Game/Motion198/");
        for(const TCHAR* Shot:{TEXT("Idle"),TEXT("Walk"),TEXT("Run"),TEXT("Cycle")})Add(Wardrobe+TEXT("A_")+Shot+S);
        for(const TCHAR* Wheel:{TEXT("Frame"),TEXT("Stem"),TEXT("Rear"),TEXT("Front"),TEXT("Drive"),TEXT("Left"),TEXT("Right")})
            Add(Wardrobe+TEXT("SM_City")+Wheel);
        Add(Wardrobe+TEXT("M_Road183"));
        Add(TEXT("/Game/Thames/People102/SK_Rain")+S+TEXT("0"));
        Add(Motion+TEXT("Trip_")+Id);Add(Motion+TEXT("A_")+Id);
        Add(Motion+TEXT("SK_Palms")+Id);
        const FString Cut=TEXT("/Game/Residents199/");
        for(const TCHAR* Part:{TEXT("Shell"),TEXT("Knit"),TEXT("Pant")})Add(Cut+TEXT("SK_")+Part+Id);
        if(Selected==0||Selected==1)Add(Cut+TEXT("SK_Carry")+Id);
        for(const TCHAR* Part:{TEXT("Head"),TEXT("Brow")})Add(TEXT("/Game/Thames/Mould104/SK_")+FString(Part)+Id);
        if(Extra||Selected%3){
            for(const TCHAR* Part:{TEXT("Hair"),TEXT("Shoe")})
                Add(Motion+TEXT("SK_")+Part+Id);
            if(Extra)Add(Wardrobe+TEXT("T_Study")+S+TEXT("0"));
            else Add(Motion+TEXT("T_Study")+S+FString::FromInt(Selected%3));
        }else{
            // Heads and brows share the new editable description set.
            Add(Wardrobe+TEXT("SK_Boot")+S+TEXT("0"));
            Add(Wardrobe+TEXT("T_Study")+S+TEXT("0"));
            Add(Wardrobe+(Selected==0?TEXT("SK_LocksM0"):TEXT("SK_LocksF3")));
        }
        for(const auto& N:Bespoke104)if(!N.IsEmpty()&&N!=TEXT("-"))
            Add(TEXT("/Game/Thames/Threads104/SK_")+N);
        Loading=UAssetManager::GetStreamableManager().RequestAsyncLoad(Assets,FStreamableDelegate());
        if(!Loading)Fallback(TEXT("request"));
    }
    bool Spawn(AThamesWalker* P,const FVector& Feet){
        if(bFault)return false;
        if(Skin.IsValid())return true;
        if(!Loading||!Loading->HasLoadCompleted())return false;
        const FTransform Start(FQuat::Identity,Feet);
        auto* A=P->GetWorld()->SpawnActorDeferred<AWalkStudy183>(AWalkStudy183::StaticClass(),Start,P,P,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if(!A)return Fallback(TEXT("spawn"));
        Skin=A;A->SetFlags(RF_Transient);A->SetActorEnableCollision(false);
        A->Threads104=Bespoke104;
        A->bUseJourney=A->bShowBike=true;A->bPlay=A->bTravel=false;
        A->CastNumber=Index>=6?4:Index%3+1;A->bFinch=(Index>=3&&Index<=5)||Index==7;
        A->SetActorHiddenInGame(true);A->FinishSpawning(Start);A->SetActorTickEnabled(false);
        if(!A->Ready()||!A->Sight->Prepare())return Fallback(TEXT("rig"));
        THAMES_EVENT96(Display,TEXT("Transit198 ready %s"),*A->CastId());
        if(ThamesEvents96::Active()&&!Bespoke104.IsEmpty()){
            FString Picks;
            for(int32 I=0;I<Bespoke104.Num();I++)if(!Bespoke104[I].IsEmpty()){
                auto* Part=A->Ensemble[I]->GetSkeletalMeshAsset();
                if((Part!=nullptr)!=(Bespoke104[I]!=TEXT("-"))||
                    (Part&&Part->GetName()!=TEXT("SK_")+Bespoke104[I]))return Fallback(TEXT("fitting"));
                Picks+=FString::Printf(TEXT("%d=%s "),I,*Bespoke104[I]);
            }
            THAMES_EVENT96(Display,TEXT("THREAD104 face=%s bones=%d custom=%s"),
                *GetNameSafe(A->Ensemble[1]->GetSkeletalMeshAsset()),A->Jacket->GetSkeletalMeshAsset()->GetRefSkeleton().GetRawBoneNum(),*Picks);
        }
        return true;
    }
};

bool AThamesWalker::FittingReady104()const{
    return Resident198&&Resident198->bActive&&Resident198->bStudio&&
        Resident198->Index==Folio102.Look.Cast()&&Resident198->Applied==Folio102.Look.Key();
}
USceneComponent* AThamesWalker::PalmAnchor104()const{
    if(Resident198&&Resident198->bActive&&!Resident198->bStudio)if(auto* A=Resident198->Skin.Get())
        return Resident198->bEye?A->Sight->NearRoot.Get():A->GetRootComponent();
    return nullptr;
}
void AThamesWalker::NoteCast104(float Dt,bool bEye104){
    if(!ThamesEvents96::Active()||!Resident198||!Resident198->bActive)return;
    auto& R=*Resident198;
    auto* A=R.Skin.Get();if(!A)return;
    const int32 Mode104=int(bEye104)+2*int(Cycling())+4*int(Folio102.Open)+8*int(bFlying)+16*int(Resting())+
        32*int(bUmbrellaOpen)+64*int(Pocket100.Motion>.1)+128*int(Riding())+256*int(bInAir)+512*int(Stay96.Mirror())+1024*int(Life.Rig.Bike.Stunt99>.01f);
    if(R.LastMask==Mode104&&R.UtcPoll>0.f){R.UtcPoll-=Dt;return;}
    R.LastMask=Mode104;R.UtcPoll=.49f;
    const auto& P=A->Jacket->GetComponentSpaceTransforms();
    int Near=0;
    for(auto& Part:A->Sight->Body)if(Part&&Part->IsVisible()&&Part->GetSkeletalMeshAsset())Near++;
    int Parts=0;
    for(auto& Part:A->Ensemble)if(Part&&Part->IsVisible()&&Part->GetSkeletalMeshAsset())Parts++;
    THAMES_EVENT96(Display,TEXT("CAST104 frame=%llu slot=%d mode=%d coat=%08X bones=%d parts=%d near=%d hidden=%d transfer=%.3f cycle=%d rain=%d at=%.1f,%.1f,%.1f face=%.2f eye=%.2f"),
        static_cast<unsigned long long>(GFrameCounter),R.Index,Mode104,R.Applied,P.Num(),Parts,Near,int(A->IsHidden()),double(A->MotionDriver->OnBike()),Life.Rig.Bike.Drive.model99,
        int(R.Rain.IsValid()&&R.Rain->IsVisible()),Feet.X,Feet.Y,Feet.Z,P.Num()==123?P[12].GetLocation().Z:0.,CameraPosition.Z-Feet.Z);
}

void AThamesWalker::Transit198Release(){
    Life.bResident104=false;
    if(Resident198&&Device100&&Device100->GetAttachParent()&&Device100->GetAttachParent()->GetOwner()==Resident198->Skin.Get()){
        Device100->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);Device100->SetVisibility(false);
    }
    if(Resident198){Resident198->Release();Resident198.Reset();}
}
void AThamesWalker::Transit198Camera(FMinimalViewInfo& Out)const{
    if(Resident198&&Resident198->bEye&&Resident198->Skin.IsValid()&&!UI.bTitle&&!bWaiting&&!bCamera&&!bTour)
        Resident198->View.Apply(Out);
}

// Preview the same skeletal parts, face and sleeves as on the street. Custom and
// reference-camera modes remain on the editable tailoring rig.
bool AThamesWalker::Transit199Fitting(float Delta)
{
    if(!FThamesTransit198::Enabled())return false;
    auto& F=Folio102;
    if(!F.Open||F.CastGlass||!F.Look.Modern104()){
        if(Resident198)Transit198Release();
        return false;
    }
    if(!Resident198)Resident198=MakeShared<FThamesTransit198>();
    auto& R=*Resident198;
    R.Request(F.Look.Cast(),F.Look);
    if(!R.Spawn(this,F.Bay.Base)){
        if(R.bFault)return false;
        F.Model.Show(false);F.Preview.Bike.Hide(false);
        return true;
    }
    R.Appearance(F.Look,true);
    auto& A=*R.Skin.Get();
    A.Sight->ExternalView();
    FDrive198 D;
    D.bReset=!R.bActive||F.PoseWas!=F.Pose||Delta>.15f;
    D.bShowTransfer=false;
    D.Ground=F.Bay.Base;
    D.Delta=FMath::Max(0.f,Delta);
    D.Facing=float(180.+F.Angle);
    D.Velocity=FRotator(0.,D.Facing,0.).Vector()*(F.Pose==1?163.:F.Pose==2?415.:0.);
    D.bOnBike=F.Pose==3;
    if(D.bOnBike){
        D.BikeSpeed=594.f;
        D.CrankRadians=float(FMath::Fmod(F.Age*6.73,2.*PI));
        D.WheelRadians=float(FMath::Fmod(F.Age*17.1,2.*PI));
        D.bFootDown=false;
        D.bPedalling=true;
        D.PedalLoad=.36f;
    }
    D.City.Gesture=F.Hold?F.Preview.PoseSelector102:0;
    if(!A.MotionDriver->Drive(D))return R.Fallback(TEXT("preview"));
    F.Key=int32(F.Look.Key());
    F.Preview.Bike.Hide(false);F.Preview.Bike.Active=false;F.Preview.bWasVisible=false;
    F.Model.Show(false);
    F.PoseWas=F.Pose;
    A.SetActorHiddenInGame(false);
    R.bActive=true;R.bEye=false;
    NoteCast104(Delta,false);
    return true;
}
double AThamesWalker::Transit199Height()const
{
    if(!Folio102.Open||!Resident198||!Resident198->bActive)return 0.;
    auto* A=Resident198->Skin.Get();
    if(!A||A->IsHidden()||!A->Jacket)return 0.;
    const auto& X=A->Jacket->GetComponentSpaceTransforms();
    if(X.Num()!=123)return 0.;
    return A->Jacket->GetComponentTransform().TransformPosition(X[12].GetLocation()).Z-Folio102.Bay.Base.Z;
}

bool AThamesWalker::Transit198Pose(float Delta,bool Third,bool Visible,const FVector& Origin,float Facing,float Pace)
{
    if(!FThamesTransit198::Enabled())return false;
    if(Folio102.Open)return false;
    const auto& Profile=Options.Profile102.Person;
    const int32 Selection=FThamesTransit198::Choice(Profile.Modern104()?Profile.Cast():INDEX_NONE);
    if(Selection==INDEX_NONE){Transit198Release();return false;}
    if(!Resident198)Resident198=MakeShared<FThamesTransit198>();
    auto& Resident=*Resident198;
    if(Resident.Index!=Selection)Life.bResident104=false;
    FThamesSitter102 Applied104=Profile;
    if(Selection!=Profile.Cast())Applied104.Dress(Selection);
    Resident.Request(Selection,Applied104);
    const auto& B=Life.Rig.Bike;
    const bool RidingNow=Cycling();
    const bool Hidden=UI.bTitle||bWaiting||bTour||bCamera||RidingMetro()||!Visible||
        Stay96.Panel==ThamesStay96::EPanel::Garage||Stay96.BikeSheet106();
    if(Hidden&&!Resident.bFault){
        Resident.Pause();Life.Rig.Hide();Life.Rig.Bike.Hide();
        Life.bTravellerShown=false;return true;
    }
    if(!Resident.Spawn(this,Origin)){
        if(Resident.bFault){Life.bResident104=false;return false;}
        Life.Rig.Hide();Life.Rig.Bike.Hide();Life.bTravellerShown=false;return true;
    }
    Life.bResident104=true;
    if(Selection==Profile.Cast()&&Profile.Modern104())Resident.Appearance(Profile,false);
    else {FThamesSitter102 Preset;Preset.Dress(Selection);Resident.Appearance(Preset,false);}
    auto& A=*Resident.Skin.Get();
    const bool Reset=!Resident.bActive||Delta>.15f||FVector::DistSquared(Origin,Resident.Previous)>FMath::Square(400.);
    const double Yaw=RidingNow?B.Heading:Facing;
    FDrive198 D;
    D.bReset=Reset;D.Delta=FMath::Max(0.f,Delta);
    D.Ground=RidingNow?B.OriginAt(Origin):Origin;D.Facing=float(Yaw);
    D.Velocity=Speed.GetSafeNormal2D()*double(FMath::Max(0.f,Pace));
    D.LookPitch=float(FRotator::NormalizeAxis(Look.Pitch));
    // Return to neutral on a rear orbit. The wrapped angle has no discontinuity
    // at +/-180, and only the neck/head chain consumes this relative rotation.
    const float Turn105=float(FRotator::NormalizeAxis(Look.Yaw-Yaw));
    const float Sight105=FMath::Clamp(Turn105,-89.f,89.f)*(1.f-FMath::SmoothStep(111.f,179.f,FMath::Abs(Turn105)));
    Resident.Gaze105=Reset?Sight105:FMath::Lerp(Resident.Gaze105,Sight105,1.f-FMath::Exp(-15.f*D.Delta));
    D.LookYaw=Resident.Gaze105;
    D.Air=Life.FloatPose;D.Landing=Life.LandPose;
    D.bOnBike=RidingNow;
    auto& Rig104=Life.Rig;
    auto& C104=D.City;
    Resident.Clock104+=FMath::Min(D.Delta,.1f);
    const auto Smooth104=[&](float& Current,float Goal,float Rate){
        Current=Reset?Goal:FMath::FInterpTo(Current,Goal,D.Delta,Rate);
        if(FMath::Abs(Current-Goal)<.001f)Current=Goal;
        return Current;
    };
    C104.Seat=Rig104.Seat;
    C104.Phone=RidingNow?0.f:Rig104.Phone100;
    C104.Tap=Rig104.Tap100;
    C104.Canopy=Smooth104(Resident.Shade,bUmbrellaOpen&&!RidingNow?1.f:0.f,bUmbrellaOpen?6.3f:11.f);
    C104.Phase=Resident.Clock104;
    C104.AirSpeed=Rig104.AirDrive100;
    C104.Rise=Rig104.AirClimb100;
    C104.Flight=Smooth104(Resident.Soar,bFlying?1.f:0.f,bFlying?8.f:12.f);
    C104.Fall=Smooth104(Resident.Descent,Rig104.AirFall100,11.f);
    C104.Jump=RidingNow?0.f:Life.FloatPose;
    C104.CompactRun=(!Third&&!RidingNow&&!Riding()&&!bFlying)?1.f:0.f;
    Rig104.Hover100=C104.Flight;Rig104.Plunge100=C104.Fall;Rig104.Opening=C104.Canopy;Rig104.Impact=Life.LandPose;
    if(C104.Flight+C104.Fall>.1||C104.Seat>.001||Riding())D.Velocity=FVector::ZeroVector;
    if(RidingNow){
        D.BikeSpeed=float(B.Speed-B.Reverse99);
        D.CrankRadians=float(B.CrankAngle);D.WheelRadians=float(B.Wheel);
        D.SteerDegrees=float(B.Steer);D.GradeDegrees=float(B.Grade+B.Nose);
        C104.Stunt=B.Trick99;C104.Trick=float(B.Stunt99);
        D.RollDegrees=(B.Drive.model99==4&&B.Trick99!=2?0.f:float(.68*B.Roll))+(B.Trick99==2?59.f*C104.Trick:0.f);
        D.bPedalling=B.bPedal;D.bBoost=B.bBoost;D.bBraking=B.bBrake;
        D.bFootDown=!bInAir;D.PedalLoad=float(B.Effort*(B.bBoost?.98:.62));
        // The compact three-wheeler has a high stem almost over the saddle.
        // The long out-of-saddle road sprint puts the chest through the bars.
        // Use the seated crank cycle and a small lean in both views. This is
        // a pose input only. Wheel, cadence, sprint thrust and stamina are live.
        if(B.Drive.model99==4){
            D.bBoost=false;
            D.PedalLoad=FMath::Min(.64f,D.PedalLoad);
        }
        D.SeatShock=0.f;
    }else if(!Reset&&!bInAir&&!bDeck100&&!bRoofWalk&&!bFlying&&!Riding()&&!Resting()&&RestWeight<=.001f&&!Stay96.Mirror()&&A.MotionDriver->OnBike()<.001f){
        // One support probe per boot. The walker remains the sole authority
        // for ground, collision and streaming. Reject passing walls and risers.
        const auto& Points=A.Jacket->GetComponentSpaceTransforms();
        const FQuat Frame=FRotator(0.,Facing-90.,0.).Quaternion();
        if(Points.Num()==123)for(int j=0;j<2;++j){
            FVector P=Origin+Frame.RotateVector(Points[55+53*j].GetLocation()+FVector(0.,5.,0.));
            P.Z=Origin.Z;
            FHitResult Contact;
            if(Ray(P+FVector(0.,0.,19.),P-FVector(0.,0.,19.),Contact)&&Contact.ImpactNormal.Z>.68){
                (j?D.FloorR:D.FloorL)=float(Contact.ImpactPoint.Z-Origin.Z);
                (j?D.NormalR:D.NormalL)=Contact.ImpactNormal;
            }
        }
    }
    if(!Resident.Fleet.Bind(B,D)){Resident.Pause();Life.bTravellerShown=false;return true;}
    if(!A.MotionDriver->Drive(D))return Resident.Fallback(TEXT("motion"));
    if(Third)A.Sight->ExternalView();
    else{
        FOpticInput198 Eye;
        Eye.Dt=D.Delta;Eye.bReset=Reset||!Resident.bEye;
        Eye.WorldRotation=Look;Eye.WorldRotation.Pitch=D.LookPitch;
        Eye.FOV=Fov;Eye.Grade=D.GradeDegrees;
        Eye.Aspect=Options.Output.Y>0?float(Options.Output.X)/float(Options.Output.Y):1.6f;
        Eye.BobAmount=UI.bReduced100?0.f:1.f;
        Eye.bCustomBase=true;
        // Preserve the pawn's landing and stairs filter. The saddle shift is
        // already in the actor, so do not add it again to the foreground.
        Eye.ViewBase=Body+(A.GetActorLocation()-Origin);
        Eye.bCockpit107=D.Kit.bExternal;
        Eye.bCompact107=B.Drive.model99==4;
        if(Eye.bCockpit107){
            Eye.Grips107=(D.Kit.GripA+D.Kit.GripB)*.5*D.Kit.Scale;
            Eye.Grips107.X=0.;
            Eye.Grips107.Z+=A.MotionDriver->VehicleLocal().GetLocation().Z;
        }
        // Both exceptional profiles are physical parts. Keep them under the sightline
        // at rest and speed without hiding the load or changing the player's aim.
        const double Front104=B.Drive.model99==7?1.:(B.Drive.model99==6?.81:0.);
        if(!A.Sight->FrameRider104(Eye,Resident.View,Front104))return Resident.Fallback(TEXT("eye"));
    }
    if(!Resident.Fleet.Draw(A))return Resident.Fallback(TEXT("cycle"));
    if(!Resident.bActive){
        Life.Rig.Hide();Life.Rig.Bike.Hide();
        if(auto* C=Life.Avatar.Get())C->SetVisibility(false);
        if(auto* C=Life.FaceBounce.Get())C->SetVisibility(false);
        A.SetActorHiddenInGame(false);
    }
    if(!Reset&&!RidingNow&&Life.Rig.bMeasureFeet&&
       A.MotionDriver->ShoePair107(A.Jacket->GetComponentSpaceTransforms(),Applied104.Female(),Life.Rig.Sole107)){
        Life.Rig.StepPhase107=A.MotionDriver->WalkingPhase();
        Life.Rig.SoleSource107=1;
    }
    Resident.bActive=true;Resident.bEye=!Third;
    Resident.Props(Life.Rig,!Third,C104.Phone>.001f);
    if(!Third)CameraPosition=Resident.View.Eye;
    Resident.Previous=Origin;
    Life.bTravellerShown=true;
    ++Resident.Step;
    NoteCast104(Delta,!Third);
    return true;
}

void AThamesWalker::MotionCheck105(const FString& Label)const
{
    if(!bBatch||!ThamesEvents96::Active())return;
    const auto* R=Resident198.Get();const auto* A=R?R->Skin.Get():nullptr;
    const auto& Bike=Life.Rig.Bike;
    double ShelfAngle=-1.,ShelfDistance=-1.,HandleDelta=-1.,Joint[2]={-1.,-1.};
    if(A&&A->Sight&&A->Sight->NearRoot){
        const auto Shelf=A->Sight->NearRoot->GetRelativeTransform();
        ShelfAngle=FMath::RadiansToDegrees(Shelf.GetRotation().AngularDistance(FQuat::Identity));
        ShelfDistance=Shelf.GetLocation().Size();
        // The live game binds Fleet rather than the turntable's placeholder bike.
        // Compare all visible world components, including procedural frames.
        const auto Compare=[A](const auto& Local,const auto& Street,double& Worst){
            for(int32 K=0;K<int32(UE_ARRAY_COUNT(Local));++K){
                auto* Near=Local[K].Get();auto* Outer=Street[K].Get();
                if(Near&&Outer&&Near->IsVisible()&&Outer->IsVisible()){
                    const FTransform X=Near->GetComponentTransform().GetRelativeTransform(A->Sight->NearRoot->GetComponentTransform());
                    const FTransform Y=Outer->GetComponentTransform().GetRelativeTransform(A->GetActorTransform());
                    Worst=FMath::Max(Worst,FVector::Dist(X.GetLocation(),Y.GetLocation())+
                        FMath::RadiansToDegrees(X.GetRotation().AngularDistance(Y.GetRotation())));
                }
            }
        };
        Compare(R->Fleet.Local.Parts,R->Fleet.Street.Parts,HandleDelta);
        Compare(R->Fleet.Local.Build99,R->Fleet.Street.Build99,HandleDelta);
        if(A->Jacket){
            const auto& P=A->Jacket->GetComponentSpaceTransforms();
            if(P.Num()==123)for(int32 I=0;I<2;++I){
                const int32 S=20+I*53;
                const auto Upper=(P[S+4].GetLocation()-P[S].GetLocation()).GetSafeNormal();
                const auto Lower=(P[S+9].GetLocation()-P[S+4].GetLocation()).GetSafeNormal();
                Joint[I]=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Upper|Lower,-1.,1.)));
            }
        }
    }
    THAMES_EVENT96(Display,TEXT("MOTION105 photo=%s profile=%d actor=%d first=%d flying=%d body=%.3f neck=%.3f yaw=%.3f pitch=%.3f heading=%.3f grade=%.3f wheel=%.3f fov=%.3f tilt=%.4f offset=%.4f copy=%.4f l=%.2f r=%.2f"),
        *Label,R?R->Index:-1,int(R&&R->bActive),int(R&&R->bEye),int(bFlying),double(AvatarYaw),double(R?R->Gaze105:0.f),double(Look.Yaw),double(Look.Pitch),double(Bike.Heading),double(Bike.Grade),double(Bike.Nose),double(Fov),ShelfAngle,ShelfDistance,HandleDelta,Joint[0],Joint[1]);
}
