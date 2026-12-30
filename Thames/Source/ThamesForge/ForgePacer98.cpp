#include "Misc/FileHelper.h"
#include "ForgeIO.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionScalarParameter.h"

// Keep Traveller88 available, including its original uniform. Make changes on a new
// material only. A single instance can switch between all four outfits in one draw.
bool Survey::BakePacer98()
{
    const FString Dir=TEXT("/Game/Thames/Traveller88/");
    UMaterial* Original=Get<UMaterial>(Dir+TEXT("M_Traveller88"));
    if(!Original)return false;
    const FString Path=Dir+TEXT("M_Pacer98");
    if(FPackageName::DoesPackageExist(Path)&&!bForce)
    {
        UE_LOG(LogThamesForge,Display,TEXT("Pacer98 already exists, use Rebuild to re-derive."));
        return Get<UMaterial>(Path)!=nullptr;
    }
    UPackage* Package=CreatePackage(*Path);
    Package->FullyLoad();
    UMaterial* Mat=DuplicateObject<UMaterial>(Original,Package,TEXT("M_Pacer98"));
    if(!Mat)return false;
    Mat->SetFlags(RF_Public|RF_Standalone|RF_Transactional);
    FAssetRegistryModule::AssetCreated(Mat);
    Mat->PreEditChange(nullptr);
    auto* Parameter=CastChecked<UMaterialExpressionScalarParameter>(
        UMaterialEditingLibrary::CreateMaterialExpression(Mat,UMaterialExpressionScalarParameter::StaticClass(),-1500,500));
    Parameter->ParameterName=TEXT("Team98");
    Parameter->DefaultValue=0.f;
    int32 Matched=0;
    for(UMaterialExpression* Expr:Mat->GetExpressions())
    {
        auto* Custom=Cast<UMaterialExpressionCustom>(Expr);
        if(!Custom||!Custom->Code.Contains(TEXT("col=float3(.341,.277,.181);")))continue;
        auto& Input=Custom->Inputs.AddDefaulted_GetRef();
        Input.InputName=TEXT("Team98");
        Input.Input.Connect(0,Parameter);
        FString Cloth98;
        if(!FFileHelper::LoadFileToString(Cloth98,*File(TEXT("scripts/shaders/Pacer98.hlsl"))))return false;
        int32 A=Custom->Code.ReplaceInline(TEXT("col*=thDark;"),*Cloth98);
        if(!A)return false;
        Matched+=A;
    }
    if(!Matched)return false;
    Mat->PostEditChange();
    UE_LOG(LogThamesForge,Display,TEXT("Pacer98 | %d fabric branch(es) | four racing palettes plus PB on existing rig"),Matched);
    return Save(Mat);
}
