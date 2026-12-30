#include "ForgeIO.h"
#include "ThamesRigBind.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "AssetCompilingManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpression.h"
#include "MeshDescription.h"
#include "SkeletalMeshAttributes.h"
#include "ReferenceSkeleton.h"
#include "StaticToSkeletalMeshConverter.h"
#include "Rendering/SkeletalMeshModel.h"
#include "BoneWeights.h"
#include "Misc/FileHelper.h"

#include "Materials/MaterialExpressionCustom.h"
// New cloth and replaceable silhouettes on the original Traveller88 skeleton.
// Neither source packages nor the original clothes are resaved by this pass.
static bool FitCoat99(int Garment99,USkeleton* Rig,UMaterial* Mat)
{
    using namespace Survey;
    namespace B=ThamesRig88;
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*File(FString::Printf(TEXT("build/atelier99/suit%d.bin"),Garment99))) || Bytes.Num()<16)return false;
    const uint8* Start=Bytes.GetData();
    int32 NV=0, NF=0;
    uint32 Key=0;
    FMemory::Memcpy(&NV,Start+4,4);FMemory::Memcpy(&NF,Start+8,4);FMemory::Memcpy(&Key,Start+12,4);
    if(FMemory::Memcmp(Start,"RIG8",4)||Key!=B::Signature||NV<1||NF<1||16+32LL*NV+120LL*NF!=Bytes.Num())return false;
    const uint8* Points=Start+16;
    const uint8* Bones=Points+12*NV;
    const uint8* Influences=Bones+4*NV;
    const uint8* Triangles=Influences+16*NV;
    const uint8* Normals=Triangles+12*NF;
    const uint8* UV=Normals+36*NF;
    const FString Dir=TEXT("/Game/Thames/Traveller88/");
    const FString MeshPath=Dir+FString::Printf(TEXT("SK_Tailored99_%d"),Garment99);
    if(FPackageName::DoesPackageExist(MeshPath))return false;
    FReferenceSkeleton Reference;
    {
        FReferenceSkeletonModifier Edit(Reference,nullptr);
        for(int32 I=0;I<B::Count;++I)
        {
            const int32 ParentIndex=B::Parent[I];
            const FName Name(B::Names[I]);
            Edit.Add(FMeshBoneInfo(Name,Name.ToString(),ParentIndex),FTransform(B::Bind[I]-(ParentIndex<0?FVector::ZeroVector:B::Bind[ParentIndex])));
        }
    }

    FMeshDescription Desc;
    FSkeletalMeshAttributes At(Desc);At.Register();
    At.Bones().Reset(B::Count);
    for(int32 I=0;I<B::Count;++I)
    {
        const FBoneID ID=At.CreateBone();
        At.GetBoneNames().Set(ID,Reference.GetRawRefBoneInfo()[I].Name);
        At.GetBoneParentIndices().Set(ID,B::Parent[I]);
        At.GetBonePoses().Set(ID,Reference.GetRawRefBonePose()[I]);
    }
    auto Pos=At.GetVertexPositions();
    auto Norm=At.GetVertexInstanceNormals();
    auto Tex=At.GetVertexInstanceUVs();
    auto Skin=At.GetVertexSkinWeights();
    Tex.SetNumChannels(3);
    const FName Slot(TEXT("Avatar"));
    const FPolygonGroupID Group=Desc.CreatePolygonGroup();
    At.GetPolygonGroupMaterialSlotNames()[Group]=Slot;
    Desc.ReserveNewVertices(NV);Desc.ReserveNewVertexInstances(3*NF);
    Desc.ReserveNewTriangles(NF);Desc.ReserveNewEdges(2*NF);Desc.ReserveNewPolygons(NF);
    Desc.SuspendPolygonIndexing();Desc.SuspendPolygonGroupIndexing();
    Desc.SuspendEdgeIndexing();Desc.SuspendVertexInstanceIndexing();Desc.SuspendUVIndexing();
    for(int32 I=0;I<NV;++I)
    {
        FVertexID Vert=Desc.CreateVertex();
        FVector3f XYZ;
        FMemory::Memcpy(&XYZ,Points+12*I,12);Pos[Vert]=XYZ;
        FBoneIndexType Indices[4]={};float Weights[4]={};
        FMemory::Memcpy(Weights,Influences+16*I,16);
        int32 Size=0;
        for(int32 J=0;J<4&&Weights[J]>0.f;++J)
        {
            if(Bones[I*4+J]>=int32(B::Count))return false;
            Indices[J]=Bones[I*4+J];++Size;
        }
        if(!Size)return false;
        Skin.Set(Vert,UE::AnimationCore::FBoneWeights::Create(Indices,Weights,Size));
    }
    for(int32 I=0;I<NF;++I)
    {
        FVertexInstanceID Corners[3];
        for(int32 J=0;J<3;++J)
        {
            const int32 W=3*I+J;
            int32 Id=0;FMemory::Memcpy(&Id,Triangles+4*W,4);
            if(Id<0||Id>=NV)return false;
            const FVertexInstanceID VI=Desc.CreateVertexInstance(FVertexID(Id));
            Corners[J]=VI;
            FVector3f N;FMemory::Memcpy(&N,Normals+12*W,12);Norm[VI]=N;
            for(int32 K=0;K<3;++K)
            {
                FVector2f Coord;FMemory::Memcpy(&Coord,UV+8*(W+3*K*NF),8);
                Tex.Set(VI,K,Coord);
            }
        }
        Desc.CreateTriangle(Group,MakeArrayView(Corners,3));
    }
    Desc.ResumeUVIndexing();Desc.ResumeVertexInstanceIndexing();Desc.ResumeEdgeIndexing();
    Desc.ResumePolygonGroupIndexing();Desc.ResumePolygonIndexing();

    USkeletalMesh* Body=Create<USkeletalMesh>(MeshPath);
    TArray<FSkeletalMaterial> Materials;
    Materials.Emplace(Mat,true,false,Slot,Slot);
    TArray<const FMeshDescription*> Descs={&Desc};
    FStaticToSkeletalMeshConverter::FInitializationParams Params;
    Params.Materials=Materials;
    Params.bRecomputeNormals=false;Params.bRecomputeTangents=true;
    if(!FStaticToSkeletalMeshConverter::InitializeSkeletalMeshFromMeshDescriptions(Body,Descs,Reference,Params))return false;
    FAssetCompilingManager::Get().FinishAllCompilation();
    Body->PreEditChange(nullptr);
    Body->SetSkeleton(Rig);

    Body->GetLODInfo(0)->BuildSettings.bUseFullPrecisionUVs=true;
    Body->SetPositiveBoundsExtension(FVector(15,60,16));
    Body->SetNegativeBoundsExtension(FVector(15,53,8));
    Body->CalculateInvRefMatrices();
    Body->PostEditChange();
    FAssetCompilingManager::Get().FinishAllCompilation();
    const auto& LOD=Body->GetImportedModel()->LODModels[0];
    UE_LOG(LogThamesForge,Display,TEXT("Tailoring99 | %d joints | %d vertices | %d triangles | %d section(s) | %d UV | key=%u"),
        Rig->GetReferenceSkeleton().GetRawBoneNum(),NV,NF,LOD.Sections.Num(),LOD.NumTexCoords,Key);
    if(LOD.Sections.Num()!=1||LOD.NumTexCoords<3||Rig->GetReferenceSkeleton().GetRawBoneNum()!=int32(B::Count))return false;
    return Save(Body);
}

bool Survey::BakeCollection99()
{
    const FString Dir=TEXT("/Game/Thames/Traveller88/"),Path=Dir+TEXT("M_Woven99");
    auto* Rig=Get<USkeleton>(Dir+TEXT("SKEL_Traveller88"));
    auto* Original=Get<UMaterial>(Dir+TEXT("M_Traveller88"));
    if(!Rig||!Original||FPackageName::DoesPackageExist(Path))return false;
    FString Shading;
    if(!FFileHelper::LoadFileToString(Shading,*File(TEXT("scripts/shaders/Woven99.hlsl"))))return false;
    UPackage* Package=CreatePackage(*Path);
    Package->FullyLoad();
    UMaterial* Mat=DuplicateObject<UMaterial>(Original,Package,TEXT("M_Woven99"));
    if(!Mat)return false;
    Mat->SetFlags(RF_Public|RF_Standalone|RF_Transactional);
    FAssetRegistryModule::AssetCreated(Mat);Mat->PreEditChange(nullptr);
    int32 Matched=0;
    for(UMaterialExpression* Expr:Mat->GetExpressions()){
        auto* Custom=Cast<UMaterialExpressionCustom>(Expr);
        if(!Custom||!Custom->Code.Contains(TEXT("col=float3(.341,.277,.181);")))continue;
        const FString Needle=TEXT("if(thId<5.||thId==24.||thId==28.)");
        const FString Patch=Shading+TEXT("\nelse ")+Needle;
        Matched+=Custom->Code.ReplaceInline(*Needle,*Patch,ESearchCase::CaseSensitive);
    }
    if(Matched<1)return false;
    Mat->PostEditChange();
    if(!Save(Mat))return false;
    for(int32 I=1;I<=6;++I)if(!FitCoat99(I,Rig,Mat))return false;
    UE_LOG(LogThamesForge,Display,TEXT("WOVEN99_OK six complete silhouettes on original skeleton"));
    return true;
}
