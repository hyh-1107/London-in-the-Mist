#include "ForgeIO.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionScalarParameter.h"

// Keep Traveller88 available, including its original uniform. Make changes on a new
// material only. A single instance can switch between all four outfits in one draw.
bool Survey::BakeWardrobe96()
{
    const FString Dir=TEXT("/Game/Thames/Traveller88/");
    UMaterial* Original=Get<UMaterial>(Dir+TEXT("M_Traveller88"));
    if(!Original)return false;
    const FString Path=Dir+TEXT("M_Atelier96");
    if(FPackageName::DoesPackageExist(Path)&&!bForce)
    {
        UE_LOG(LogThamesForge,Display,TEXT("Wardrobe96 already exists, use Rebuild to re-derive."));
        return Get<UMaterial>(Path)!=nullptr;
    }
    UPackage* Package=CreatePackage(*Path);
    Package->FullyLoad();
    UMaterial* Mat=DuplicateObject<UMaterial>(Original,Package,TEXT("M_Atelier96"));
    if(!Mat)return false;
    Mat->SetFlags(RF_Public|RF_Standalone|RF_Transactional);
    FAssetRegistryModule::AssetCreated(Mat);
    Mat->PreEditChange(nullptr);
    auto* Parameter=CastChecked<UMaterialExpressionScalarParameter>(
        UMaterialEditingLibrary::CreateMaterialExpression(Mat,UMaterialExpressionScalarParameter::StaticClass(),-1500,500));
    Parameter->ParameterName=TEXT("Coat96");
    Parameter->DefaultValue=0.f;
    int32 Matched=0;
    for(UMaterialExpression* Expr:Mat->GetExpressions())
    {
        auto* Custom=Cast<UMaterialExpressionCustom>(Expr);
        if(!Custom||!Custom->Code.Contains(TEXT("col=float3(.341,.277,.181);")))continue;
        auto& Input=Custom->Inputs.AddDefaulted_GetRef();
        Input.InputName=TEXT("Coat96");
        Input.Input.Connect(0,Parameter);
        int32 A=Custom->Code.ReplaceInline(TEXT("col=float3(.341,.277,.181);"),TEXT(
            "col=Coat96<.5?float3(.341,.277,.181):Coat96<1.5?float3(.032,.062,.117):Coat96<2.5?float3(.068,.116,.077):float3(.194,.047,.039);"));
        // The lining, jumper, strap, boots and snap fasteners pick up the outfit.
        int32 B=Custom->Code.ReplaceInline(TEXT("col*=thDark;"),TEXT(
            "if(Coat96>.5){"
            " if(thId==5.||thId==6.||thId==9.) col=Coat96<1.5?float3(.386,.299,.181):Coat96<2.5?float3(.274,.226,.173):float3(.057,.075,.102);"
            " if(thId==8.||thId==11.||thId==27.) col*=Coat96<1.5?float3(2.15,1.87,1.41):Coat96<2.5?float3(1.45,1.17,.89):float3(.55,.68,.83);"
            " if(thId==10.) col*=Coat96>2.5?float3(1.25,1.65,2.33):float3(1.88,1.33,.94);"
            " if(thId==28.) col=Coat96<1.5?float3(.112,.028,.017):Coat96<2.5?float3(.093,.043,.014):float3(.021,.023,.036);"
            "} col*=thDark;"));
        if(!A||A!=B)return false;
        Matched+=A;
    }
    if(!Matched)return false;
    Mat->PostEditChange();
    UE_LOG(LogThamesForge,Display,TEXT("Wardrobe96 | %d fabric branch(es) | four palettes on existing rig"),Matched);
    return Save(Mat);
}
