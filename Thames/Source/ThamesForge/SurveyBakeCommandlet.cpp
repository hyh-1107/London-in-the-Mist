#include "SurveyBakeCommandlet.h"
#include "ForgeIO.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "AssetCompilingManager.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureCube.h"
#include "TextureCompiler.h"
#include "ShaderCompiler.h"

DEFINE_LOG_CATEGORY(LogThamesForge);

namespace Survey
{
FString Root;
FString Task;
FString Options;
bool bForce=false;
FString File(const FString& Path) {return FPaths::Combine(Root,Path);}
FString ObjectPath(const FString& P) {return P + TEXT(".") + FPackageName::GetLongPackageAssetName(P);}

FDoc Read(const FString& Path)
{
    FString Text;
    if(!FFileHelper::LoadFileToString(Text,*File(Path)))
    {
        UE_LOG(LogThamesForge,Error,TEXT("Could not load %s"),*Path);return {};
    }
    auto Reader=TJsonReaderFactory<>::Create(Text);
    FDoc Doc;
    if(!FJsonSerializer::Deserialize(Reader,Doc))
    {
        UE_LOG(LogThamesForge,Error,TEXT("JSON %s - %s"),*Path,*Reader->GetErrorMessage());return {};
    }
    return Doc;
}
bool Save(UObject* Asset)
{
    if(!Asset)return false;
    UPackage* Pkg=Asset->GetOutermost();
    FString Dest=FPackageName::LongPackageNameToFilename(Pkg->GetName(),FPackageName::GetAssetPackageExtension());
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Dest),true);
    Pkg->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    Args.SaveFlags=SAVE_NoError;
    if(!UPackage::SavePackage(Pkg,Asset,*Dest,Args))
    {
        UE_LOG(LogThamesForge,Error,TEXT("Package write failed %s"),*Dest);return false;
    }
    return true;
}
bool BakeImages()
{
    FDoc Textures=Read(FParse::Param(*Options,TEXT("Passage103")) ?
        TEXT("build/Borough103/tidal/inputs.json") : TEXT("build/textures.json"));
    if(!Textures)return false;
    FString Only;FParse::Value(*Options,TEXT("Only="),Only);
    for(const auto& It : Textures->Values)
    {
        const FString Id(It.Key);
        if(!Only.IsEmpty() && !Id.Contains(Only))continue;
        FDoc D=It.Value->AsObject();
        const FString Path=FString(TEXT("/Game/Thames/Surfaces/"))+Id;
        const FString Marker=File(TEXT("build/")+Id+TEXT(".sha"));
        const FString Signature=D->GetStringField(TEXT("sha"))+TEXT("-v1");
        FString Prev;
        if(!bForce && FFileHelper::LoadFileToString(Prev,*Marker) && Prev==Signature && FPackageName::DoesPackageExist(Path))continue;
        const int32 W=D->GetIntegerField(TEXT("width")),H=D->GetIntegerField(TEXT("height")),Layers=D->GetIntegerField(TEXT("slices"));
        const FString Mode=D->GetStringField(TEXT("mode"));
        const bool bCube=Layers==6;
        const bool bData=Mode==TEXT("Lookup")||Mode==TEXT("Pose");
        const bool bSRGB=Mode==TEXT("Colour");
        const bool bMask=Mode==TEXT("Masks");
        UE_LOG(LogThamesForge,Display,TEXT("Image %s %dx%dx%d %s"),*Id,W,H,Layers,*Mode);
        TArray64<uint8> Source;
        if(!FFileHelper::LoadFileToArray(Source,*D->GetStringField(TEXT("file"))) || Source.Num()!=int64(W)*H*Layers*(bCube||bData?8:4))
        {
            UE_LOG(LogThamesForge,Error,TEXT("Missing or invalid image %s"),*Id);return false;
        }
        UTexture* Texture=bCube?static_cast<UTexture*>(Create<UTextureCube>(Path)):static_cast<UTexture*>(Create<UTexture2D>(Path));
        Texture->PreEditChange(nullptr);
        Texture->Source.Init(W,H,Layers,1,bCube||bData?TSF_RGBA16F:TSF_BGRA8,Source.GetData());
        Source.Empty();
        Texture->CompressionSettings=bData?TC_HDR:bCube?TC_HDR_Compressed:bMask?TC_Masks:TC_BC7;
        Texture->SRGB=bSRGB;
        // First-edition survey mask drives local material variation. The entire
        // BC3 asset is four MiB. A coarse streamed mip would cross the boundary.
        const bool bDistrictMask=Id==TEXT("T_Frontage") || Mode==TEXT("Site");
        Texture->NeverStream=bData||bCube||bDistrictMask;
        Texture->MaxTextureSize=W;
        Texture->LODGroup=bCube?TEXTUREGROUP_Skybox:bData?TEXTUREGROUP_Pixels2D:TEXTUREGROUP_World;
        Texture->MipGenSettings=(bData||bDistrictMask)?TMGS_NoMipmaps:(bCube?TMGS_SimpleAverage:(bMask?TMGS_SimpleAverage:TMGS_Sharpen2));
        Texture->Filter=bData?TF_Nearest:TF_Default;
        if(UTexture2D* Tex=Cast<UTexture2D>(Texture))
        {
            Tex->AddressX=bData?TA_Clamp:TA_Wrap;
            Tex->AddressY=Tex->AddressX;
        }
        Texture->PostEditChange();
        FTextureCompilingManager::Get().FinishCompilation(MakeArrayView(&Texture,1));
        if(!Save(Texture))return false;
        FFileHelper::SaveStringToFile(Signature,*Marker);
        UE_LOG(LogThamesForge,Display,TEXT("Image saved %s"),*Path);
        CollectGarbage(RF_NoFlags,true);
    }
    return true;
}
}
USurveyBakeCommandlet::USurveyBakeCommandlet()
{
    IsEditor=true;IsClient=false;IsServer=false;LogToConsole=true;ShowErrorCount=true;
}
int32 USurveyBakeCommandlet::Main(const FString& Params)
{
    using namespace Survey;
    Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT(".."));
    FPaths::NormalizeDirectoryName(Root);
    FParse::Value(*Params,TEXT("Root="),Root);
    FParse::Value(*Params,TEXT("Pass="),Task);
    Options=Params;bForce=FParse::Param(*Params,TEXT("Rebuild"));
    UE_LOG(LogThamesForge,Display,TEXT("Begin %s in %s"),*Task,*Root);
    bool Ok=false;
    if(Task==TEXT("Images"))Ok=BakeImages();
    if(Task==TEXT("Shaders"))Ok=BakeShaders();
    if(Task==TEXT("Geometry"))Ok=BakeGeometry();
    if(Task==TEXT("TravellerRig"))Ok=BakeTravellerRig();
    if(Task==TEXT("Map"))Ok=BakeMap();
    if(Task==TEXT("Wardrobe"))Ok=BakeWardrobe96();
    if(Task==TEXT("Collection99"))Ok=BakeCollection99();
    if(Task==TEXT("Ribbon98"))Ok=BakeRacing98();
    if(Task==TEXT("Pacer98"))Ok=BakePacer98();
    if(Task==TEXT("Portrait102"))Ok=BakePortrait102();
    if(Task==TEXT("Trip102"))Ok=BakeTrip102();
    // BAKE_PASSES
    FAssetCompilingManager::Get().FinishAllCompilation();
    if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
    UE_LOG(LogThamesForge,Display,TEXT("Pass %s result %d"),*Task,Ok);
    return Ok?0:3;
}
