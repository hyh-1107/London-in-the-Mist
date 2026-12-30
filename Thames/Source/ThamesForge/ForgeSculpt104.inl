// Derived run-time meshes. Read the actual LOD descriptions and rest spaces;
// never modify a supplied source package, skeleton or character blueprint.
#include "ImageUtils.h"
#include "ImageCore.h"
namespace CastMill104 {
using namespace Survey;
static const FString Folder(TEXT("/Game/Thames/Mould104/"));
static const TCHAR* Extra[]={TEXT("S104ForePlane"),TEXT("S104Temple"),TEXT("S104JawAngle"),TEXT("S104OrbitZ"),TEXT("S104OrbitY"),TEXT("S104BrowTilt"),TEXT("S104BrowGap"),TEXT("S104Sellion"),TEXT("S104NoseLong"),TEXT("S104NoseAway"),TEXT("S104RootSpan"),TEXT("S104TipSpan"),TEXT("S104WingRise"),TEXT("S104OralZ"),TEXT("S104OralY"),TEXT("S104ChinAway")};
struct FLandmarks
{
    FVector3f Eye, Brow, Tip, Wing, Lips, Jaw, Chin;
    bool Read(FMeshDescription& D)
    {
        FSkeletalMeshAttributes A(D);auto XYZ=A.GetVertexPositions();
        auto Centre=[&](FName Key,FVector3f& Out){
            if(!A.GetMorphTargetNames().Contains(Key))return false;
            auto Delta=A.GetVertexMorphPositionDelta(Key);
            FVector T(0.,0.,0.);double Sum=0.;
            for(FVertexID V:D.Vertices().GetElementIDs()){
                const double W=Delta[V].SizeSquared();
                FVector X(XYZ[V]);X.X=FMath::Abs(X.X);T+=X*W;Sum+=W;
            }
            if(Sum<1.e-7)return false;
            Out=FVector3f(T/Sum);return true;
        };
        return Centre(TEXT("SEyeSize"),Eye)&&Centre(TEXT("SBrow"),Brow)&&
            Centre(TEXT("STip"),Tip)&&Centre(TEXT("SNostril"),Wing)&&
            Centre(TEXT("SLip"),Lips)&&Centre(TEXT("SJaw"),Jaw)&&Centre(TEXT("SChin"),Chin)&&
            Eye.Z>Tip.Z+2.f&&Tip.Z>Lips.Z+1.f&&Brow.Z>Eye.Z&&Eye.X>1.f;
    }
    static float Ease(float A,float B,float X){
        const float V=FMath::Clamp((X-A)/(B-A),0.f,1.f);
        return V*V*(3.f-2.f*V);
    }
    static float Dome(float X,float Centre,float Inner,float Outer){
        return Ease(Outer,Inner,FMath::Abs(X-Centre));
    }
    FVector3f Offset(int32 I,FVector3f P)const
    {
        // All coordinates are in centimetres. Soft plateaux carry the eyeball
        // with its socket, and both lips with the teeth and gum line.
        const float K=FMath::Clamp((Eye.Z-Tip.Z)*.238f,.85f,1.14f);
        const float X=FMath::Abs(P.X)/K;
        const float Y=(P.Y-Eye.Y)/K,Z=(P.Z-Eye.Z)/K;
        const float X0=Eye.X/K,BZ=(Brow.Z-Eye.Z)/K;
        const float TX=(Wing.X/K),TZ=(Tip.Z-Eye.Z)/K,TW=(Wing.Z-Eye.Z)/K;
        const float LZ=(Lips.Z-Eye.Z)/K;
        const float Sign=FMath::Clamp(P.X*1.6f,-1.f,1.f);
        const float Front=Ease(-5.8f,-1.4f,Y);
        const float Orb=Dome(X,X0,1.56f,3.39f)*Dome(Z,.03f,1.41f,3.38f)*Ease(-4.3f,-2.3f,Y);
        const float Ridge=Front*Dome(Z,BZ-.26f,.865f,2.38f)*Dome(X,3.25f,1.95f,3.62f);
        const float Nasal=Ease(-2.35f,.8f,Y)*Dome(X,0.f,1.35f,2.8f);
        const float Snout=Dome(Z,TZ,.54f,2.12f);
        const float Oral=Dome(Z,LZ,.91f,2.74f)*Dome(X,0.f,2.47f,4.28f)*Ease(-5.5f,-1.6f,Y);
        FVector3f Q=FVector3f::ZeroVector;
        switch(I){
        case 0:Q.Y=.348f*Front*Dome(X,0.f,1.9f,6.0f)*Dome(Z,BZ+1.1f,.692f,3.06f);break;
        case 1:Q.X=.263f*Sign*Dome(X,6.86f,.52f,2.83f)*Dome(Z,2.8f,1.31f,4.64f)*Dome(Y,-3.42f,1.68f,5.29f);break;
        case 2:Q.Z=.648f*Ease(1.83f,4.94f,X)*Dome(Z,(Jaw.Z-Eye.Z)/K,.91f,4.54f)*Dome(Y,-4.76f,2.f,6.5f);break;
        case 3:Q.Z=.39f*Orb;break;
        case 4:Q.Y=-.46f*Orb;break;
        case 5:Q.Z=.411f*Ridge*FMath::Clamp((X-X0)*.539f,-.56f,1.f);break;
        case 6:Q.X=.384f*Sign*Ridge*Ease(4.63f,1.76f,X);break;
        case 7:Q.Z=.508f*Dome(Z,.52f,.75f,2.91f)*Dome(X,0.f,.54f,1.89f)*Front;break;
        case 8:Q.Z=-.368f*Snout*Nasal;break;
        case 9:Q.Y=.497f*Nasal*Snout*Ease(-.16f,1.71f,Y);break;
        case 10:Q.X=.246f*FMath::Clamp(P.X,-1.f,1.f)*Dome(X,0.f,.742f,2.04f)*Front*Dome(Z,.18f,.87f,2.74f);break;
        case 11:Q.X=.192f*FMath::Clamp(P.X*2.f,-1.f,1.f)*Dome(X,0.f,.57f,1.51f)*Snout*Ease(-.38f,1.66f,Y);break;
        case 12:Q.Z=.251f*Dome(X,TX,.367f,1.14f)*Dome(Z,TW-.164f,.34f,1.36f)*Ease(-.99f,.62f,Y);break;
        case 13:Q.Z=.356f*Oral;break;
        case 14:Q.Y=.402f*Oral;break;
        case 15:Q.Y=.562f*Dome(X,0.f,1.37f,4.63f)*Dome(Z,(Chin.Z-Eye.Z)/K-.64f,.874f,2.92f)*Ease(-4.1f,-.71f,Y);break;
        }
        return Q*K;
    }
    bool Lift(FMeshDescription& D,bool Face)const
    {
        FSkeletalMeshAttributes A(D);
        int32 Created=0;
        for(int32 I=0;I<UE_ARRAY_COUNT(Extra);++I){
            const FName Name(Extra[I]);
            const auto P=A.GetVertexPositions();
            TArray<TPair<FVertexID,FVector3f>> Values;
            for(FVertexID V:D.Vertices().GetElementIDs()){
                const FVector3f Q=Offset(I,P[V]);
                if(!Q.IsNearlyZero(.001f))Values.Emplace(V,Q);
            }
            if(Values.Num()<3){
                if(Face)UE_LOG(LogThamesForge,Error,TEXT("Empty head region: %s"),*Name.ToString());
                continue;
            }
            if(!A.RegisterMorphTargetAttribute(Name,false))return false;
            auto Move=A.GetVertexMorphPositionDelta(Name);
            for(const auto& T:Values)Move[T.Key]=T.Value;
            ++Created;
        }
        return !Face||Created==UE_ARRAY_COUNT(Extra);
    }
};
static bool Sheet104()
{
    // Captures from our own eight-member fitting session. Each tile is one
    // model, no eye recolours, names, embedded labels or imported artwork.
    constexpr int32 N=256;
    const FString Texture=Folder+TEXT("T_Cast104");
    if(FPackageName::DoesPackageExist(Texture))return Get<UTexture2D>(Texture)!=nullptr;
    FImage Atlas(N*8,N,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    const int32 SourceID[]={1,2,3,4,5,6,8,7};
    const int32 Left[]={1382,1395,1392,1364,1372,1384,1380,1375};
    const int32 Top[]={195,206,212,287,151,147,208,167};
    const int32 Side[]={713,733,680,747,758,756,713,722};
    for(int J=0;J<8;++J){
        FImage Source;
        const FString Name=File(FString::Printf(TEXT("captures/Ride102_eightlivea/W1_C6840%d.png"),SourceID[J]));
        if(!FImageUtils::LoadImage(*Name,Source)||Source.SizeX!=2560||Source.SizeY!=1600)return false;
        Source.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        FImage Crop(Side[J],Side[J],ERawImageFormat::BGRA8,EGammaSpace::sRGB),Mini;
        for(int Row=0;Row<Side[J];++Row){
            const FColor* Scan=Source.AsBGRA8().GetData()+2560*(Top[J]+Row)+Left[J];
            FMemory::Memcpy(Crop.AsBGRA8().GetData()+Side[J]*Row,Scan,4*Side[J]);
        }
        Crop.ResizeTo(Mini,N,N,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        for(int Row=0;Row<N;++Row)FMemory::Memcpy(Atlas.AsBGRA8().GetData()+N*(Row*8+J),Mini.AsBGRA8().GetData()+N*Row,N*4);
    }
    for(FColor& C:Atlas.AsBGRA8())C.A=255;
    UTexture2D* Film=Create<UTexture2D>(Texture);Film->PreEditChange(nullptr);
    Film->Source.Init(N*8,N,1,1,TSF_BGRA8,Atlas.RawData.GetData());
    Film->SRGB=true;Film->CompressionSettings=TC_EditorIcon;
    Film->LODGroup=TEXTUREGROUP_UI;Film->MipGenSettings=TMGS_SimpleAverage;
    Film->NeverStream=true;Film->Filter=TF_Trilinear;
    Film->PostEditChange();FAssetCompilingManager::Get().FinishAllCompilation();
    return Save(Film);
}
static bool Cut104(const FString& Src,const FString& Dest,bool Face,FLandmarks& Marks)
{
    const FString Out=Folder+Dest;
    USkeletalMesh* Orig=Get<USkeletalMesh>(Src);
    if(!Orig){UE_LOG(LogThamesForge,Error,TEXT("No donor %s"),*Src);return false;}
    FAssetCompilingManager::Get().FinishAllCompilation();
    const int32 Lods=Orig->GetLODNum();
    if(Lods<1||Lods>4)return false;
    FMeshDescription Geometry[4],Plain[4];
    TArray<const FMeshDescription*> Take;
    for(int J=0;J<Lods;J++){
        auto& D=Geometry[J];
        if(!Orig->CloneMeshDescription(J,D)){
            UE_LOG(LogThamesForge,Error,TEXT("No editable data on %s LOD %d"),*Src,J);return false;
        }
        if(Face&&!J&&!Marks.Read(D)){
            UE_LOG(LogThamesForge,Error,TEXT("No centres on %s"),*Src);return false;
        }
        if(!Marks.Lift(D,Face))return false;
        Plain[J]=D;
        FSkeletalMeshAttributes Attr(Plain[J]);
        for(const FName Key:Attr.GetMorphTargetNames())if(!Attr.UnregisterMorphTargetAttribute(Key))return false;
        Take.Add(&Plain[J]);
    }
    const bool New=!FPackageName::DoesPackageExist(Out);
    USkeletalMesh* Copy=New?Create<USkeletalMesh>(Out):Get<USkeletalMesh>(Out);
    if(!Copy||Copy==Orig)return false;
    if(New){
        FStaticToSkeletalMeshConverter::FInitializationParams Params;
        Params.Materials=Orig->GetMaterials();Params.bRecomputeNormals=false;Params.bRecomputeTangents=true;
        if(!FStaticToSkeletalMeshConverter::InitializeSkeletalMeshFromMeshDescriptions(Copy,Take,Orig->GetRefSkeleton(),Params))return false;
        FAssetCompilingManager::Get().FinishAllCompilation();
        Copy->PreEditChange(nullptr);Copy->SetSkeleton(Orig->GetSkeleton());
        for(int J=0;J<Lods;J++){
            auto* To=Copy->GetLODInfo(J);const auto* From=Orig->GetLODInfo(J);
            if(!To||!From)return false;
            To->BuildSettings=From->BuildSettings;To->ScreenSize=From->ScreenSize;To->LODHysteresis=From->LODHysteresis;
            if(!Copy->CreateMeshDescription(J,MoveTemp(Geometry[J]))||!Copy->CommitMeshDescription(J))return false;
        }
        Copy->SetPositiveBoundsExtension(Orig->GetPositiveBoundsExtension());
        Copy->SetNegativeBoundsExtension(Orig->GetNegativeBoundsExtension());
        Copy->CalculateInvRefMatrices();Copy->PostEditChange();
    }
    FAssetCompilingManager::Get().FinishAllCompilation();
    if(Copy->GetLODNum()!=Lods||Copy->GetSkeleton()!=Orig->GetSkeleton())return false;
    const auto& Table=Copy->GetMorphTargetIndexMap();
    for(const auto& Pair:Orig->GetMorphTargetIndexMap())if(!Table.Contains(Pair.Key)){
        UE_LOG(LogThamesForge,Error,TEXT("Missing original %s on %s"),*Pair.Key.ToString(),*Out);return false;
    }
    for(const auto& Key:Extra)if(Face){
        const int32* At=Table.Find(FName(Key));
        if(!At)return false;
        for(int32 J=0;J<Lods;J++)if(!Copy->GetMorphTargets()[*At]->HasDataForLOD(J))return false;
    }
    for(int32 J=0;J<Lods;++J){
        const FSkeletalMeshLODModel& X=Orig->GetImportedModel()->LODModels[J];
        const FSkeletalMeshLODModel& Y=Copy->GetImportedModel()->LODModels[J];
        if(X.IndexBuffer.Num()!=Y.IndexBuffer.Num()||X.NumTexCoords!=Y.NumTexCoords||X.Sections.Num()!=Y.Sections.Num()){
            UE_LOG(LogThamesForge,Error,TEXT("Topology difference %s %d: %d / %d"),*Out,J,X.IndexBuffer.Num(),Y.IndexBuffer.Num());return false;
        }
    }
    UE_LOG(LogThamesForge,Display,TEXT("Sculpt104 %s %d LODs %d to %d morphs %d joints"),*Dest,Lods,Orig->GetMorphTargets().Num(),Table.Num(),Copy->GetRefSkeleton().GetRawBoneNum());
    return !New||Save(Copy);
}
static bool Make()
{
    if(!Sheet104())return false;
    for(const TCHAR* S:{TEXT("M"),TEXT("F")}){
        for(int J=1;J<=4;J++){
            FLandmarks Marks;
            const FString Hub=J==1?TEXT("/Game/Thames/People183/"):J<4?TEXT("/Game/Motion198/"):TEXT("/Game/Residents199/");
            FString Id=FString(S)+FString::FromInt(J);
            if(!Cut104(Hub+(J==1?TEXT("SK_Portrait")+FString(S):TEXT("SK_Head")+Id),TEXT("SK_Head")+Id,true,Marks))return false;
            if(!Cut104(Hub+TEXT("SK_Brow")+(J==1?FString(S):Id),TEXT("SK_Brow")+Id,false,Marks))return false;
        }
        FLandmarks Older;
        for(int J=-1;J<=3;++J){
            const FString Id=(J<0?TEXT("SK_Portrait"):TEXT("SK_Brow"))+FString(S)+(J>0?FString::FromInt(J):FString());
            if(!Cut104(PortraitMill102::Room+Id,TEXT("Old_")+Id,J<0,Older))return false;
        }
    }
    UE_LOG(LogThamesForge,Display,TEXT("Sculpt104 ready 8 / 8, 2 mixed heads, 16 new channels, 1 contact sheet"));
    return true;
}
}
