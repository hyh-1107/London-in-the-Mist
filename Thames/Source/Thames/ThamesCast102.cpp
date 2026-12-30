#include "ThamesCast102.h"
#include "ThamesStudioBind102.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/StreamableManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/AssetManager.h"
#include "Animation/MorphTarget.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "GameFramework/Actor.h"

namespace StrandCast102
{
    using namespace ThamesAtelier102;
    using Set=FThamesCast102;
    FSoftObjectPath Path(const FString& Name)
    {
        if(Name.StartsWith(TEXT("SK_Portrait"))||Name.StartsWith(TEXT("SK_Brow")))
            return FSoftObjectPath(FString::Printf(TEXT("/Game/Thames/Mould104/Old_%s.Old_%s"),*Name,*Name));
        return FSoftObjectPath(FString::Printf(TEXT("/Game/Thames/People102/%s.%s"),*Name,*Name));
    }
    FString Textile(const FThamesSitter102& P)
    {
        return FString::Printf(TEXT("T_Study%s%d"),P.Female()?TEXT("F"):TEXT("M"),P[Face]/2);
    }
    void Names(const FThamesSitter102& P,bool Eye,FString (&S)[Set::Count])
    {
        const FString Tail=P.Female()?TEXT("F"):TEXT("M");
        auto Name=[&](const TCHAR* What,int Choice=-1){
            return FString(TEXT("SK_"))+What+Tail+(Choice<0?FString():FString::FromInt(Choice));
        };
        const int Over=P[Shell],Cut=Over?Over+5:P[Inner];
        S[Set::Portrait]=Name(Eye?TEXT("Hands"):TEXT("Portrait"));
        S[Set::Jacket]=Name(Eye?TEXT("Cuff"):TEXT("Upper"),Cut);
        if(!Eye){
            S[Set::Brows]=Name(TEXT("Brow"),P[Beard]?P[Beard]:-1);
            S[Set::Locks]=Name(TEXT("Locks"),P[Hair]);
            if(Over)S[Set::Inset]=Name(TEXT("Bib"),P[Inner]);
            S[Set::Trouser]=Name(TEXT("Leg"),P[Legs]);
#if WITH_EDITOR
            static const bool PatternBlock=FParse::Param(FCommandLine::Get(),TEXT("THForm102"))&&FParse::Param(FCommandLine::Get(),TEXT("THGlass102"));
            if(PatternBlock&&P[Inner]==4&&!Over){
                S[Set::Jacket]=Name(TEXT("Form"));
                S[Set::Trouser].Reset();
            }
#endif
            S[Set::Shoe]=Name(TEXT("Boot"),P[Boots]);
        }
        if(!Eye&&P[Bag])S[Set::Case]=Name(TEXT("Case"),P[Bag]);
        if(!Eye&&P[Accent])S[Set::Scarf]=Name(TEXT("Trim"),P[Accent]);
        if(P[Gloves])S[Set::Mitt]=Name(TEXT("Mitt"),P[Gloves]);
        S[Set::Brolly]=Name(TEXT("Rain"),0);
    }
    bool Valid(const USkeletalMesh& Model)
    {
        namespace B=ThamesStudio102;
        const auto& Ref=Model.GetRefSkeleton();
        if(Ref.GetRawBoneNum()!=B::Count)return false;
        for(int32 I=0;I<B::Count;++I)if(Ref.GetBoneName(I)!=FName(B::Names[I]))return false;
        return true;
    }
    int DyeFor(const FThamesSitter102& P,int Slot)
    {
        switch(Slot){
        case Set::Jacket:return P[Shell]?P[OuterDye]:P[ShirtDye];
        case Set::Inset:return P[ShirtDye];
        case Set::Trouser:return P[LegDye];
        case Set::Shoe:return P[BootDye];
        case Set::Scarf:return P[StrandDye];
        case Set::Case:return P[Bag]==1?11:P[Bag]==2?1:11;
        case Set::Mitt:return 14;
        case Set::Brolly:return 0;
        default:return 0;
        }
    }
    void Morph(UPoseableMeshComponent* Target,FName Key,float Weight)
    {
        auto* Skin=CastChecked<USkeletalMesh>(Target->GetSkinnedAsset());
        const int32* Hit=Skin->GetMorphTargetIndexMap().Find(Key);
        if(!Hit)return;
        const int32 I=*Hit;
        if(I==INDEX_NONE||!Skin->GetMorphTargets().IsValidIndex(I))return;
        const UMorphTarget* Channel=Skin->GetMorphTargets()[I];
        if(!Channel)return;
        if(FMath::Abs(Weight)<.0003f){
            Target->ActiveMorphTargets.Remove(Channel);
            Target->MorphTargetWeights[I]=0.f;
        }else{
            Target->ActiveMorphTargets.Add(Channel,I);
            Target->MorphTargetWeights[I]=FMath::Clamp(Weight,-1.f,1.f);
        }
    }
    void Sculpt(UPoseableMeshComponent* Target,const FThamesSitter102& P)
    {
        auto* Skin=CastChecked<USkeletalMesh>(Target->GetSkinnedAsset());
        Target->ActiveMorphTargets.Reset();
        Target->MorphTargetWeights.SetNumZeroed(Skin->GetMorphTargets().Num());
        for(auto& W:Target->MorphTargetWeights)W=0.f;
        if(Skin->GetMorphTargets().IsEmpty())return;
        Morph(Target,*FString::Printf(TEXT("Face%d"),1+P[Face]),1.f);
        for(int I=Width;I<Fields;++I)if(P[I]!=0)Morph(Target,ThamesAtelier102::Morph(I),P.Weight(I));
        Target->MarkRenderDynamicDataDirty();
    }
}

void FThamesCast102::Queue(const FThamesSitter102& Person,bool Eye)
{
    using namespace StrandCast102;
    if(bIssued&&Eye==bForEye&&Requested==Person)return;
    Requested=Person;bIssued=true;bForEye=Eye;
    FString List[Count];Names(Person,Eye,List);
    TArray<FSoftObjectPath> Needed;
    uint32 Key=Eye?61639u:429100u;
    for(const FString& S:List){
        Key=HashCombineFast(Key,GetTypeHash(S));if(S.Len())Needed.Add(Path(S));
    }
    Key=HashCombineFast(Key,GetTypeHash(Textile(Person)));
    if(Key==MeshKey&&((Ready()&&Hold)||Pending.IsValid()))return;
    MeshKey=Key;
    Needed.Add(Path(Textile(Person)));
    // Release our reference only; global asset manager and other riders may
    // have independent outstanding work on exactly these pieces.
    Pending=UAssetManager::GetStreamableManager().RequestAsyncLoad(Needed,FStreamableDelegate(),FStreamableManager::AsyncLoadHighPriority);
}

bool FThamesCast102::Fit(AActor* Owner,const FThamesSitter102& Person,bool Eye,bool Rival)
{
    using namespace StrandCast102;
    if(!Owner)return false;
    Queue(Person,Eye);
    if(!Pending.IsValid()&&Ready()&&Person==Last&&bView==Eye)return true;
    if(Pending&& !Pending->HasLoadCompleted())return false;
    const bool SameCut=!Pending&&Ready();
    if(!SameCut)
    {
        FString List[Count];Names(Person,Eye,List);
        USkeletalMesh* Bodies[Count]={};
        for(int I=0;I<Count;++I)if(!List[I].IsEmpty()){
            Bodies[I]=Cast<USkeletalMesh>(Path(List[I]).ResolveObject());
            // Streaming can complete before editor skinned data. Accessing
            // the ref pose mid-tick would synchronously finish the compiler
            // from inside Fit and re-enter component registration.
            if(Bodies[I]&&Bodies[I]->IsCompiling())return false;
            if(!Bodies[I]||!Valid(*Bodies[I])){
                if(bIssued){UE_LOG(LogTemp,Warning,TEXT("Strand load %s rejected"),*List[I]);bIssued=false;}
                return false;
            }
        }
        const bool Fresh=!Ready()||Current[0]!=List[0];
        if(Fresh)for(int I=1;I<Count;++I)if(Parts[I].IsValid())Parts[I]->SetLeaderPoseComponent(nullptr);
        for(int I=0;I<Count;++I){
            auto* Model=Bodies[I];auto* C=Parts[I].Get();
            if(!Model){
                if(C&&Current[I].Len()){
                    C->SetVisibility(false);C->SetLeaderPoseComponent(nullptr);
                    C->ActiveMorphTargets.Reset();C->MorphTargetWeights.Reset();
                    C->EmptyOverrideMaterials();C->SetSkinnedAssetAndUpdate(nullptr);
                    for(auto& D:Dyes[I])D.Reset();
                }
                Current[I].Reset();continue;
            }
            const bool New=!C;
            if(New){
                C=NewObject<UPoseableMeshComponent>(Owner,NAME_None,RF_Transient);
                C->SetMobility(EComponentMobility::Movable);
                C->SetCanEverAffectNavigation(false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                C->SetGenerateOverlapEvents(false);C->SetCastShadow(!Eye);
                C->SetLightingChannels(true,false,!Rival);
                C->SetVisibility(false);
                C->SetupAttachment(I>0?static_cast<USceneComponent*>(Leader()):Owner->GetRootComponent());
                C->bUseAttachParentBound=(I>0&&I!=Brolly);
                C->SetBoundsScale(I==0?1.18f:1.f);
                Parts[I]=C;
            }
            const bool Changed=New||Current[I]!=List[I];
            if(Changed){
                if(I>0&&!New)C->SetLeaderPoseComponent(nullptr);
                C->ActiveMorphTargets.Reset();C->MorphTargetWeights.Reset();
                C->EmptyOverrideMaterials();
                for(auto& D:Dyes[I])D.Reset();
                C->SetSkinnedAssetAndUpdate(Model);
                // Same bone count does not imply the same reference transforms.
                if(I==0)C->BoneSpaceTransforms=Model->GetRefSkeleton().GetRawRefBonePose();
                Current[I]=List[I];
            }
            if(New){C->RegisterComponent();C->SetComponentTickEnabled(false);}
            if(I>0&&(Changed||Fresh))C->SetLeaderPoseComponent(Leader(),true);
            if(Changed){
                for(int Mat=0;Mat<Model->GetMaterials().Num();++Mat){
                    FName Slot=Model->GetMaterials()[Mat].MaterialSlotName;
                    int Lane=Slot==TEXT("Skin")?0:Slot==TEXT("Weave")?1:2;
                    Dyes[I][Lane]=C->CreateDynamicMaterialInstance(Mat);
                }
            }
            if(C->IsVisible()!=(bShown&&I!=Brolly))C->SetVisibility(bShown&&I!=Brolly);
        }
        bFitted=true;bView=Eye;bStreet=Rival;
        Hold=MoveTemp(Pending);
    }
    Last=Person;
    Dye();
    return Ready();
}

void FThamesCast102::Dye()
{
    using namespace ThamesAtelier102;
    const auto& P=Last;
    const auto HairInk=Swatch(Hue,P[Hue]);
    const auto SkinBase=P.Female()?FLinearColor(.702f,.379f,.284f):FLinearColor(.659f,.33f,.221f);
    auto Blush=Swatch(Pigment,P[Pigment])/SkinBase;
    Blush.A=1.f;
    const FLinearColor Mottle(float(P[Beard]),P[Freckles]*.245f,P[Lips]*.122f);
    auto* HeadMap=Cast<UTexture2D>(StrandCast102::Path(StrandCast102::Textile(P)).ResolveObject());
    for(int Layer=0;Layer<Count;Layer++)
    {
        auto* C=Parts[Layer].Get();if(!C||!C->GetSkinnedAsset())continue;
        if(auto* M=Dyes[Layer][0].Get()){
            M->SetTextureParameterValue(TEXT("Atlas"),HeadMap);
            M->SetVectorParameterValue(TEXT("Blush"),Blush);
            M->SetVectorParameterValue(TEXT("Iris"),Swatch(Iris,P[Iris]));
            M->SetVectorParameterValue(TEXT("Tress"),HairInk);
            M->SetVectorParameterValue(TEXT("Mottle"),Mottle);
        }
        if(auto* M=Dyes[Layer][2].Get()){
            M->SetVectorParameterValue(TEXT("Tress"),Layer==Brows?HairInk*.86f+FLinearColor(.015f,.010f,.007f):HairInk);
        }
        if(auto* M=Dyes[Layer][1].Get()){
            const int Base=StrandCast102::DyeFor(P,Layer);
            const FLinearColor Wool=Swatch(OuterDye,Base);
            const bool Tech=Layer==Jacket&&((P[Shell]==3||P[Shell]==5)||(!P[Shell]&&P[Inner]==4));
            auto Binding=Wool*(Tech?.466f:.687f);
            auto Flax=Wool*1.32f;
            auto Trim=Swatch(OuterDye,P[StrandDye]);
            if(Tech){Flax=FMath::Lerp(Wool,Swatch(OuterDye,P[ShirtDye]),.21f);}
            if(Layer==Jacket&&P[Shell]==3&&P[Inner]==3)Flax=Swatch(OuterDye,P[ShirtDye])*.884f;
            if(Layer==Shoe){
                Binding=Wool*.632f;Flax=Swatch(OuterDye,P[Boots]==0?12:P[Boots]==4?P[StrandDye]:11);
            }
            if(Layer==Trouser&&P[Legs]==4)Flax=Trim*.72f;
            if(Layer==Inset||Layer==Jacket){
                if(P[Shell]==1&&Layer==Jacket)Binding=FMath::Lerp(Wool,Swatch(OuterDye,14),.39f);
                if(P[Shell]==2&&Layer==Jacket)Binding=FMath::Lerp(Wool,Swatch(OuterDye,11),.54f);
            }
            if(Layer==Brolly)Binding=Swatch(OuterDye,11);
            M->SetVectorParameterValue(TEXT("Wool"),Wool);
            M->SetVectorParameterValue(TEXT("Binding"),Binding);
            M->SetVectorParameterValue(TEXT("Flax"),Flax);
            M->SetVectorParameterValue(TEXT("Trim"),Trim);
            M->SetVectorParameterValue(TEXT("Tress"),HairInk);
        }
        if(Layer==Portrait||Layer==Brows||Layer==Locks||Layer==Scarf)
            StrandCast102::Sculpt(C,P);
    }
    LastLid=-1.f;
}
void FThamesCast102::Expression(float Lid,float Joy,float Mouth,float BrowValue,bool Force)
{
    if(!Ready()||bView)return;
    if(!Force&&FMath::Abs(Lid-LastLid)<.002f&&LastBlink<.066)return;
    LastLid=Lid;LastBlink=0.;
    auto* C=Leader();
    static const FName Keys[]={TEXT("SShutL"),TEXT("SShutR"),TEXT("SJoy"),TEXT("SLipsOpen"),TEXT("SSurprise")};
    StrandCast102::Morph(C,Keys[0],Lid);
    StrandCast102::Morph(C,Keys[1],FMath::Clamp(Lid*1.02f,0.f,1.f));
    StrandCast102::Morph(C,Keys[2],Joy);
    StrandCast102::Morph(C,Keys[3],Mouth);
    StrandCast102::Morph(C,Keys[4],BrowValue);
    // Beard strands and brows are a single piece sharing the underlying
    // face cage. A leader pose synchronises bones but not morph buffers.
    if(auto* BrowMesh=Parts[Brows].Get()){
        StrandCast102::Morph(BrowMesh,Keys[2],Joy);
        StrandCast102::Morph(BrowMesh,Keys[3],Mouth);
        StrandCast102::Morph(BrowMesh,Keys[4],BrowValue);
        BrowMesh->MarkRenderDynamicDataDirty();
    }
    C->MarkRenderDynamicDataDirty();
}
void FThamesCast102::Show(bool On)
{
    if(bShown==On)return;
    bShown=On;
    for(int I=0;I<Count;++I)if(auto* C=Parts[I].Get())C->SetVisibility(On&&I!=Brolly&&!Current[I].IsEmpty());
}
void FThamesCast102::Release()
{
    Pending.Reset();Hold.Reset();
    for(int I=Count-1;I>=0;--I){
        if(auto* C=Parts[I].Get())C->DestroyComponent();
        Parts[I].Reset();Current[I].Reset();
        for(auto& D:Dyes[I])D.Reset();
    }
    MeshKey=0;bIssued=bFitted=bView=bForEye=bShown=bLit=false;
}
void FThamesCast102::Shade(bool Studio)
{
    bLit=Studio;
    for(auto& Item:Parts)if(auto* C=Item.Get()){
        C->SetLightingChannels(!Studio,false,!bStreet);
        C->SetCastShadow(!bView&&!Studio);
        C->SetForcedLOD(Studio||bView?1:0);
    }
}
// Poseable drivers do not tick (the locomotion solver owns the pose). That also
// bypasses normal tick-time UpdateLODStatus. Only the other racers may use this
// switch. Face, lashes and clothes must change together. Hysteresis is in metres
// at a standard horizontal FOV. Both asset levels retain all expression channels.
void FThamesCast102::ProjectedDetail102(float EyeDistance)
{
    auto* C=Leader();
    if(!C||!bStreet||bView||bLit)return;
    const bool Far=C->GetForcedLOD()>1;
    const int32 Desired=(EyeDistance>(Far?1060.f:1420.f))?2:1;
    if(C->GetForcedLOD()!=Desired){
        for(auto& P:Parts)if(auto* K=P.Get())K->SetForcedLOD(Desired);
    }
    C->UpdateLODStatus();
}
void FThamesCast102::FinishPose()
{
    if(auto* C=Leader()){
        C->RefreshBoneTransforms(nullptr);
        C->RefreshFollowerComponents();
    }
}
bool FThamesCast102::WardrobeMatches()const
{
    if(!Ready())return false;
    FString Goal[Count];
    StrandCast102::Names(Last,bView,Goal);
    for(int I=0;I<Count;++I){
        auto* C=Parts[I].Get();
        auto* S=C?C->GetSkinnedAsset():nullptr;
        if(!S){if(!Goal[I].IsEmpty())return false;continue;}
        // A portrait/brow logical slot now resolves to Mould104/Old_SK_*.
        // Verify the exact loaded asset, not just the legacy short name.
        if(Goal[I].IsEmpty()||Current[I]!=Goal[I]||StrandCast102::Path(Goal[I]).ResolveObject()!=S)return false;
        if(I>0&&C->LeaderPoseComponent.Get()!=Leader())return false;
    }
    return true;
}

int FThamesCast102::Triangles()const
{
    int Result=0;
    for(auto& Item:Parts)if(auto* C=Item.Get())if(auto* S=C->GetSkinnedAsset())if(const auto* R=S->GetResourceForRendering())
    {
        int L=C->GetPredictedLODLevel();
        if(R->LODRenderData.IsValidIndex(L))for(auto& Sect:R->LODRenderData[L].RenderSections)Result+=Sect.NumTriangles;
    }
    return Result;
}
