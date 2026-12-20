#include "ThamesOptions.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "DLSSLibrary.h"
#include "StreamlineLibraryDLSSG.h"
#include "StreamlineLibraryReflex.h"
#include "UnrealClient.h"
#include "Kismet/KismetSystemLibrary.h"

static const TCHAR* SettingsKey=TEXT("Thames.Traveller");
FString FThamesOptions::ResolveName() const
{
    if(!bUsingDLSS)return TEXT("TSR");
    return Upscale==1?TEXT("DLSS Balanced"):Upscale==3?TEXT("DLAA"):TEXT("DLSS Quality");
}
FIntPoint FThamesOptions::Pixels() const
{
    static const FIntPoint Targets[]={FIntPoint(2560,1600),FIntPoint(1920,1200),FIntPoint(1920,1080),FIntPoint(2560,1440)};
    return Targets[FMath::Clamp(Resolution,0,3)];
}
void FThamesOptions::Number(const TCHAR* Name,float Value)
{
    if(IConsoleVariable* C=IConsoleManager::Get().FindConsoleVariable(Name))C->Set(Value,ECVF_SetByCode);
}
void FThamesOptions::Read()
{
    const TCHAR* Args=FCommandLine::Get();
    bTest=FParse::Param(Args,TEXT("SurveyTest"))||FParse::Param(Args,TEXT("RenderOffscreen"))||FParse::Param(Args,TEXT("LondonBench"));
    // Validation can exercise normal persistence only in a separate, explicitly
    // named -UserDir. All other captures leave player settings untouched.
    // New interactive profiles open in the measured 16:10 walk preset.
    // Player settings read below always take priority.
    if(!bTest){Quality=0;bFrameGen=true;}
    bIsolateCars=bTest&&FParse::Param(Args,TEXT("THIsolateCars"));
    bIsolatePeople=bTest&&FParse::Param(Args,TEXT("THIsolatePeople"));
    bIsolateWheel=bTest&&FParse::Param(Args,TEXT("THIsolateWheel"));
    bAuditShadows=bTest&&FParse::Param(Args,TEXT("THAuditShadow"));
    bLegacyVegetation=FParse::Param(Args,TEXT("THLegacyVegetation"));
    FString Profile;
    if(bTest&&FParse::Param(Args,TEXT("THPersistence"))&&FParse::Value(Args,TEXT("UserDir="),Profile))
    {
        Profile=FPaths::ConvertRelativePathToFull(Profile);
        FPaths::NormalizeDirectoryName(Profile);
        bTestProfile=FPaths::GetCleanFilename(Profile).StartsWith(TEXT("ProfileQA_"))&&
            FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Profile);
        UE_LOG(LogTemp,Display,TEXT("THAMES_PROFILE_ISOLATION pass=%d path=%s"),bTestProfile,*FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()));
    }
    if(!bTest||bTestProfile)
    {
        GConfig->GetInt(SettingsKey,TEXT("Quality"),Quality,GGameUserSettingsIni);
        GConfig->GetInt(SettingsKey,TEXT("Audio"),Audio,GGameUserSettingsIni);
        GConfig->GetInt(SettingsKey,TEXT("Upscale"),Upscale,GGameUserSettingsIni);
        GConfig->GetInt(SettingsKey,TEXT("Output"),Resolution,GGameUserSettingsIni);
        GConfig->GetBool(SettingsKey,TEXT("FrameGeneration"),bFrameGen,GGameUserSettingsIni);
        GConfig->GetBool(SettingsKey,TEXT("Reflex"),bReflex,GGameUserSettingsIni);
        GConfig->GetBool(SettingsKey,TEXT("ThirdPerson"),bThird,GGameUserSettingsIni);
        GConfig->GetInt(SettingsKey,TEXT("Weather"),Weather,GGameUserSettingsIni);
        GConfig->GetInt(SettingsKey,TEXT("Cap"),Cap,GGameUserSettingsIni);
        GConfig->GetFloat(SettingsKey,TEXT("MouseSensitivity"),Sensitivity,GGameUserSettingsIni);
    }
    int32 FG=int32(bFrameGen),Reflex=int32(bReflex);
    FParse::Value(Args,TEXT("THQuality="),Quality);
    FParse::Value(Args,TEXT("THAA="),Upscale);
    FParse::Value(Args,TEXT("THAudio="),Audio);Audio=FMath::Clamp(Audio,0,2);
    FParse::Value(Args,TEXT("THRes="),Resolution);
    FParse::Value(Args,TEXT("THSky="),Weather);
    FParse::Value(Args,TEXT("THFG="),FG);
    FParse::Value(Args,TEXT("THReflex="),Reflex);
    FParse::Value(Args,TEXT("THLumen="),Lumen);
    FParse::Value(Args,TEXT("THPreset="),Preset);
    FParse::Value(Args,TEXT("THLimit="),Cap);
    FParse::Value(Args,TEXT("THScale="),RequestedScale);
    FParse::Value(Args,TEXT("THSpeed="),SpeedScale);
    bNoLife=FParse::Param(Args,TEXT("THNoLife"));
    bNoLights=FParse::Param(Args,TEXT("THNoLights"));
    bNoTrees=FParse::Param(Args,TEXT("THNoTrees"));
    bFrameGen=FG!=0;bReflex=Reflex!=0;
    Quality=FMath::Clamp(Quality,0,1);Upscale=FMath::Clamp(Upscale,0,3);
    Resolution=FMath::Clamp(Resolution,0,3);Weather=FMath::Clamp(Weather,1,6);
    Sensitivity=FMath::Clamp(Sensitivity,.014f,1.f);
    if(FParse::Param(Args,TEXT("THThird")))bThird=true;
    if(FParse::Param(Args,TEXT("THFirst")))bThird=false;
    bScreenSet=FParse::Param(Args,TEXT("windowed"))||FParse::Param(Args,TEXT("RenderOffscreen"))||FParse::Param(Args,TEXT("fullscreen"));
}
void FThamesOptions::Write() const
{
    if(bTest&&!bTestProfile)return;
    GConfig->SetInt(SettingsKey,TEXT("Quality"),Quality,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("Upscale"),Upscale,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("Output"),Resolution,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("Audio"),Audio,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("Weather"),BeforeTitle?BeforeTitle:Weather,GGameUserSettingsIni);
    GConfig->SetBool(SettingsKey,TEXT("FrameGeneration"),bFrameGen,GGameUserSettingsIni);
    GConfig->SetBool(SettingsKey,TEXT("Reflex"),bReflex,GGameUserSettingsIni);
    GConfig->SetBool(SettingsKey,TEXT("ThirdPerson"),bThird,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("Cap"),Cap,GGameUserSettingsIni);
    GConfig->SetFloat(SettingsKey,TEXT("MouseSensitivity"),Sensitivity,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}
void FThamesOptions::Apply(APlayerController* PC,bool Resize)
{
    if(!PC)return;
    if(Resize&&!bScreenSet)
    {
        if(UGameUserSettings* User=GEngine->GetGameUserSettings())
        {
            const FIntPoint Selected=Pixels();
            const FIntPoint Desktop=User->GetDesktopResolution();
            User->SetScreenResolution(Selected);
            User->SetFullscreenMode(Selected==Desktop?EWindowMode::WindowedFullscreen:EWindowMode::Fullscreen);
            User->SetVSyncEnabled(false);
            User->ApplyResolutionSettings(false);
            User->ConfirmVideoMode();
            if(!bTest)User->SaveSettings();
        }
    }
    PC->GetViewportSize(Output.X,Output.Y);if(Output.X<1)Output=Pixels();
    bDLSSCapable=UDLSSLibrary::IsDLSSSupported();
    bFGCapable=UStreamlineLibraryDLSSG::IsDLSSGSupported()&&UStreamlineLibraryDLSSG::IsDLSSGModeSupported(EStreamlineDLSSGMode::On2X);
    bReflexCapable=UStreamlineLibraryReflex::IsReflexSupported();
    const bool Photo=Quality==1;
    const bool EnableGI=Lumen<0?Photo:Lumen>0;
    const bool Reflect=Lumen<0?Photo:Lumen>1;
    Number(TEXT("r.VSync"),0);Number(TEXT("t.MaxFPS"),Cap);
    Number(TEXT("r.DynamicRes.OperationMode"),0);
    Number(TEXT("r.DefaultFeature.MotionBlur"),0);
    Number(TEXT("r.MotionBlurQuality"),0);
    Number(TEXT("r.DepthOfFieldQuality"),Photo?2:0);
    Number(TEXT("r.SceneColorFringeQuality"),0);
    Number(TEXT("r.MaxAnisotropy"),16);
    Number(TEXT("r.Streaming.PoolSize"),Photo?1856:1536);
    Number(TEXT("r.Streaming.LimitPoolSizeToVRAM"),1);
    Number(TEXT("r.Streaming.FramesForFullUpdate"),Photo?4:6);
    Number(TEXT("r.Streaming.Boost"),Photo?1.3f:1.f);
    Number(TEXT("r.Streaming.MaxTempMemoryAllowed"),96);
    Number(TEXT("r.Streaming.MipBias"),0);
    Number(TEXT("r.ViewDistanceScale"),1.f);
    Number(TEXT("r.Nanite.MaxPixelsPerEdge"),Photo?.68f:1.16f);
    Number(TEXT("r.LODDistanceScale"),1.f);
    Number(TEXT("r.ShadowQuality"),Photo?5:4);
    Number(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),Photo?-1.f:.52f);
    Number(TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"),Photo?0.f:1.25f);
    Number(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),Photo?6:2);
    Number(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),Photo?6:3);
    Number(TEXT("r.Shadow.Virtual.SMRT.RayCountLocal"),Photo?4:1);
    Number(TEXT("r.Shadow.Virtual.MaxPhysicalPages"),Photo?2304:1472);
    if(!bLegacyVegetation)Number(TEXT("r.Shadow.Virtual.Clipmap.WPODisableDistance.LodBias"),Photo?3:2);
    Number(TEXT("r.DynamicGlobalIlluminationMethod"),EnableGI?1:0);
    Number(TEXT("r.ReflectionMethod"),Reflect?1:2);
    Number(TEXT("r.Lumen.DiffuseIndirect.Allow"),EnableGI?1:0);
    Number(TEXT("r.Lumen.Reflections.Allow"),Reflect?1:0);
    Number(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),Photo?16:32);
    Number(TEXT("r.Lumen.Reflections.DownsampleFactor"),Photo?1:2);
    Number(TEXT("r.Lumen.Reflections.MaxRoughnessToTrace"),Photo?.415f:.276f);
    Number(TEXT("r.Lumen.TranslucencyReflections.FrontLayer.Enable"),Photo?1:0);
    Number(TEXT("r.DistanceFieldAO"),EnableGI?0:1);
    Number(TEXT("r.AmbientOcclusionLevels"),Photo?3:2);
    Number(TEXT("r.SSR.Quality"),Photo?4:3);
    Number(TEXT("r.SSR.Temporal"),1);
    Number(TEXT("r.VolumetricFog"),1);
    Number(TEXT("r.VolumetricFog.GridPixelSize"),Photo?8:16);
    Number(TEXT("r.VolumetricFog.GridSizeZ"),Photo?96:64);
    Number(TEXT("r.BloomQuality"),Photo?5:3);
    Number(TEXT("r.Tonemapper.Quality"),5);
    Number(TEXT("r.Tonemapper.Sharpen"),Photo?.23f:.35f);
    UDLSSMode Mode=Upscale==1?UDLSSMode::Balanced:Upscale==3?UDLSSMode::DLAA:UDLSSMode::Quality;
    bUsingDLSS=bDLSSCapable && Upscale!=2;
    Screen=Upscale==3?100.f:66.66667f;
    if(bUsingDLSS)
    {
        bool Supported=false,Fixed=false;
        float Min=0,Max=0,Percent=0,Sharp=0;
        UDLSSLibrary::GetDLSSModeInformation(Mode,FVector2D(Output),Supported,Percent,Fixed,Min,Max,Sharp);
        bUsingDLSS=Supported;
        if(Supported&&Percent>0)Screen=Percent;
    }
    if(RequestedScale>0&&!bUsingDLSS)Screen=FMath::Clamp(RequestedScale,40.f,150.f);
    Number(TEXT("r.AntiAliasingMethod"),4);
    Number(TEXT("r.ScreenPercentage.Default.Desktop.Mode"),0);
    Number(TEXT("r.TemporalAA.Upsampling"),1);
    if(bDLSSCapable)
    {
        Number(TEXT("r.NGX.DLSS.Preset"),Preset);
        UDLSSLibrary::EnableDLSS(bUsingDLSS);
    }
    Number(TEXT("r.ScreenPercentage"),Screen);
    bUsingFG=bFGCapable&&bFrameGen;
    if(bReflexCapable)UStreamlineLibraryReflex::SetReflexMode((bReflex||bUsingFG)?EStreamlineReflexMode::Enabled:EStreamlineReflexMode::Off);
    if(bFGCapable)UStreamlineLibraryDLSSG::SetDLSSGMode(bUsingFG?EStreamlineDLSSGMode::On2X:EStreamlineDLSSGMode::Off);
    UE_LOG(LogTemp,Display,TEXT("THAMES_PROFILE quality=%d sky=%d output=%d,%d AA=%s fraction=%.5f availableDLSS=%d enabled=%d requestedFG=%d supportedFG=%d mode=%d reflex=%d GI=%d reflections=%d"),
           Quality,Weather,Output.X,Output.Y,*ResolveName(),Screen,bDLSSCapable,bDLSSCapable&&UDLSSLibrary::IsDLSSEnabled(),bFrameGen,bFGCapable,
           bFGCapable?int(UStreamlineLibraryDLSSG::GetDLSSGMode()):0,bReflexCapable?int(UStreamlineLibraryReflex::GetReflexMode()):0,EnableGI,Reflect);
    bApplied=true;
}
void FThamesOptions::Recheck(APlayerController* PC)
{
    if(!PC)return;
    FIntPoint Size;
    PC->GetViewportSize(Size.X,Size.Y);
    if(Size.X>16&&Size.Y>16&&(!bApplied||Size!=Output))Apply(PC,false);
}
