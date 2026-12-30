#include "ForgeIO.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionEyeAdaptationInverse.h"
#include "Materials/MaterialExpressionTime.h"

namespace Survey
{
    bool BakeRacing98()
    {
        const FString Path=TEXT("/Game/Thames/Surfaces/M_Ribbon98");
        UMaterial* M=Create<UMaterial>(Path);
        if(!M)return false;
        M->PreEditChange(nullptr);
        UMaterialEditingLibrary::DeleteAllMaterialExpressions(M);
        M->MaterialDomain=MD_Surface;
        M->SetShadingModel(MSM_Unlit);
        M->BlendMode=BLEND_Additive;
        M->TwoSided=true;
        M->bDisableDepthTest=false;
        M->TranslucencyPass=MTP_BeforeDOF;
        auto Node=[&](UClass* Class,int X,int Y)
        {return UMaterialEditingLibrary::CreateMaterialExpression(M,Class,X,Y);};
        auto* Pixel=CastChecked<UMaterialExpressionCustom>(Node(UMaterialExpressionCustom::StaticClass(),-627,-194));
        Pixel->Inputs.Reset();
        Pixel->Description=TEXT("Track lighting / soft shoulders, no light injection");
        Pixel->OutputType=CMOT_Float3;
        if(!FFileHelper::LoadFileToString(Pixel->Code,*File(TEXT("scripts/shaders/Ribbon98.hlsl"))))return false;
        auto Pin=[&](const TCHAR* Name,UMaterialExpression* From)
        {
            auto& P=Pixel->Inputs.AddDefaulted_GetRef();
            P.InputName=Name;P.Input.Connect(0,From);
        };
        Pin(TEXT("Strip98"),Node(UMaterialExpressionTextureCoordinate::StaticClass(),-1310,-481));
        auto* Weave=CastChecked<UMaterialExpressionTextureCoordinate>(Node(UMaterialExpressionTextureCoordinate::StaticClass(),-1310,-315));
        Weave->CoordinateIndex=1;
        Pin(TEXT("Pulse98"),Weave);
        Pin(TEXT("Metal98"),Node(UMaterialExpressionVertexColor::StaticClass(),-1310,-156));
        Pin(TEXT("Clock98"),Node(UMaterialExpressionTime::StaticClass(),-1310,13));
        auto* Stable=CastChecked<UMaterialExpressionEyeAdaptationInverse>(Node(UMaterialExpressionEyeAdaptationInverse::StaticClass(),-286,-146));
        Stable->LightValueInput.Connect(0,Pixel);
        M->GetExpressionInputForProperty(MP_EmissiveColor)->Connect(0,Stable);
        M->PostEditChange();
        return Save(M);
    }
}
