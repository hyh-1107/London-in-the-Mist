#include "ForgeIO.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "StaticMeshResources.h"
#include "PhysicsEngine/BodySetup.h"
#include "AssetCompilingManager.h"
#include "RenderingThread.h"
#include "Misc/ScopedSlowTask.h"
#include "HAL/PlatformMemory.h"

namespace Survey
{
static constexpr uint32 MeshMagic=0x34534d54;  // TMS4
struct FGeo
{
    FString Id,Path;
    FDoc Def;
    UStaticMesh* Mesh=nullptr;
    int32 NV=0,NF=0,Channels=0;
    bool bWalk=false,bNanite=false,bDF=false,bProxy=false;
    bool ReadFile(int32 Lod=0)
    {
        TArray<uint8> Bytes;
        const FString PathBin=File(TEXT("build/mesh/")+Id+TEXT(".bin"));
        if(!FFileHelper::LoadFileToArray(Bytes,*PathBin)||Bytes.Num()<16)return false;
        const uint32* H=reinterpret_cast<const uint32*>(Bytes.GetData());
        if(H[0]!=MeshMagic)return false;
        NV=H[1];NF=H[2];Channels=H[3];bWalk=Def->GetBoolField(TEXT("collision"));
        bNanite=Def->GetBoolField(TEXT("nanite"));bDF=Def->GetBoolField(TEXT("distance"));
        bProxy=Def->GetBoolField(TEXT("proxy"));
        const int32 Wedges=3*NF;
        if(NV<=0||NF<=0||Channels>3||Channels<0||NF!=Def->GetIntegerField(TEXT("triangles"))||
           Bytes.Num()!=16LL+NV*12LL+Wedges*(4LL+(bWalk?0LL:6LL+Channels*8LL)))return false;
        const FVector3f* Points=reinterpret_cast<const FVector3f*>(&H[4]);
        const int32* Indices=reinterpret_cast<const int32*>(Points+NV);
        const int16* Normals=reinterpret_cast<const int16*>(Indices+Wedges);
        const uint8* UVBytes=reinterpret_cast<const uint8*>(Normals)+(bWalk?0:Wedges*6);
        const bool bJoinery=Def->HasTypedField<EJson::Object>(TEXT("joineryLod"));
        const bool bAuthored=Lod==0&&(bJoinery||Def->HasTypedField<EJson::Object>(TEXT("bladeLod")));
        if(!Lod)
        {
        Mesh=Create<UStaticMesh>(Path);
        if(!Mesh)return false;
        Mesh->SetNumSourceModels(bAuthored?2:1);
        Mesh->SetLightingGuid();
        Mesh->SetLightMapCoordinateIndex(0);
        Mesh->SetLightMapResolution(8);
        Mesh->bAllowCPUAccess=false;
        Mesh->bSupportUniformlyDistributedSampling=false;
        Mesh->bGenerateMeshDistanceField=bDF;
        auto& S=Mesh->GetSourceModel(0).BuildSettings;
        S.bRecomputeNormals=bWalk;
        S.bRecomputeTangents=true;
        S.bUseMikkTSpace=false;
        S.bGenerateLightmapUVs=false;
        S.bUseHighPrecisionTangentBasis=false;
        S.bUseFullPrecisionUVs=!bWalk;
        S.bRemoveDegenerates=true;
        S.bBuildReversedIndexBuffer=false;
        S.DistanceFieldResolutionScale=bDF?.625f:0.f;
        S.bGenerateDistanceFieldAsIfTwoSided=false;
        auto& N=Mesh->GetNaniteSettings();
        N.bEnabled=bNanite;
        if(bNanite)
        {
            N.PositionPrecision=3;
            N.bExplicitTangents=false;
            bool bLeaves=false;
            if(Def->TryGetBoolField(TEXT("leaves"),bLeaves)&&bLeaves)
                N.ShapePreservation=ENaniteShapePreservation::PreserveArea;
            // Proxy UV1.x is a palette lookup, not a continuous coordinate.
            // Do not invent a new material index when simplifying a cluster.
            N.bLerpUVs=!bProxy;
            N.KeepPercentTriangles=1;
            N.FallbackTarget=ENaniteFallbackTarget::PercentTriangles;
            N.FallbackPercentTriangles=FMath::Clamp(2600.f/NF,.045f,.40f);
        }
        Mesh->GetStaticMaterials().Reset();
        Mesh->GetSectionInfoMap().Clear();
        Mesh->GetOriginalSectionInfoMap().Clear();
        if(bAuthored)
        {
            if(bWalk||bNanite||bDF||bProxy)return false;
            Mesh->SetAutoComputeLODScreenSize(false);
            Mesh->GetSourceModel(0).ScreenSize.Default=1.f;
            Mesh->GetSourceModel(1).BuildSettings=S;
            // SetNumSourceModels supplies a reduction from LOD0 by default.
            // Keep the exact authored mesh and its surface attributes.
            auto& Reduced=Mesh->GetSourceModel(1).ReductionSettings;
            Reduced.BaseLODModel=1;
            Reduced.PercentTriangles=1.f;
            Reduced.PercentVertices=1.f;
            Reduced.MaxDeviation=0.f;
            Mesh->GetSourceModel(1).ScreenSize.Default=float(Def->GetNumberField(bJoinery?TEXT("joineryScreen"):TEXT("bladeScreen")));
        }
        }
        FMeshDescription* D=Mesh->CreateMeshDescription(Lod);
        D->Empty();
        FStaticMeshAttributes A(*D);A.Register();
        auto Pos=A.GetVertexPositions();
        auto Norm=A.GetVertexInstanceNormals();
        auto Tex=A.GetVertexInstanceUVs();
        auto SlotNames=A.GetPolygonGroupMaterialSlotNames();
        Tex.SetNumChannels(FMath::Max(1,Channels));
        D->ReserveNewVertices(NV);
        D->ReserveNewVertexInstances(Wedges);
        D->ReserveNewTriangles(NF);
        D->ReserveNewEdges(FMath::Min(Wedges,2*NF+128));
        D->ReserveNewPolygons(NF);
        D->SuspendPolygonIndexing();
        D->SuspendPolygonGroupIndexing();
        D->SuspendEdgeIndexing();
        D->SuspendVertexInstanceIndexing();
        D->SuspendUVIndexing();
        for(int32 i=0;i<NV;++i)
        {
            const FVertexID V=D->CreateVertex();
            Pos[V]=Points[i];
        }
        int32 w=0;
        for(const FValue& Section:Def->GetArrayField(TEXT("materials")))
        {
            const FList& Slot=Section->AsArray();
            FString Type=Slot[0]->AsString();
            int32 Count=static_cast<int32>(Slot[1]->AsNumber());
            UMaterialInterface* M=bWalk?UMaterial::GetDefaultMaterial(MD_Surface):Get<UMaterialInterface>(FString(TEXT("/Game/Thames/Surfaces/M_"))+Type);
            if(!M||Count<1||w+Count*3>Wedges)return false;
            const FName Name(Type);
            int32 MaterialIndex=Lod?Mesh->GetMaterialIndex(Name):Mesh->GetStaticMaterials().Add(FStaticMaterial(M,Name,Name));
            if(MaterialIndex<0)return false;
            FMeshSectionInfo Info(MaterialIndex);Info.bEnableCollision=bWalk;Info.bCastShadow=!bWalk;
            Mesh->GetSectionInfoMap().Set(Lod,MaterialIndex,Info);
            Mesh->GetOriginalSectionInfoMap().Set(Lod,MaterialIndex,Info);
            FPolygonGroupID Group=D->CreatePolygonGroup();SlotNames[Group]=Name;
            for(int i=0;i<Count;i++)
            {
                FVertexInstanceID Corners[3];
                for(int k=0;k<3;k++,w++)
                {
                    const int idx=Indices[w];if(idx<0||idx>=NV)return false;
                    const FVertexInstanceID Instance=D->CreateVertexInstance(FVertexID(idx));
                    Corners[k]=Instance;
                    if(bWalk)
                    {
                        Tex.Set(Instance,0,FVector2f(k==1?1.f:0.f,k==2?1.f:0.f));
                    }
                    else
                    {
                        const int16* T=Normals+3*w;
                        Norm[Instance]=FVector3f(T[0]*(1.f/32767),T[1]*(1.f/32767),T[2]*(1.f/32767));
                        for(int32 c=0;c<Channels;++c)
                        {
                            FVector2f Q;
                            FMemory::Memcpy(&Q,UVBytes+8*(c*Wedges+w),8);
                            Tex.Set(Instance,c,Q);
                        }
                    }
                }
                D->CreateTriangle(Group,MakeArrayView(Corners,3));
            }
        }
        D->ResumeUVIndexing();
        D->ResumeVertexInstanceIndexing();
        D->ResumeEdgeIndexing();
        D->ResumePolygonGroupIndexing();
        D->ResumePolygonIndexing();
        if(w!=Wedges)return false;
        UStaticMesh::FCommitMeshDescriptionParams Commit;
        Commit.bUseHashAsGuid=true;
        Mesh->CommitMeshDescription(Lod,Commit);
        if(Lod)return true;
        if(bAuthored)
        {
            FGeo Detail;
            Detail.Mesh=Mesh;
            Detail.Def=Def->GetObjectField(bJoinery?TEXT("joineryLod"):TEXT("bladeLod"));
            Detail.Id=Detail.Def->GetStringField(TEXT("id"));
            if(!Detail.ReadFile(1))return false;
        }
        Mesh->CreateBodySetup();
        UBodySetup* Body=Mesh->GetBodySetup();
        Body->CollisionTraceFlag=bWalk?CTF_UseComplexAsSimple:CTF_UseSimpleAsComplex;
        Body->bDoubleSidedGeometry=bWalk;
        Body->DefaultInstance.SetCollisionProfileName(bWalk?TEXT("BlockAll"):TEXT("NoCollision"));
        Body->InvalidatePhysicsData();

        return true;
    }
};
static bool FlushGeo(TArray<FGeo>& Batch)
{
    if(Batch.IsEmpty())return true;
    TArray<UStaticMesh*> Build;
    for(auto& B:Batch)Build.Add(B.Mesh);
    UStaticMesh::BatchBuild(Build,true);
    FStaticMeshCompilingManager::Get().FinishCompilation(Build);
    for(auto& B:Batch)
    {
        if(!B.Mesh->GetRenderData() || B.Mesh->GetRenderData()->LODResources.Num()<1 || B.Mesh->GetRenderData()->LODResources[0].GetNumTriangles()<1)
        {
            UE_LOG(LogThamesForge,Error,TEXT("Mesh has no triangles %s (%d source)"),*B.Id,B.NF);return false;
        }
        if(B.bProxy&&B.bNanite)
        {
            if(!B.Mesh->HasValidNaniteData()||B.Mesh->GetNaniteSettings().bLerpUVs)
            {
                UE_LOG(LogThamesForge,Error,TEXT("Invalid far geometry %s"),*B.Id);
                return false;
            }
            UE_LOG(LogThamesForge,Display,TEXT("Distant Nanite %s (%d faces)"),*B.Id,B.NF);
        }
        const bool bWindow=B.Def->HasTypedField<EJson::Object>(TEXT("joineryLod"));
        if(bWindow||B.Def->HasTypedField<EJson::Object>(TEXT("bladeLod")))
        {
            const auto& Levels=B.Mesh->GetRenderData()->LODResources;
            if(Levels.Num()!=2||!Levels[1].GetNumTriangles()||Levels[1].GetNumTriangles()>=Levels[0].GetNumTriangles())return false;
            UE_LOG(LogThamesForge,Display,TEXT("%s LOD %s %d -> %d"),bWindow?TEXT("Window"):TEXT("Grass"),*B.Id,Levels[0].GetNumTriangles(),Levels[1].GetNumTriangles());
            if(int32(Levels[1].GetNumTriangles())!=B.Def->GetObjectField(bWindow?TEXT("joineryLod"):TEXT("bladeLod"))->GetIntegerField(TEXT("triangles")))
            {
                UE_LOG(LogThamesForge,Error,TEXT("Unexpected reduction of authored mesh %s"),*B.Id);
                return false;
            }
        }
        if(B.bWalk)B.Mesh->GetBodySetup()->CreatePhysicsMeshes();
        if(!Save(B.Mesh))return false;
    }
    Batch.Reset();
    return true;
}
bool BakeGeometry()
{
    FString Set=TEXT("pilot");FParse::Value(*Options,TEXT("Set="),Set);
    FDoc Doc=Read(FString(TEXT("build/"))+Set+TEXT("/geometry.json"));if(!Doc)return false;
    const FList& Meshes=Doc->GetArrayField(TEXT("meshes"));
    int32 First=0,Limit=INT_MAX,Budget=250000,BatchCount=46;
    FParse::Value(*Options,TEXT("First="),First);FParse::Value(*Options,TEXT("Limit="),Limit);
    FParse::Value(*Options,TEXT("Budget="),Budget);FParse::Value(*Options,TEXT("Batch="),BatchCount);
    FString Only;FParse::Value(*Options,TEXT("Only="),Only);
    int32 Built=0,Skipped=0,Tris=0,SinceGc=0,Pending=0,Last=0;
    const double Start=FPlatformTime::Seconds();
    TArray<FGeo> Batch;
    for(int i=First;i<Meshes.Num() && Built<Limit;i++)
    {
        FGeo B;
        B.Def=Meshes[i]->AsObject();
        B.Id=B.Def->GetStringField(TEXT("id"));
        B.Path=Set==TEXT("StreetThings104")?FString(TEXT("/Game/Thames/StreetThings104/"))+B.Id:
            FString(TEXT("/Game/Thames/Mesh/"))+B.Id.Mid(2,2)+TEXT("/")+B.Id;
        if(Only==TEXT("BladeLods"))
        {
            if(!B.Def->HasTypedField<EJson::Object>(TEXT("bladeLod")))continue;
        }
        else if(!Only.IsEmpty()&&!B.Id.StartsWith(Only))continue;
        if(!bForce&&FPackageName::DoesPackageExist(B.Path)){Skipped++;continue;}
        if(!B.ReadFile())
        {
            UE_LOG(LogThamesForge,Error,TEXT("Mesh source invalid %s"),*B.Id);return false;
        }
        Built++;Tris+=B.NF;Pending+=B.NF;
        Batch.Add(MoveTemp(B));
        if(Batch.Num()>=BatchCount||Pending>=Budget)
        {
            if(!FlushGeo(Batch))return false;
            SinceGc+=Pending;Pending=0;
            if(SinceGc>485000||Built-Last>=120||FPlatformMemory::GetStats().AvailablePhysical<5500ull*1024*1024)
            {
                FAssetCompilingManager::Get().FinishAllCompilation();
                FlushRenderingCommands();
                CollectGarbage(RF_NoFlags,true);SinceGc=0;Last=Built;
            }
            UE_LOG(LogThamesForge,Display,TEXT("Geometry %d/%d saved %d reused %d tris %d alloc %.1f GiB time %.2fs"),i+1,Meshes.Num(),Built,Skipped,Tris,FPlatformMemory::GetStats().UsedPhysical/1073741824.,FPlatformTime::Seconds()-Start);
        }
    }
    if(!FlushGeo(Batch))return false;
    UE_LOG(LogThamesForge,Display,TEXT("Geometry final built %d reused %d triangles %d seconds %.2f"),Built,Skipped,Tris,FPlatformTime::Seconds()-Start);
    return true;
}
}
