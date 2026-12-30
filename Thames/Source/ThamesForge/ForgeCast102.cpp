// The Strand portrait shop. Only data from the private WS12 interchange is
// imported here. Skeleton atoms are identified by both order and bind hash.
#include "ForgeIO.h"
#include "ThamesStudioBind102.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "Animation/MorphTarget.h"
#include "AssetCompilingManager.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpression.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureObjectParameter.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionVertexNormalWS.h"
#include "Engine/Texture2D.h"
#include "MeshDescription.h"
#include "SkeletalMeshAttributes.h"
#include "ReferenceSkeleton.h"
#include "StaticToSkeletalMeshConverter.h"
#include "Rendering/SkeletalMeshModel.h"
#include "BoneWeights.h"
#include "Misc/FileHelper.h"
#include "ShaderCompiler.h"

namespace PortraitMill102
{
namespace B=ThamesStudio102;
using namespace Survey;
const FString Room(TEXT("/Game/Thames/People102/"));
const FString Trace(TEXT("build/Portrait102/atelier/"));
const TCHAR* Wools[]={TEXT("Skin"),TEXT("Weave"),TEXT("Silk")};

struct FReel
{
    TArray<uint8> Data;
    int32 Offset=0;
    const uint8* Take(int64 N)
    {
        if(N<0||N>Data.Num()-Offset)return nullptr;
        Offset+=N;
        return Data.GetData()+Offset-N;
    }
    uint32 Next(){uint32 V=0;if(const uint8* P=Take(4))FMemory::Memcpy(&V,P,4);return V;}
    bool Section(FMeshDescription& D,const FReferenceSkeleton& Ref,TArray<int32>& Slots,int32& Shapes)
    {
        const int32 NV=Next(),NF=Next(),NM=Next();
        if(NV<3||NV>500000||NF<1||NF>650000||NM<0||NM>128)return false;
        Shapes=NM;
        const uint8* P=Take(12*NV);
        const uint8* Bones=Take(4*NV);
        const uint8* W=Take(16*NV);
        const uint8* Tri=Take(12*NF);
        const uint8* N=Take(36*NF);
        const uint8* UV=Take(96*NF);
        const uint8* Face=Take(NF);
        if(!P||!Bones||!W||!Tri||!N||!UV||!Face)return false;
        FSkeletalMeshAttributes At(D);At.Register();
        At.Bones().Reset(Ref.GetRawBoneNum());
        for(int32 I=0;I<Ref.GetRawBoneNum();I++)
        {
            const FBoneID ID=At.CreateBone();
            At.GetBoneNames().Set(ID,Ref.GetRawRefBoneInfo()[I].Name);
            At.GetBoneParentIndices().Set(ID,Ref.GetRawRefBoneInfo()[I].ParentIndex);
            At.GetBonePoses().Set(ID,Ref.GetRawRefBonePose()[I]);
        }
        auto Pos=At.GetVertexPositions();
        auto Norm=At.GetVertexInstanceNormals();
        auto Tex=At.GetVertexInstanceUVs();
        auto Weights=At.GetVertexSkinWeights();
        Tex.SetNumChannels(4);
        bool Used[3]={};
        for(int32 I=0;I<NF;++I){if(Face[I]>=3)return false;Used[Face[I]]=true;}
        for(int32 Slot=0;Slot<3;Slot++)if(Used[Slot])Slots.AddUnique(Slot);
        FPolygonGroupID Group[3];
        for(int32 Slot:Slots)
        {
            Group[Slot]=D.CreatePolygonGroup();
            At.GetPolygonGroupMaterialSlotNames()[Group[Slot]]=FName(Wools[Slot]);
        }
        D.ReserveNewVertices(NV);D.ReserveNewVertexInstances(3*NF);D.ReserveNewTriangles(NF);
        D.ReserveNewEdges(2*NF);D.ReserveNewPolygons(NF);
        D.SuspendPolygonIndexing();D.SuspendPolygonGroupIndexing();D.SuspendEdgeIndexing();
        D.SuspendVertexInstanceIndexing();D.SuspendUVIndexing();
        for(int32 I=0;I<NV;++I)
        {
            FVertexID V=D.CreateVertex();FVector3f Q;
            FMemory::Memcpy(&Q,P+12*I,12);Pos[V]=Q;
            FBoneIndexType K[4]={};float H[4]={};FMemory::Memcpy(H,W+16*I,16);
            int32 Size=0;
            for(int32 J=0;J<4&&H[J]>0.f;++J)
            {
                if(Bones[4*I+J]>=Ref.GetRawBoneNum())return false;
                K[J]=Bones[4*I+J];++Size;
            }
            if(!Size||Q.ContainsNaN())return false;
            Weights.Set(V,UE::AnimationCore::FBoneWeights::Create(K,H,Size));
        }
        for(int32 I=0;I<NF;++I)
        {
            FVertexInstanceID C[3];
            for(int J=0;J<3;++J)
            {
                int32 L=3*I+J,V=0;FMemory::Memcpy(&V,Tri+4*L,4);
                if(V<0||V>=NV)return false;
                C[J]=D.CreateVertexInstance(FVertexID(V));
                FVector3f Q;FMemory::Memcpy(&Q,N+12*L,12);Norm[C[J]]=Q;
                for(int S=0;S<4;++S)
                {
                    FVector2f T;FMemory::Memcpy(&T,UV+8*(4*L+S),8);
                    Tex.Set(C[J],S,T);
                }
            }
            D.CreateTriangle(Group[Face[I]],MakeArrayView(C,3));
        }
        D.ResumeUVIndexing();D.ResumeVertexInstanceIndexing();D.ResumeEdgeIndexing();
        D.ResumePolygonGroupIndexing();D.ResumePolygonIndexing();
        for(int M=0;M<NM;++M)
        {
            const uint8* Key=Take(32);
            const int32 Num=Next();
            if(!Key||Key[31]||Num<1||Num>NV)return false;
            const FName Channel(ANSI_TO_TCHAR(reinterpret_cast<const ANSICHAR*>(Key)));
            const uint8* Index=Take(4*Num);
            const uint8* Delta=Take(12*Num);
            if(!Index||!Delta||!At.RegisterMorphTargetAttribute(Channel,false))return false;
            auto Move=At.GetVertexMorphPositionDelta(Channel);
            for(int I=0;I<Num;++I)
            {
                int32 V;FVector3f Q;
                FMemory::Memcpy(&V,Index+4*I,4);FMemory::Memcpy(&Q,Delta+12*I,12);
                if(V<0||V>=NV||Q.ContainsNaN())return false;
                Move[FVertexID(V)]=Q;
            }
        }
        return true;
    }
};

bool Build(const FString& Name,USkeleton* (&Rigs)[2],UMaterial* (&Mill)[3],bool bStreet104=false,bool bTailor104=false)
{
    FReel R;
    if(!FFileHelper::LoadFileToArray(R.Data,*File((bTailor104?FString(TEXT("build/City104/dresser/")):bStreet104?FString(TEXT("build/City104/locals/")):Trace)+Name+TEXT(".t102")))||R.Data.Num()<16)return false;
    if(FMemory::Memcmp(R.Take(4),"WS12",4))return false;
    const int32 Lods=R.Next(),Count=R.Next();const uint32 Hash=R.Next();
    const uint32 Fitted[2]={388861697u,2844941535u};
    const int G=Hash==(bTailor104?Fitted[1]:B::RigKey[1]);
    if(Count!=(bTailor104?123:B::Count)||Hash!=(bTailor104?Fitted[G]:B::RigKey[G])||Lods<1||Lods>4)return false;
    const FVector* Bind=B::Rest(G!=0);
    FReferenceSkeleton Ref;
    if(bTailor104){
        Ref=Rigs[G]->GetReferenceSkeleton();
        if(Ref.GetRawBoneNum()!=Count)return false;
    }else{
        FReferenceSkeletonModifier Edit(Ref,nullptr);
        for(int I=0;I<B::Count;++I)
        {
            const int J=B::Parent[I];
            const FName Label(B::Names[I]);
            Edit.Add(FMeshBoneInfo(Label,Label.ToString(),J),FTransform(Bind[I]-(J<0?FVector::ZeroVector:Bind[J])));
        }
    }
    FMeshDescription D[4],Initial[4];
    // No intermediate morphs built with the converter's coarse thresholds.
    const bool Fine=bTailor104||Name.StartsWith(TEXT("Brow"));
    TArray<const FMeshDescription*> Take;
    TArray<int32> Slots;
    int Morph[4]={};
    for(int J=0;J<Lods;++J)
    {
        if(!R.Section(D[J],Ref,Slots,Morph[J]))return false;
        if(Fine){
            Initial[J]=D[J];
            FSkeletalMeshAttributes A(Initial[J]);
            for(FName K:A.GetMorphTargetNames())if(!A.UnregisterMorphTargetAttribute(K))return false;
        }
        Take.Add(Fine?&Initial[J]:&D[J]);
    }
    if(R.Offset!=R.Data.Num())return false;
    R.Data.Empty();
    const FString Output=(bTailor104?FString(TEXT("/Game/Thames/Threads104/")):bStreet104?FString(TEXT("/Game/Thames/CityLife104/")):Room)+TEXT("SK_")+Name;
    if(FPackageName::DoesPackageExist(Output))
    {
        UE_LOG(LogThamesForge,Error,TEXT("Stage the older %s separately first."),*Name);return false;
    }
    USkeleton* Rig=Rigs[G];
    USkeletalMesh* Mesh=Create<USkeletalMesh>(Output);
    TArray<FSkeletalMaterial> Materials;
    for(int32 S:Slots)
    {
        const FName Slot(Wools[S]);
        Materials.Emplace(Mill[S],true,false,Slot,Slot);
    }
    FStaticToSkeletalMeshConverter::FInitializationParams Params;
    Params.Materials=Materials;Params.bRecomputeNormals=false;Params.bRecomputeTangents=true;
    if(!FStaticToSkeletalMeshConverter::InitializeSkeletalMeshFromMeshDescriptions(Mesh,Take,Ref,Params))return false;
    FAssetCompilingManager::Get().FinishAllCompilation();
    Mesh->PreEditChange(nullptr);
    Mesh->SetSkeleton(Rig);
    if(!bStreet104&&!bTailor104&&!Rig->MergeAllBonesToBoneTree(Mesh,false))return false;
    const bool Face=Name.StartsWith(TEXT("Portrait"));
    if(Face)Rig->SetPreviewMesh(Mesh);
    for(int I=0;I<Lods;++I)
    {
        auto* L=Mesh->GetLODInfo(I);if(!L)return false;
        L->BuildSettings.bUseFullPrecisionUVs=true;
        L->BuildSettings.bUseHighPrecisionTangentBasis=Face;
        L->BuildSettings.bRemoveDegenerates=false;
        L->BuildSettings.MorphThresholdPosition=0.00006f;
        L->ScreenSize.Default=bStreet104?(I==0?1.f:I==1?.205f:.071f):(I==0?1.f:I==1?(Face?.40f:.33f):.135f);
        L->LODHysteresis=.027f;
        if(Fine){
            if(!Mesh->CreateMeshDescription(I,MoveTemp(D[I]))||!Mesh->CommitMeshDescription(I))return false;
        }
    }
    Mesh->SetPositiveBoundsExtension(FVector(31,65,24));
    Mesh->SetNegativeBoundsExtension(FVector(31,63,12));
    Mesh->CalculateInvRefMatrices();Mesh->PostEditChange();
    FAssetCompilingManager::Get().FinishAllCompilation();
    const auto& LOD=Mesh->GetImportedModel()->LODModels[0];
    int32 Good=0,Low=0;
    for(UMorphTarget* M:Mesh->GetMorphTargets())
    {
        if(!M||M->GetOuter()!=Mesh||!IsValid(M)||M->HasAnyFlags(RF_Transient)){
            UE_LOG(LogThamesForge,Error,TEXT("Bad morph %s in %s"),*GetNameSafe(M),*Name);
            return false;
        }
        if(M->HasDataForLOD(0))++Good;
        if(M->HasDataForLOD(1))++Low;
    }
    UE_LOG(LogThamesForge,Display,TEXT("Atelier | %s | %d lods | %d vertices | %d tris | %d slots | %d UV sets | %d/%d shapes | %d/%d lower | %d joints"),
        *Name,Lods,LOD.NumVertices,int32(LOD.IndexBuffer.Num()/3),LOD.Sections.Num(),LOD.NumTexCoords,Good,Morph[0],Low,Morph[1],Rig->GetReferenceSkeleton().GetRawBoneNum());
    if(LOD.Sections.IsEmpty()||LOD.NumTexCoords<4||Rig->GetReferenceSkeleton().GetRawBoneNum()!=Count||Good!=Morph[0]||Low!=Morph[1])return false;
    return Save(Mesh);
}

UTexture2D* Loom(const FString& Name,int Resolution,bool Colour)
{
    TArray<uint8> Raw;
    if(!FFileHelper::LoadFileToArray(Raw,*File(Trace+Name+TEXT(".bgra")))||Raw.Num()!=4*Resolution*Resolution)return nullptr;
    UTexture2D* T=Create<UTexture2D>(Room+TEXT("T_")+Name);
    T->PreEditChange(nullptr);
    T->Source.Init(Resolution,Resolution,1,1,TSF_BGRA8,Raw.GetData());
    T->SRGB=Colour;
    T->CompressionSettings=Colour?TC_BC7:TC_Masks;
    T->MaxTextureSize=Resolution;
    T->MipGenSettings=TMGS_SimpleAverage;
    T->LODGroup=TEXTUREGROUP_Character;
    T->NeverStream=true;
    T->Filter=TF_Default;
    T->PostEditChange();
    FAssetCompilingManager::Get().FinishAllCompilation();
    return Save(T)?T:nullptr;
}

UMaterial* Dye(int Lane,UTexture2D* Atlas,UTexture2D* Grain)
{
    const FString Title(Wools[Lane]);
    UMaterial* Mat=Create<UMaterial>(Room+TEXT("M_")+Title);
    FString Text;
    if(!FFileHelper::LoadFileToString(Text,*File(TEXT("stages/102-people/")+Title+TEXT(".usf"))))return nullptr;
    Mat->PreEditChange(nullptr);
    UMaterialEditingLibrary::DeleteAllMaterialExpressions(Mat);
    Mat->MaterialDomain=MD_Surface;
    Mat->SetShadingModel(MSM_DefaultLit);
    Mat->BlendMode=(Lane==2?BLEND_Masked:BLEND_Opaque);
    Mat->TwoSided=Lane!=0;Mat->OpacityMaskClipValue=.414f;
    Mat->bTangentSpaceNormal=true;
    Mat->SetUsageByFlag(MATUSAGE_SkeletalMesh,true);
    Mat->SetUsageByFlag(MATUSAGE_MorphTargets,true);
    Mat->bAutomaticallySetUsageInEditor=true;
    auto* C=CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(Mat,UMaterialExpressionCustom::StaticClass(),-495,50));
    C->Inputs.Empty();C->AdditionalOutputs.Empty();
    C->OutputType=CMOT_Float3;
    C->Description=TEXT("Atelier | ")+Title;
    C->Code=Text;
    int Y=-885;
    auto Node=[&](UClass* K,FName Key)
    {
        auto* S=UMaterialEditingLibrary::CreateMaterialExpression(Mat,K,-962,Y);
        Y+=170;
        auto& P=C->Inputs.AddDefaulted_GetRef();P.InputName=Key;P.Input.Connect(0,S);return S;
    };
    for(int I=0;I<4;++I)
    {
        auto* T=CastChecked<UMaterialExpressionTextureCoordinate>(Node(UMaterialExpressionTextureCoordinate::StaticClass(),FName(*FString::Printf(TEXT("V%d"),I))));
        T->CoordinateIndex=I;
    }
    auto Ink=[&](FName Label,float X,float G,float Z)
    {
        auto* V=CastChecked<UMaterialExpressionVectorParameter>(Node(UMaterialExpressionVectorParameter::StaticClass(),Label));
        V->ParameterName=Label;V->DefaultValue=FLinearColor(X,G,Z,1.f);
    };
    auto Cloth=[&](FName Label,UTexture2D* T)
    {
        auto* V=CastChecked<UMaterialExpressionTextureObjectParameter>(Node(UMaterialExpressionTextureObjectParameter::StaticClass(),Label));
        V->Texture=T;V->ParameterName=Label;V->SamplerType=T->SRGB?SAMPLERTYPE_Color:SAMPLERTYPE_Masks;
    };
    if(Atlas)Cloth(TEXT("Atlas"),Atlas);
    if(Grain)Cloth(TEXT("Grain"),Grain);
    Ink(TEXT("Tress"),.027f,.016f,.01f);
    if(Lane==0)
    {
        Ink(TEXT("Blush"),1.f,.95f,.91f);
        Ink(TEXT("Iris"),.115f,.048f,.012f);
        Ink(TEXT("Mottle"),0.f,.3f,.1f);
    }
    if(Lane==1)
    {
        Ink(TEXT("Wool"),.027f,.054f,.084f);
        Ink(TEXT("Binding"),.074f,.097f,.127f);
        Ink(TEXT("Flax"),.50f,.397f,.249f);
        Ink(TEXT("Trim"),.278f,.139f,.064f);
    }
    auto Add=[&](FName Key,ECustomMaterialOutputType Type)
    {
        auto& W=C->AdditionalOutputs.AddDefaulted_GetRef();W.OutputName=Key;W.OutputType=Type;
    };
    Add(TEXT("Rgh"),CMOT_Float1);Add(TEXT("Gloss"),CMOT_Float1);Add(TEXT("Metal"),CMOT_Float1);
    Add(TEXT("ThreadN"),CMOT_Float3);Add(TEXT("Bounce"),CMOT_Float3);Add(TEXT("Cavity"),CMOT_Float1);
    if(Lane==2)Add(TEXT("Cut"),CMOT_Float1);
    C->RebuildOutputs();
    auto Out=[&](EMaterialProperty P,int K){Mat->GetExpressionInputForProperty(P)->Connect(K,C);};
    Out(MP_BaseColor,0);Out(MP_Roughness,1);Out(MP_Specular,2);Out(MP_Metallic,3);
    Out(MP_Normal,4);Out(MP_EmissiveColor,5);Out(MP_AmbientOcclusion,6);
    if(Lane==2)Out(MP_OpacityMask,7);
    Mat->PostEditChange();
    return Save(Mat)?Mat:nullptr;
}
}

#include "ForgeSculpt104.inl"
bool Survey::BakePortrait102()
{
    if(FParse::Param(*Options,TEXT("Sculpt104")))return CastMill104::Make();
    using namespace PortraitMill102;
    if(FParse::Param(*Options,TEXT("Tailor104"))){
        // Reuse the production residents' own skeleton and bind transforms.
        // The shared skeleton/animation packages are deliberately never saved.
        const FString Bank(TEXT("/Game/Thames/People183/"));
        USkeleton* Rigs[2]={Get<USkeleton>(Bank+TEXT("SKEL_M")),Get<USkeleton>(Bank+TEXT("SKEL_F"))};
        UMaterial* Colours[3]={};
        for(int I=0;I<3;++I)Colours[I]=Get<UMaterial>(Bank+TEXT("M_")+FString(Wools[I]));
        if(!Rigs[0]||!Rigs[1]||!Colours[0]||!Colours[1]||!Colours[2])return false;
        TArray<FString> List;
        if(!FFileHelper::LoadFileToStringArray(List,*File(TEXT("build/City104/dresser/tailor.lst")))||List.Num()!=100)return false;
        TSet<FString> Done;
        const bool Inspect=FParse::Param(*Options,TEXT("ReadTailor104"));
        for(FString N:List){
            N.TrimStartAndEndInline();
            if(N.IsEmpty()||N.Len()>20||Done.Contains(N))return false;
            for(TCHAR C:N)if(!FChar::IsAlnum(C))return false;
            Done.Add(N);
            const FString Dest=TEXT("/Game/Thames/Threads104/SK_")+N;
            if(!FPackageName::DoesPackageExist(Dest)){
                if(Inspect||!PortraitMill102::Build(N,Rigs,Colours,false,true)){
                    UE_LOG(LogThamesForge,Error,TEXT("Wardrobe construction failed at %s"),*N);return false;
                }
            }
            auto* Garment=Get<USkeletalMesh>(Dest);
            const bool Female=N.Contains(TEXT("F"),ESearchCase::CaseSensitive);
            FAssetCompilingManager::Get().FinishAllCompilation();
            if(!Garment||Garment->GetLODNum()!=2||Garment->GetMaterials().IsEmpty()||
               Garment->GetRefSkeleton().GetRawBoneNum()!=123||Garment->GetSkeleton()!=Rigs[Female?1:0]){
                UE_LOG(LogThamesForge,Error,TEXT("Wardrobe readback failed at %s"),*N);return false;
            }
            UE_LOG(LogThamesForge,Display,TEXT("Thread104 %s lods=2 joints=123 read=%d"),*N,int(Inspect));
        }
        return Done.Num()==100;
    }
    if(FParse::Param(*Options,TEXT("Street104"))){
        // The street cast shares the mature 102 topology, not the eight user choices.
        // Never save or re-register the existing player rigs here.
        USkeleton* Rigs[2]={Get<USkeleton>(Room+TEXT("SKEL_M")),Get<USkeleton>(Room+TEXT("SKEL_F"))};
        UMaterial* Weaves[3]={};
        for(int I=0;I<3;++I)Weaves[I]=Get<UMaterial>(Room+TEXT("M_")+FString(Wools[I]));
        if(!Rigs[0]||!Rigs[1]||!Weaves[0]||!Weaves[1]||!Weaves[2])return false;
        TArray<FString> List;FString Lines;
        if(!FFileHelper::LoadFileToString(Lines,*File(TEXT("build/City104/locals/locals.lst"))))return false;
        Lines.ParseIntoArrayLines(List,true);
        if(List.Num()!=20)return false;
        const bool Inspect=FParse::Param(*Options,TEXT("Verify102"));
        int32 N=0;
        for(FString Name:List){
            Name.TrimStartAndEndInline();
            if(Name!=FString::Printf(TEXT("Local%02d"),N++))return false;
            const FString Dest=TEXT("/Game/Thames/CityLife104/SK_")+Name;
            if(!FPackageName::DoesPackageExist(Dest)){
                if(Inspect||!PortraitMill102::Build(Name,Rigs,Weaves,true))return false;
            }
            auto* Local=Get<USkeletalMesh>(Dest);
            if(!Local)return false;
            FAssetCompilingManager::Get().FinishAllCompilation();
            if(Local->GetLODNum()!=3||Local->GetMaterials().Num()!=3||
                Local->GetRefSkeleton().GetRawBoneNum()!=B::Count||Local->GetSkeleton()!=Rigs[(N-1)%2])return false;
            UE_LOG(LogThamesForge,Display,TEXT("Local104 %s lods=3 read=%d"),*Name,int(Inspect));
        }
        return true;
    }
    if(FParse::Param(*Options,TEXT("Verify102"))){
        TArray<FString> Names;
        FString Lines;
        if(!FFileHelper::LoadFileToString(Lines,*File(Trace+TEXT("verify.lst"))))return false;
        Lines.ParseIntoArrayLines(Names,true);
        for(auto& Name:Names){
            Name.TrimStartAndEndInline();
            if(Name.IsEmpty()||Name.Len()>72)return false;
            for(const auto C:Name)if(!FChar::IsAlnum(C)&&C!='_')return false;
            UE_LOG(LogThamesForge,Display,TEXT("Readback %s"),*Name);
            auto* S=Get<USkeletalMesh>(Room+TEXT("SK_")+Name);
            if(!S)return false;
            FAssetCompilingManager::Get().FinishAllCompilation();
            int Ok=0;
            for(UMorphTarget* M:S->GetMorphTargets()){
                if(!M||M->GetOuter()!=S||!M->HasDataForLOD(0))return false;
                ++Ok;
            }
            UE_LOG(LogThamesForge,Display,TEXT("Verified %s : %d / %d"),*Name,S->GetRefSkeleton().GetRawBoneNum(),Ok);
        }
        return Names.Num()>0;
    }
    UMaterial* Mills[3]={};
    if(FParse::Param(*Options,TEXT("Spool")))
    {
        UTexture2D* A=Loom(TEXT("SpitalM"),2048,true);
        UTexture2D* F=Loom(TEXT("SpitalF"),2048,true);
        for(int32 Index=0;Index<6;Index++){
            FString Plate=FString::Printf(TEXT("Study%s%d"),Index<3?TEXT("M"):TEXT("F"),Index%3);
            if(!Loom(Plate,2048,true))return false;
        }
        UTexture2D* Noise=Loom(TEXT("Needles"),1024,false);
        UTexture2D* Lace=Loom(TEXT("Plait"),1024,false);
        if(!A||!F||!Noise||!Lace)return false;
        Mills[0]=Dye(0,A,Noise);Mills[1]=Dye(1,nullptr,Noise);Mills[2]=Dye(2,nullptr,Lace);
        if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
    }
    else for(int I=0;I<3;++I)Mills[I]=Get<UMaterial>(Room+TEXT("M_")+FString(Wools[I]));
    for(auto* M:Mills)if(!M)return false;
    if(FParse::Param(*Options,TEXT("DyeOnly")))return true;
    USkeleton* Rigs[2]={Create<USkeleton>(Room+TEXT("SKEL_M")),Create<USkeleton>(Room+TEXT("SKEL_F"))};
    TArray<FString> Names;
    FString Lines;
    if(!FFileHelper::LoadFileToString(Lines,*File(Trace+TEXT("spool.lst"))))return false;
    Lines.ParseIntoArrayLines(Names,true);
    for(auto& Name:Names)
    {
        Name.TrimStartAndEndInline();
        if(Name.IsEmpty()||Name.Len()>72)return false;
        for(const auto C:Name)if(!FChar::IsAlnum(C)&&C!='_')return false;
        if(!PortraitMill102::Build(Name,Rigs,Mills))
        {
            UE_LOG(LogThamesForge,Error,TEXT("Atelier stopped on %s"),*Name);
            return false;
        }
    }
    return Names.Num()>0&&Save(Rigs[0])&&Save(Rigs[1]);
}
