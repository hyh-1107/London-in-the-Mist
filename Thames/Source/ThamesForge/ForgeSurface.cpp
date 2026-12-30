#include "ForgeIO.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionCameraPositionWS.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialExpressionVertexNormalWS.h"
#include "Materials/MaterialExpressionPerInstanceRandom.h"
#include "Materials/MaterialExpressionPerInstanceCustomData.h"
#include "Materials/MaterialExpressionTextureObject.h"
#include "Materials/MaterialExpressionTextureObjectParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionCollectionParameter.h"
#include "Materials/MaterialExpressionTransform.h"
#include "Materials/MaterialExpressionPreviousFrameSwitch.h"
#include "Materials/MaterialParameterCollection.h"
#include "Engine/Texture.h"
#include "Engine/TextureCube.h"
#include "Engine/TextureRenderTarget2D.h"
#include "MaterialShared.h"
#include "ShaderCompiler.h"
#include "AssetCompilingManager.h"

namespace Survey
{
static const FString Surfaces(TEXT("/Game/Thames/Surfaces/"));
static const FString SystemPath = Surfaces+TEXT("MPC_Thames");
static UMaterialParameterCollection* System()
{
    UMaterialParameterCollection* C=Create<UMaterialParameterCollection>(SystemPath);
    bool bAdded=false;
    // Retain existing parameter GUIDs when extending weather controls.
    auto Add=[C,&bAdded](FName Id,FLinearColor D)
    {
        for(const auto& Current:C->VectorParameters)if(Current.ParameterName==Id)return;
        if(!bAdded){C->PreEditChange(nullptr);bAdded=true;}
        FCollectionVectorParameter P;
        P.ParameterName=Id;
        P.DefaultValue=D;
        C->VectorParameters.Add(P);
    };
    Add(TEXT("State"),FLinearColor(0,1,.061f,.321f));
    Add(TEXT("PreviousState"),FLinearColor(0,1,.061f,.321f));
    Add(TEXT("Response"),FLinearColor(1,1,1,1));
    Add(TEXT("Locomotion"),FLinearColor(0,0,0,0));
    Add(TEXT("PreviousLocomotion"),FLinearColor(0,0,0,0));
    Add(TEXT("Air"),FLinearColor(.5f,.57f,.65f,.000508f));
    Add(TEXT("Current"),FLinearColor(1,1,1,1));
    Add(TEXT("Glazing"),FLinearColor(1,1,1,1));
    Add(TEXT("Pigment"),FLinearColor(1,1,1,1));
    Add(TEXT("Lustre"),FLinearColor(.19f,1,1,1));
    Add(TEXT("PaneAxis"),FLinearColor(0,0,0,0));
    Add(TEXT("PanePoint"),FLinearColor(0,0,0,0));
    Add(TEXT("Ponding"),FLinearColor(.76f,0,0,0));
    if(!bAdded)return C;
    C->PostEditChange();
    return Save(C)?C:nullptr;
}
struct FWorkshop
{
    UMaterialParameterCollection* Collection = nullptr;
    UMaterial* M=nullptr;
    FString Kind;
    FString SurfaceCode,MotionCode,SkyCode;
    bool bPassage103=false;
    bool TideStage103(FString& Source,const TCHAR* Patch)
    {
        // Swap only the scope belonging to the water permutation, never other
        // weather materials. A stock bake without -Passage103 remains possible.
        FString Text;
        const FString TargetScope(TEXT("defined(TH_Tide)"));
        const int32 Head=Source.Find(TargetScope);
        const int32 End=Source.Find(TEXT("#elif defined(TH_Froth)"));
        if(Head<0 || End<=Head || !FFileHelper::LoadFileToString(Text,*File(FString(Patch))))return false;
        Source=Source.Left(Head+TargetScope.Len())+TEXT("\n")+Text+TEXT("\n")+Source.Mid(End);
        return true;
    }
    using Expr=UMaterialExpression;
    using Code=UMaterialExpressionCustom;
    template<class T> T* Node(int X,int Y)
    {
        return CastChecked<T>(UMaterialEditingLibrary::CreateMaterialExpression(M,T::StaticClass(),X,Y));
    }
    Expr* Parameter(FName Name,int X,int Y)
    {
        auto* P=Node<UMaterialExpressionCollectionParameter>(X,Y);
        P->Collection=Collection;
        P->ParameterName=Name;
        P->ParameterId=Collection->GetParameterId(Name);
        return P;
    }
    Expr* History(FName Now,FName Previous,int Y)
    {
        auto* P=Node<UMaterialExpressionPreviousFrameSwitch>(-1000,Y);
        P->CurrentFrame.Connect(0,Parameter(Now,-1350,Y));
        P->PreviousFrame.Connect(0,Parameter(Previous,-1350,Y+173));
        return P;
    }
    Expr* Image(const FString& Name,EMaterialSamplerType Sample,int X,int Y)
    {
        auto* P=Node<UMaterialExpressionTextureObject>(X,Y);
        P->Texture=Get<UTexture>(Surfaces+Name);
        check(P->Texture);
        P->SamplerType=Sample;
        return P;
    }
    Expr* UV(int Index,int X,int Y)
    {
        auto* P=Node<UMaterialExpressionTextureCoordinate>(X,Y);
        P->CoordinateIndex=Index;
        return P;
    }
    Expr* Point(int X,int Y)
    {
        auto* P=Node<UMaterialExpressionWorldPosition>(X,Y);
        P->WorldPositionShaderOffset=WPT_ExcludeAllShaderOffsets;
        return P;
    }
    void Link(Code* Target,FName Pin,Expr* Source)
    {
        auto& P=Target->Inputs.AddDefaulted_GetRef();
        P.InputName=Pin;
        P.Input.Connect(0,Source);
    }
    void Output(EMaterialProperty Pin,Expr* Source,int Index=0)
    {
        FExpressionInput* P=M->GetExpressionInputForProperty(Pin);
        if(P)P->Connect(Index,Source);
        else UE_LOG(LogThamesForge,Error,TEXT("Property missing %d"),int(Pin));
    }
    Code* BeginCode(const FString& Name,const FString& Body,int X,int Y)
    {
        Code* F=Node<Code>(X,Y);
        F->Inputs.Empty();F->AdditionalOutputs.Empty();
        F->OutputType=CMOT_Float3;
        F->Description=Name;
        F->Code=FString::Printf(TEXT("#define TH_%s 1\n%s\n#undef TH_%s\n"),*Kind,*Body,*Kind);
        return F;
    }
    void AddOutput(Code* F,FName Pin,ECustomMaterialOutputType As)
    {
        auto& P=F->AdditionalOutputs.AddDefaulted_GetRef();
        P.OutputName=Pin;P.OutputType=As;
    }
    bool Is(const TCHAR* Id) const {return Kind.Equals(Id) || (Kind.Equals(TEXT("Dress101")) && FCString::Strcmp(Id,TEXT("Fabric"))==0);}
    bool Populate(const FString& K)
    {
        Kind=K;
        const FString Path=Surfaces+TEXT("M_")+K;
        UE_LOG(LogThamesForge,Display,TEXT("Surface %s"),*Path);
        M=Create<UMaterial>(Path);
        M->PreEditChange(nullptr);
        UMaterialEditingLibrary::DeleteAllMaterialExpressions(M);
        bool bSky=Is(TEXT("Cloud"));
        bool bGlass=Is(TEXT("Glass"))||Is(TEXT("Pool"))||Is(TEXT("Dew"));
        bool bJets=Is(TEXT("Jets101"));
        bool bAlpha=bGlass||Is(TEXT("Froth"))||Is(TEXT("Rain"))||bJets;
        bool bTree=Is(TEXT("Leaf"))||Is(TEXT("Dew"))||Is(TEXT("Bark"))||Is(TEXT("Bough"));
        bool bPose=Is(TEXT("March"))||Is(TEXT("Flag"))||Is(TEXT("Avatar"));
        bool bAnimated=bTree||bPose||Is(TEXT("Froth"))||Is(TEXT("Rain"))||Is(TEXT("Tide"));
        bool bPerson=Is(TEXT("Crowd"))||Is(TEXT("March"))||Is(TEXT("Avatar"));
        M->MaterialDomain=MD_Surface;
        M->SetShadingModel(bSky?MSM_Unlit:MSM_DefaultLit);
        M->BlendMode=bAlpha?BLEND_Translucent:BLEND_Opaque;
        M->TwoSided=true;
        M->bIsSky=bSky;
        M->bTangentSpaceNormal=!Is(TEXT("Tide"))&&!Is(TEXT("Basin101"));
        M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes,!bSky);
        M->SetUsageByFlag(MATUSAGE_Nanite,!bAlpha && !bSky && !bPose);
        M->bAutomaticallySetUsageInEditor=true;
        M->bScreenSpaceReflections=bGlass;
        M->TranslucencyLightingMode=bGlass?TLM_SurfacePerPixelLighting:TLM_Surface;
        M->bOutputTranslucentVelocity=Is(TEXT("Froth"))||bJets;
        M->bAllowFrontLayerTranslucency=bGlass;
            // UE expands cluster bounds by this amount. Derived from scaled UV2
            // vectors, including the strongest gust. Rechecked on each map build.
            M->MaxWorldPositionOffsetDisplacement=bTree?(Is(TEXT("Bark"))?40.f:72.f):bPose?230.f:Is(TEXT("Tide"))?16.f:Is(TEXT("Froth"))?20.f:0.f;
        auto* Response=Parameter(TEXT("Response"),-1550,-265);
        if(bSky)
        {
            Code* Cloud=BeginCode(TEXT("Survey sky | natural radiance"),SkyCode,-560,-30);
            auto* P=Node<UMaterialExpressionTextureObjectParameter>(-1100,-255);
            P->ParameterName=TEXT("SkySource");
            P->Texture=Get<UTextureCube>(Surfaces+TEXT("T_Clouds1"));
            P->SamplerType=SAMPLERTYPE_LinearColor;
            P->UpdateParameterGuid(true,true);
            Link(Cloud,TEXT("Eye"),Node<UMaterialExpressionCameraVectorWS>(-1070,164));
            Link(Cloud,TEXT("Cloud"),P);
            Link(Cloud,TEXT("Response"),Response);
            Link(Cloud,TEXT("State"),Parameter(TEXT("State"),-1390,-345));
            auto* Overcast=Node<UMaterialExpressionScalarParameter>(-1180,-590);
            Overcast->ParameterName=TEXT("GreenOvercast");Overcast->DefaultValue=0.f;
            Overcast->UpdateParameterGuid(true,true);
            Link(Cloud,TEXT("Walk"),Overcast);
            Cloud->RebuildOutputs();
            Output(MP_EmissiveColor,Cloud);
        }
        else
        {
            FString Shader=Is(TEXT("March"))?FString(TEXT("#define TH_Crowd 1\n"))+SurfaceCode+TEXT("\n#undef TH_Crowd"):SurfaceCode;
            if(Is(TEXT("Dress101")))Shader=FString(TEXT("#define TH_Fabric 1\n"))+SurfaceCode+TEXT("\n#undef TH_Fabric");
            // A dedicated metro pass. Do not add samples or permutations to the city shaders.
            if(Is(TEXT("MetroFinish")) && !FFileHelper::LoadFileToString(Shader,*File(TEXT("scripts/shaders/MetroFinish.hlsl"))))return false;
            // Studio-only texture reads, omitted completely from the outdoor permutations.
            if(Is(TEXT("Studio96")) && !FFileHelper::LoadFileToString(Shader,*File(TEXT("scripts/shaders/Studio96.hlsl"))))return false;
            // 99E uses a separate material on surveyed outer walls. It leaves M_Horizon and the original map intact.
            if(Is(TEXT("Town99")) && !FFileHelper::LoadFileToString(Shader,*File(TEXT("scripts/shaders/Town99.hlsl"))))return false;
            if(Is(TEXT("Yard99")) && !FFileHelper::LoadFileToString(Shader,*File(TEXT("scripts/shaders/Yard99.hlsl"))))return false;
            if(Is(TEXT("Flags99")) && !FFileHelper::LoadFileToString(Shader,*File(TEXT("scripts/shaders/Flags99.hlsl"))))return false;
            // A single opt-in shader for the two shallow basins, never the Thames.
            if((bJets||Is(TEXT("Basin101"))) && !FFileHelper::LoadFileToString(Shader,*File(TEXT("scripts/shaders/Basin101.hlsl"))))return false;
            Code* Pixel=BeginCode(Kind+TEXT(" | wetness, light and pigment"),Shader,-583,-176);
            if(Is(TEXT("Studio96")))
            {
                Link(Pixel,TEXT("Room"),UV(2,-1110,-194));
                Link(Pixel,TEXT("Oak"),Image(TEXT("T_Joinery_AR"),SAMPLERTYPE_Color,-1900,811));
                Link(Pixel,TEXT("OakN"),Image(TEXT("T_Joinery_N"),SAMPLERTYPE_Masks,-1900,986));
                Link(Pixel,TEXT("Cloth"),Image(TEXT("T_Draper_AR"),SAMPLERTYPE_Color,-1910,1151));
                Link(Pixel,TEXT("ClothN"),Image(TEXT("T_Draper_N"),SAMPLERTYPE_Masks,-1910,1322));
            }
            Link(Pixel,TEXT("State"),Parameter(TEXT("State"),-1540,-460));
            Link(Pixel,TEXT("Response"),Response);
            if(Is(TEXT("MetroFinish")))
            {
                Link(Pixel,TEXT("Deep"),Image(TEXT("T_UMDeep"),SAMPLERTYPE_Color,-1580,166));
                Link(Pixel,TEXT("Sub"),Image(TEXT("T_UMSub"),SAMPLERTYPE_Color,-1580,310));
                Link(Pixel,TEXT("Deck"),Image(TEXT("T_UMDeck"),SAMPLERTYPE_Masks,-1580,456));
                Link(Pixel,TEXT("Deco"),Image(TEXT("T_UMPrint"),SAMPLERTYPE_Color,-1580,640));
            }
            if(Is(TEXT("Tide")))
            {
                Link(Pixel,TEXT("Reach"),Image(bPassage103?TEXT("T_Passage103"):TEXT("T_Reach"),SAMPLERTYPE_Masks,-1100,257));
                Link(Pixel,TEXT("Flow"),Parameter(TEXT("Current"),-1550,125));
                Link(Pixel,TEXT("Lights"),Image(bPassage103?TEXT("T_Pierlight103"):TEXT("T_Lanterns"),SAMPLERTYPE_LinearColor,-1690,340));
                Link(Pixel,TEXT("Eye"),Node<UMaterialExpressionCameraVectorWS>(-1390,626));
                Link(Pixel,TEXT("Spark"),Parameter(TEXT("Lustre"),-1740,579));
            }
            if(Is(TEXT("Sash")))
            {
                Link(Pixel,TEXT("Eye"),Node<UMaterialExpressionCameraVectorWS>(-1370,620));
                Link(Pixel,TEXT("RoomSeed"),Node<UMaterialExpressionPerInstanceRandom>(-1780,-945));
                Link(Pixel,TEXT("Pigment"),Parameter(TEXT("Pigment"),-1700,-766));
                Link(Pixel,TEXT("Glazing"),Parameter(TEXT("Glazing"),-1820,-577));
            }
            if(Is(TEXT("Solid")) || Is(TEXT("Fabric")) || Is(TEXT("Sash")) || Is(TEXT("Glass")) || Is(TEXT("Leaf")) || Is(TEXT("Bark")))
            {
                Link(Pixel,TEXT("Frontage"),Image(TEXT("T_Frontage"),SAMPLERTYPE_Masks,-1970,805));
            }
            if(Is(TEXT("Solid")) || Is(TEXT("Fabric")) || bPerson || Is(TEXT("Sash")))
            {
                Link(Pixel,TEXT("Court"),Image(TEXT("T_Court"),SAMPLERTYPE_Masks,-1970,650));
                Link(Pixel,TEXT("Outward"),Node<UMaterialExpressionVertexNormalWS>(-1440,795));
                if(bPerson)Link(Pixel,TEXT("Pigment"),Parameter(TEXT("Pigment"),-1690,-785));
            }
            if(Is(TEXT("Town99")))
            {
                Link(Pixel,TEXT("TownEye"),Node<UMaterialExpressionCameraVectorWS>(-1430,830));
                Link(Pixel,TEXT("TownNormal"),Node<UMaterialExpressionVertexNormalWS>(-1430,965));
            }
            if(Is(TEXT("Solid")))Link(Pixel,TEXT("DriverEye"),Node<UMaterialExpressionCameraVectorWS>(-1310,887));
            if(Is(TEXT("Solid"))||bGlass||bPerson)Link(Pixel,TEXT("Glazing"),Parameter(TEXT("Glazing"),-1580,580));
            if(Is(TEXT("Solid"))||Is(TEXT("Fabric"))||Is(TEXT("Bark"))||Is(TEXT("Proxy")))Link(Pixel,TEXT("Pigment"),Parameter(TEXT("Pigment"),-1510,-760));
            if(Is(TEXT("Solid")))
            {
                // Only local props opt into the third UV set. World/crowd material IDs are unchanged.
                Link(Pixel,TEXT("Patina"),UV(2,-1110,-204));
                Link(Pixel,TEXT("FinishAR"),Image(TEXT("T_Joinery_AR"),SAMPLERTYPE_Color,-1920,991));
                Link(Pixel,TEXT("FinishN"),Image(TEXT("T_Joinery_N"),SAMPLERTYPE_Masks,-1920,1161));
            }
            if(Is(TEXT("Avatar")))
            {
                Link(Pixel,TEXT("ClothAR"),Image(TEXT("T_Draper_AR"),SAMPLERTYPE_Color,-1930,1010));
                Link(Pixel,TEXT("ClothN"),Image(TEXT("T_Draper_N"),SAMPLERTYPE_Masks,-1930,1190));
            }
            if(Is(TEXT("Solid"))||Is(TEXT("Fabric"))||Is(TEXT("Pool"))||Is(TEXT("Bark"))||Is(TEXT("Leaf")))
            {
                Link(Pixel,TEXT("GroundPlan"),Image(TEXT("T_Sward_Site"),SAMPLERTYPE_LinearColor,-2190,1534));
                Link(Pixel,TEXT("Pond"),Parameter(TEXT("Ponding"),-1690,1534));
            }
            if(Is(TEXT("Fabric"))||Is(TEXT("Bark")))
            {
                Link(Pixel,TEXT("SwardAR"),Image(TEXT("T_Sward_AR"),SAMPLERTYPE_Color,-2230,1710));
                Link(Pixel,TEXT("SwardN"),Image(TEXT("T_Sward_N"),SAMPLERTYPE_Masks,-2230,1880));
            }
            if(Is(TEXT("Pool")))
                Link(Pixel,TEXT("Frontage"),Image(TEXT("T_Frontage"),SAMPLERTYPE_Masks,-1970,805));
            Link(Pixel,TEXT("Coord"),UV(0,-1100,-500));
            Link(Pixel,TEXT("Key"),UV(1,-1100,-320));
            Link(Pixel,TEXT("MeterPos"),Point(-1130,-135));
            Link(Pixel,TEXT("Paint"),Image(TEXT("T_Paints"),SAMPLERTYPE_LinearColor,-1510,-3));
            if(!bPerson && !Is(TEXT("Horizon"))&&!Is(TEXT("Proxy"))&&!Is(TEXT("Rain")))
                Link(Pixel,TEXT("Grain"),Image(TEXT("T_Tide"),SAMPLERTYPE_Masks,-1110,77));
            if(Is(TEXT("March")))
            {
                auto* ID=Node<UMaterialExpressionPerInstanceCustomData>(-1780,464);
                ID->DataIndex=0;ID->ConstDefaultValue=0.f;
                Link(Pixel,TEXT("WalkerID"),ID);
            }
            if(bPerson || Is(TEXT("Fabric"))||Is(TEXT("Bark")))
            {
                const FString Atlas=bPerson?TEXT("T_Crowd_"):TEXT("T_Fabric_");
                Link(Pixel,TEXT("Dyes"),Image(Atlas+TEXT("AR"),SAMPLERTYPE_Color,-1510,345));
                Link(Pixel,TEXT("Relief"),Image(Atlas+TEXT("N"),SAMPLERTYPE_Masks,-1110,390));
            }
            if(Is(TEXT("Glass")))
            {
                Link(Pixel,TEXT("PaneAxis"),Parameter(TEXT("PaneAxis"),-1580,1060));
                Link(Pixel,TEXT("PanePoint"),Parameter(TEXT("PanePoint"),-1580,1230));
                Link(Pixel,TEXT("Reversed"),Image(TEXT("RT_ShopWindow"),SAMPLERTYPE_LinearColor,-1710,1400));
            }
            if(bGlass||Is(TEXT("Froth")))
            {
                Link(Pixel,TEXT("Eye"),Node<UMaterialExpressionCameraVectorWS>(-1360,416));
                Link(Pixel,TEXT("SurfaceN"),Node<UMaterialExpressionVertexNormalWS>(-1050,421));
            }
            AddOutput(Pixel,TEXT("Shine"),CMOT_Float1);
            AddOutput(Pixel,TEXT("Micro"),CMOT_Float1);
            AddOutput(Pixel,TEXT("Emit"),CMOT_Float3);
            AddOutput(Pixel,TEXT("Bump"),CMOT_Float3);
            AddOutput(Pixel,TEXT("Alpha"),CMOT_Float1);
            AddOutput(Pixel,TEXT("SpecPower"),CMOT_Float1);
            AddOutput(Pixel,TEXT("Occlusion"),CMOT_Float1);
            Pixel->RebuildOutputs();
            Output(MP_BaseColor,Pixel);
            Output(MP_Metallic,Pixel,1);
            Output(MP_Roughness,Pixel,2);
            Output(MP_EmissiveColor,Pixel,3);
            if(!Is(TEXT("Horizon"))&&!Is(TEXT("Proxy")))Output(MP_Normal,Pixel,4);
            if(bAlpha)Output(MP_Opacity,Pixel,5);
            Output(MP_Specular,Pixel,6);
            if(!bAlpha)Output(MP_AmbientOcclusion,Pixel,7);
            if(bAnimated)
            {
                Code* V=BeginCode(Kind+TEXT(" | displacement in centimetres"),MotionCode,-650,929);
                Link(V,TEXT("State"),History(TEXT("State"),TEXT("PreviousState"),810));
                Link(V,TEXT("Response"),Response);
                if(!bPose)Link(V,TEXT("MeterPos"),Point(-1020,1102));
                if(Is(TEXT("March")))
                {
                    auto* ID=Node<UMaterialExpressionPerInstanceCustomData>(-1250,1374);
                    ID->DataIndex=0;ID->ConstDefaultValue=0.f;
                    Link(V,TEXT("WalkerID"),ID);
                }
                if(bTree||bPose)Link(V,TEXT("Anim"),UV(2,-1055,1260));
                if(bTree)
                {
                    // Custom primitive data avoids a unique material instance per tree.
                    // Slot zero is reserved by the London vegetation vertex path.
                    auto* End=Node<UMaterialExpressionScalarParameter>(-1320,1580);
                    End->ParameterName=TEXT("ThamesWindEndCm"); End->DefaultValue=0.f;
                    End->bUseCustomPrimitiveData=true; End->PrimitiveDataIndex=0;
                    Link(V,TEXT("WindEnd"),End);
                    Link(V,TEXT("WindCamera"),Node<UMaterialExpressionCameraPositionWS>(-1320,1740));
                }
                if(Is(TEXT("Avatar")))Link(V,TEXT("Locomotion"),History(TEXT("Locomotion"),TEXT("PreviousLocomotion"),1460));
                if(bPose)Link(V,TEXT("Pose"),Image(TEXT("T_Motion"),SAMPLERTYPE_LinearColor,-1530,1155));
                V->RebuildOutputs();
                if(bPose||bTree)
                {
                    auto* Transform=Node<UMaterialExpressionTransform>(-315,950);
                    Transform->TransformSourceType=TRANSFORMSOURCE_Instance;
                    Transform->TransformType=TRANSFORM_World;
                    Transform->Input.Connect(0,V);
                    Output(MP_WorldPositionOffset,Transform);
                }
                else Output(MP_WorldPositionOffset,V);
            }
        }
        M->PostEditChange();
        return Save(M);
    }
};
bool BakeShaders()
{
    if(!Get<UTextureRenderTarget2D>(Surfaces+TEXT("RT_ShopWindow")))
    {
        auto* Target=Create<UTextureRenderTarget2D>(Surfaces+TEXT("RT_ShopWindow"));
        Target->ClearColor=FLinearColor::Black;
        Target->RenderTargetFormat=RTF_RGBA16f;
        Target->bAutoGenerateMips=false;
        Target->Filter=TF_Bilinear;
        Target->AddressX=TA_Clamp;
        Target->AddressY=TA_Clamp;
        Target->InitCustomFormat(1152,1152,PF_FloatRGBA,true);
        Target->PostEditChange();
        if(!Save(Target))return false;
    }
    FWorkshop Workshop;
    Workshop.Collection=System();if(!Workshop.Collection)return false;
    if(!FFileHelper::LoadFileToString(Workshop.SurfaceCode,*File(TEXT("scripts/shaders/Surface.hlsl")))||
       !FFileHelper::LoadFileToString(Workshop.MotionCode,*File(TEXT("scripts/shaders/Displace.hlsl")))||
       !FFileHelper::LoadFileToString(Workshop.SkyCode,*File(TEXT("scripts/shaders/Cloud.hlsl"))))return false;
    FString DetailSource;
    if(!FFileHelper::LoadFileToString(DetailSource,*File(TEXT("scripts/shaders/Architecture.hlsl"))))return false;
    if(FParse::Param(*Options,TEXT("Passage103")))
    {
        Workshop.bPassage103=true;
        if(!Workshop.TideStage103(Workshop.SurfaceCode,TEXT("stages/103-orange/Passage103.usf")) ||
           !Workshop.TideStage103(Workshop.MotionCode,TEXT("stages/103-orange/Phase103.usf")))return false;
    }
    Workshop.SurfaceCode.ReplaceInline(TEXT("// @Architecture"),*DetailSource,ESearchCase::CaseSensitive);
    FString List(TEXT("Cloud,Solid,Fabric,Glass,Tide,Pool,Froth,Crowd,March,Avatar,Flag,Leaf,Bark,Bough,Dew,Horizon,Proxy,Rain,Sash"));
    FString Only;if(FParse::Value(*Options,TEXT("Only="),Only))List=Only;
    // FParse::Value terminates at the first comma for an unquoted option.
    // Use '+' between material names on the command line.
    List.ReplaceInline(TEXT("+"),TEXT(","));
    TArray<FString> Names; List.ParseIntoArray(Names,TEXT(","),true);
    TArray<UMaterial*> Generated;
    for(auto& Kind : Names)
    {
        if(!Workshop.Populate(Kind))return false;
        Generated.Add(Workshop.M);
    }
    if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
    bool bSucceeded=true;
    for(UMaterial* M : Generated)
    {
        auto* MaterialResource=M->GetMaterialResource(GMaxRHIShaderPlatform);
        if(!MaterialResource)continue;
        for(const FString& Message:MaterialResource->GetCompileErrors())
        {
            UE_LOG(LogThamesForge,Error,TEXT("%s: %s"),*M->GetName(),*Message);bSucceeded=false;
        }
    }
    return bSucceeded;
}
}
