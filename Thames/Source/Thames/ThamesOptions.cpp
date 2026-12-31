#include "ThamesOptions.h"
#include "ThamesEvents96.h"
#include "ThamesProbes.h"
#include "ThamesMeadow.h"
#include "Engine/World.h"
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
#include "HAL/PlatformApplicationMisc.h"
#include "Misc/FileHelper.h"
#include "Kismet/KismetSystemLibrary.h"

static const TCHAR* SettingsKey=TEXT("Thames.Traveller");
// Keys remain independent of UI order. Read only valid overrides from the player profile.
static constexpr const TCHAR* Layers105[]={
    TEXT("Indirect105"),TEXT("Reflection105"),TEXT("SunShadow105"),TEXT("LocalLights105"),
    TEXT("GroundShade105"),TEXT("VolumeFog105"),TEXT("Foliage105"),TEXT("GrassRange105"),
    TEXT("TurfShadow105"),TEXT("Geometry105"),TEXT("Surfaces105"),TEXT("Halation105"),TEXT("Sharpen105")
};
static_assert(UE_ARRAY_COUNT(Layers105)==FThamesVisual105::N);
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
int32 FThamesOptions::DisplayCap() const
{
    if(Cap>=0)return Cap;
    if(Quality!=0&&!Tune105.Use105)return 0; // Preserve old photography pacing.
    const bool ShortOutput=Resolution==1||Resolution==2;
    const bool Fast=WalkStyle==2&&Upscale==1&&Lumen<=0;
    const bool HighCost=Lumen>0||WalkStyle==0||Upscale>=2;
    if(bFGCapable&&bFrameGen)
    {
        if(ShortOutput)return HighCost?100:120;
        return Fast?120:HighCost?80:90;
    }
    if(ShortOutput)return Fast?80:60;
    return Fast?72:HighCost?48:60;
}
FString FThamesOptions::CapName() const
{
    const int32 Hz=DisplayCap();
    if(!Hz)return Cap<0?TEXT("摄影 · 不限制"):TEXT("不限制");
    if(Cap<0)return FString::Printf(TEXT("稳帧 · %d FPS"),Hz);
    return FString::Printf(TEXT("%d FPS"),Hz);
}
void FThamesOptions::NextCap()
{
    // Step through both even divisors of a 240 Hz monitor and the measured
    // sustained rate at the native 16:10 resolution. Allow uncapped profiling.
    constexpr int32 Values[]={0,60,72,90,100,120,144,-1};
    for(int32 i=0;i<int32(UE_ARRAY_COUNT(Values));++i)
    {
        if(Cap==Values[i]){Cap=Values[(i+1)%UE_ARRAY_COUNT(Values)];return;}
    }
    Cap=-1;
}
void FThamesOptions::Read()
{
    const TCHAR* Args=FCommandLine::Get();
    bTest=FParse::Param(Args,TEXT("SurveyTest"))||FParse::Param(Args,TEXT("RenderOffscreen"))||FParse::Param(Args,TEXT("LondonBench"));
    // Validation can exercise normal persistence only in a separate, explicitly
    // named -UserDir. All other captures leave player settings untouched.
    // New interactive profiles open in the measured 16:10 walk preset.
    // Player settings read below always take priority.
    if(!bTest)
    {
        Quality=0;Upscale=1;WalkStyle=2;Lumen=-1;
        Resolution=0;bFrameGen=true;bReflex=true;Cap=-1;
    }
    bIsolateCars=bTest&&FParse::Param(Args,TEXT("THIsolateCars"));
    bIsolatePeople=bTest&&FParse::Param(Args,TEXT("THIsolatePeople"));
    bIsolateWheel=bTest&&FParse::Param(Args,TEXT("THIsolateWheel"));
    bAuditShadows=bTest&&FParse::Param(Args,TEXT("THAuditShadow"));
    FString Profile;
    if(bTest&&(FParse::Param(Args,TEXT("THPersistence"))||
        (ThamesEvents96::Active()&&FParse::Param(Args,TEXT("THProfileQA96"))))&&FParse::Value(Args,TEXT("UserDir="),Profile))
    {
        Profile=FPaths::ConvertRelativePathToFull(Profile);
        FPaths::NormalizeDirectoryName(Profile);
        bTestProfile=FPaths::GetCleanFilename(Profile).StartsWith(TEXT("ProfileQA_"))&&
            FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Profile);
        THAMES_EVENT96(Display,TEXT("THAMES_PROFILE_ISOLATION pass=%d path=%s"),bTestProfile,*FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()));
    }
    if(!bTest||bTestProfile)
    {
        GConfig->GetInt(SettingsKey,TEXT("Quality"),Quality,GGameUserSettingsIni);
        GConfig->GetInt(SettingsKey,TEXT("GlobalIllumination"),Lumen,GGameUserSettingsIni);
        GConfig->GetInt(SettingsKey,TEXT("WalkStyle"),WalkStyle,GGameUserSettingsIni);
        GConfig->GetBool(SettingsKey,TEXT("Advanced105"),Tune105.Use105,GGameUserSettingsIni);
        for(int32 J=0;J<FThamesVisual105::N;++J){
            int32 Setting=-1;
            GConfig->GetInt(SettingsKey,Layers105[J],Setting,GGameUserSettingsIni);
            Tune105.SetStored(J,Setting);
        }
        GConfig->GetInt(SettingsKey,TEXT("Audio"),Audio,GGameUserSettingsIni);
        GConfig->GetInt(SettingsKey,TEXT("RadioVolume107"),RadioVolume107,GGameUserSettingsIni);
        GConfig->GetInt(SettingsKey,TEXT("CycleVolume105"),CycleVolume105,GGameUserSettingsIni);
        GConfig->GetInt(SettingsKey,TEXT("Upscale"),Upscale,GGameUserSettingsIni);
        GConfig->GetInt(SettingsKey,TEXT("Output"),Resolution,GGameUserSettingsIni);
        GConfig->GetBool(SettingsKey,TEXT("FrameGeneration"),bFrameGen,GGameUserSettingsIni);
        GConfig->GetBool(SettingsKey,TEXT("Reflex"),bReflex,GGameUserSettingsIni);
        GConfig->GetInt(SettingsKey,TEXT("Coat96"),Coat96,GGameUserSettingsIni);
        Coat96=FMath::Clamp(Coat96,0,6);
        auto ReadLens102=[&](const TCHAR* K,int32& Value,int32 Last){
            GConfig->GetInt(SettingsKey,K,Value,GGameUserSettingsIni);
            Value=FMath::Clamp(Value,0,Last);
        };
        ReadLens102(TEXT("BikeLens102"),BikeLens102,3);
        ReadLens102(TEXT("AirLens102"),AirLens102,2);
        ReadLens102(TEXT("AirGear102"),AirGear102,3);
        GConfig->GetInt(SettingsKey,TEXT("Cycle99"),Bike99,GGameUserSettingsIni);
        Bike99=FMath::Clamp(Bike99,0,int32(UE_ARRAY_COUNT(Tune102))-1);
        for(int32 K=0;K<int32(UE_ARRAY_COUNT(Tune102));++K){
            GConfig->GetInt(SettingsKey,*FString::Printf(TEXT("Workshop102_%d"),K),Tune102[K],GGameUserSettingsIni);
            if(Tune102[K]<0||Tune102[K]>=108)Tune102[K]=52;
        }
        GConfig->GetBool(SettingsKey,TEXT("ThirdPerson"),bThird,GGameUserSettingsIni);
        GConfig->GetBool(SettingsKey,TEXT("MinimalMotion"),bStill100,GGameUserSettingsIni);
        GConfig->GetInt(SettingsKey,TEXT("Weather"),Weather,GGameUserSettingsIni);
        GConfig->GetInt(SettingsKey,TEXT("StreetActivity95"),Activity95,GGameUserSettingsIni);
        GConfig->GetInt(SettingsKey,TEXT("Cap"),Cap,GGameUserSettingsIni);
        GConfig->GetFloat(SettingsKey,TEXT("MouseSensitivity"),Sensitivity,GGameUserSettingsIni);
        GConfig->GetFloat(SettingsKey,TEXT("FirstPersonHorizontalFov"),WalkFov,GGameUserSettingsIni);
    }
    // New profiles live in Atelier199. Survey rollback never reads either portrait folder.
    bClassic103=FParse::Param(Args,TEXT("THClassic103"));
    if(!bClassic103)Profile102.Read(!bTest||bTestProfile,Coat96);
    else THAMES_EVENT96(Display,TEXT("C103 classic=101B coat=%d isolated=%d"),Coat96,int(bTestProfile));
    int32 TestActor=0;
    if(!bClassic103&&bTest&&FParse::Value(Args,TEXT("THActor102="),TestActor))Profile102.Person.Dress(FMath::Clamp(TestActor,0,5));
    if(!bClassic103)THAMES_EVENT96(Display,TEXT("C102 profile read present=%d restored=%d cast=%d key=%08X legacy=%d isolated=%d"),int(Profile102.bPresent),int(Profile102.bRecovery),Profile102.Person.Cast(),Profile102.Person.Key(),Coat96,int(bTestProfile));
    int32 FG=int32(bFrameGen),Reflex=int32(bReflex);
    FParse::Value(Args,TEXT("THQuality="),Quality);
    FParse::Value(Args,TEXT("THAA="),Upscale);
    FParse::Value(Args,TEXT("THAudio="),Audio);Audio=FMath::Clamp(Audio,0,2);
    RadioVolume107=FMath::Clamp(RadioVolume107,0,100);
    CycleVolume105=FMath::Clamp(CycleVolume105,0,100);
    FParse::Value(Args,TEXT("THRes="),Resolution);
    FParse::Value(Args,TEXT("THSky="),Weather);
    FParse::Value(Args,TEXT("THStreet95="),Activity95);
    Activity95&=15;
    FParse::Value(Args,TEXT("THFG="),FG);
    FParse::Value(Args,TEXT("THReflex="),Reflex);
    FParse::Value(Args,TEXT("THLumen="),Lumen);
    FParse::Value(Args,TEXT("THWalkStyle="),WalkStyle);
    WalkStyle=FMath::Clamp(WalkStyle,0,2);
    if(bTest)FParse::Value(Args,TEXT("THLampLimit="),TrialLampLimit);
    FParse::Value(Args,TEXT("THPreset="),Preset);
    FParse::Value(Args,TEXT("THLimit="),Cap);
    Lumen=FMath::Clamp(Lumen,-1,2);
    Cap=FMath::Clamp(Cap,-1,480);
    FParse::Value(Args,TEXT("THScale="),RequestedScale);
    FParse::Value(Args,TEXT("THSpeed="),SpeedScale);
    bNoLife=FParse::Param(Args,TEXT("THNoLife"));
    bNoLights=FParse::Param(Args,TEXT("THNoLights"));
    bNoTrees=FParse::Param(Args,TEXT("THNoTrees"));
    bFrameGen=FG!=0;bReflex=Reflex!=0;
    Quality=FMath::Clamp(Quality,0,1);Upscale=FMath::Clamp(Upscale,0,3);
    Resolution=FMath::Clamp(Resolution,0,3);Weather=FMath::Clamp(Weather,1,6);
    Sensitivity=FMath::Clamp(Sensitivity,.014f,1.f);
    WalkFov=FMath::IsFinite(WalkFov)?FMath::Clamp(WalkFov,75.f,105.f):92.f;
    if(FParse::Param(Args,TEXT("THThird")))bThird=true;
    if(FParse::Param(Args,TEXT("THFirst")))bThird=false;
    bScreenSet=FParse::Param(Args,TEXT("windowed"))||FParse::Param(Args,TEXT("RenderOffscreen"))||FParse::Param(Args,TEXT("fullscreen"));
}
void FThamesOptions::Write() const
{
    if(bTest&&!bTestProfile)return;
    GConfig->SetInt(SettingsKey,TEXT("Quality"),Quality,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("GlobalIllumination"),Lumen,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("WalkStyle"),WalkStyle,GGameUserSettingsIni);
    GConfig->SetBool(SettingsKey,TEXT("Advanced105"),Tune105.Use105,GGameUserSettingsIni);
    for(int32 J=0;J<FThamesVisual105::N;++J)
        GConfig->SetInt(SettingsKey,Layers105[J],Tune105.Stored[J],GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("Upscale"),Upscale,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("Output"),Resolution,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("Audio"),Audio,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("RadioVolume107"),RadioVolume107,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("CycleVolume105"),CycleVolume105,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("StreetActivity95"),Activity95,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("Weather"),BeforeTitle?BeforeTitle:Weather,GGameUserSettingsIni);
    GConfig->SetBool(SettingsKey,TEXT("FrameGeneration"),bFrameGen,GGameUserSettingsIni);
    GConfig->SetBool(SettingsKey,TEXT("Reflex"),bReflex,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("Coat96"),Coat96,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("BikeLens102"),BikeLens102,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("AirLens102"),AirLens102,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("AirGear102"),AirGear102,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("Cycle99"),Bike99,GGameUserSettingsIni);
    for(int32 K=0;K<int32(UE_ARRAY_COUNT(Tune102));++K)GConfig->SetInt(SettingsKey,*FString::Printf(TEXT("Workshop102_%d"),K),Tune102[K],GGameUserSettingsIni);
    GConfig->SetBool(SettingsKey,TEXT("ThirdPerson"),bThird,GGameUserSettingsIni);
    GConfig->SetBool(SettingsKey,TEXT("MinimalMotion"),bStill100,GGameUserSettingsIni);
    GConfig->SetInt(SettingsKey,TEXT("Cap"),Cap,GGameUserSettingsIni);
    GConfig->SetFloat(SettingsKey,TEXT("MouseSensitivity"),Sensitivity,GGameUserSettingsIni);
    GConfig->SetFloat(SettingsKey,TEXT("FirstPersonHorizontalFov"),WalkFov,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}
#include "ThamesDisplay82.inl"

void FThamesOptions::Apply(APlayerController* PC,bool Resize)
{
    if(!PC)return;
    bDLSSCapable=UDLSSLibrary::IsDLSSSupported();
    bFGCapable=UStreamlineLibraryDLSSG::IsDLSSGSupported()&&UStreamlineLibraryDLSSG::IsDLSSGModeSupported(EStreamlineDLSSGMode::On2X);
    if(Resize&&!bScreenSet)StartDisplay(PC);
    PC->GetViewportSize(Output.X,Output.Y);if(Output.X<1)Output=Pixels();
    bReflexCapable=UStreamlineLibraryReflex::IsReflexSupported();
    const bool Photo=Quality==1;
    const bool Balanced=!Photo&&WalkStyle>=1;
    using P105=FThamesVisual105;
    const auto Fine=Visual105();
    const int Sun105=Fine[P105::Sun],Lamp105=Fine[P105::Lamps],Bounce105=Fine[P105::Bounce];
    const int Return105=Fine[P105::Glass],Ground105=Fine[P105::Contact],Tex105=Fine[P105::Texture];
    const FString WalkLevel=PC->GetWorld()->GetMapName();
    const bool CityWalk=FPlatformProperties::RequiresCookedData()&&!Photo&&
        (WalkLevel==TEXT("GreenStrand")||WalkLevel==TEXT("GreenReach")||WalkLevel==TEXT("GreenQuays")||WalkLevel==TEXT("InnerGreenQuays")||WalkLevel==TEXT("FinalGreenQuays")||WalkLevel==TEXT("LanesGreenQuays")||WalkLevel==TEXT("SignalsGreenQuays")||WalkLevel==TEXT("PavedGreenQuays")||WalkLevel==TEXT("ClearGreenQuays")||WalkLevel==TEXT("VegaGreenQuays")||WalkLevel==TEXT("CanopyVegaGreenQuays")||WalkLevel==TEXT("Willow91MilesVegaGreenQuays")||WalkLevel==TEXT("Arcade92MilesVegaGreenQuays")||WalkLevel==TEXT("Gullwing93MilesVegaGreenQuays")||WalkLevel==TEXT("Window94MilesVegaGreenQuays")||WalkLevel==TEXT("Street95MilesVegaGreenQuays")||WalkLevel==TEXT("Landing96MilesVegaGreenQuays")||WalkLevel==TEXT("Borough97MilesVegaGreenQuays")||WalkLevel==TEXT("Confluence98MilesVegaGreenQuays")||WalkLevel==TEXT("Confluence98BMilesVegaGreenQuays")||WalkLevel==TEXT("Margins99EMilesVegaGreenQuays")||WalkLevel==TEXT("Dials101MilesVegaGreenQuays")||(WalkLevel.StartsWith(TEXT("Borough103"))&&WalkLevel.EndsWith(TEXT("MilesVegaGreenQuays")))||WalkLevel==TEXT("Crown102RMilesVegaGreenQuays")||WalkLevel==TEXT("Dials101BMilesVegaGreenQuays")||WalkLevel==TEXT("Estuary86MilesVegaGreenQuays")||WalkLevel==TEXT("Gull86MilesVegaGreenQuays")||WalkLevel==TEXT("Wyvil86MilesVegaGreenQuays")||WalkLevel==TEXT("Common86MilesVegaGreenQuays")||WalkLevel==TEXT("Passage86MilesVegaGreenQuays")||WalkLevel==TEXT("Grove86MilesVegaGreenQuays")||WalkLevel==TEXT("Bondway86MilesVegaGreenQuays")||WalkLevel==TEXT("Via86MilesVegaGreenQuays")||WalkLevel==TEXT("Station86MilesVegaGreenQuays")||WalkLevel==TEXT("Baker86MilesVegaGreenQuays")||WalkLevel==TEXT("VaultMilesVegaGreenQuays")||WalkLevel==TEXT("ScreenMilesVegaGreenQuays")||WalkLevel==TEXT("TypeMilesVegaGreenQuays")||WalkLevel==TEXT("BrassMilesVegaGreenQuays")||WalkLevel==TEXT("ParadeMilesVegaGreenQuays")||WalkLevel==TEXT("BladeMilesVegaGreenQuays")||WalkLevel==TEXT("ArcadeMilesVegaGreenQuays")||WalkLevel==TEXT("CourtMilesVegaGreenQuays")||WalkLevel==TEXT("SouthMilesVegaGreenQuays")||WalkLevel==TEXT("MilesVegaGreenQuays"));
    const bool GreenWalk=CityWalk&&!Balanced;
    const bool LegacyPages=FParse::Param(FCommandLine::Get(),TEXT("THGPUBase"));
    const bool UseGardenFix=GreenWalk&&!LegacyPages&&!FParse::Param(FCommandLine::Get(),TEXT("TH75Base"));
    // 82. Share only the visibility and audited displacement bounds across walk styles.
    // Keep fine-only lighting budgets, grass casts, wind range, shadow detail and photo intact.
    const bool FastVisibility=CityWalk&&Balanced&&!LegacyPages&&!FParse::Param(FCommandLine::Get(),TEXT("TH81Visibility"));
    const bool StableVisibility=UseGardenFix||FastVisibility;
    if(auto* Meadow=PC->GetWorld()->GetSubsystem<UThamesMeadow>())Meadow->Select(Photo,bTest,WalkStyle,StableVisibility,Fine);
    const bool EnableGI=Bounce105>0;
    const bool Reflect=Return105>=2;
    const bool Generated=bFGCapable&&bFrameGen&&DisplayPhase==0;
    // Native frames are paced by UE. With DLSS-G 2X the integrated Reflex
    // limiter already accepts a presented-frame target. Never double it.
    Number(TEXT("t.Streamline.Reflex.HandleMaxTickRate"),(Generated||DisplayCap()==0)?1:0);
    Number(TEXT("r.VSync"),0);Number(TEXT("t.MaxFPS"),DisplayCap());
    Number(TEXT("r.DynamicRes.OperationMode"),0);
    Number(TEXT("r.DefaultFeature.MotionBlur"),0);
    Number(TEXT("r.MotionBlurQuality"),0);
    Number(TEXT("r.DepthOfFieldQuality"),Photo?2:0);
    Number(TEXT("r.SceneColorFringeQuality"),0);
    Number(TEXT("r.MaxAnisotropy"),Fine.Filter());
    Number(TEXT("r.Streaming.PoolSize"),Fine.MiB());
    Number(TEXT("r.Streaming.LimitPoolSizeToVRAM"),1);
    Number(TEXT("r.Streaming.FramesForFullUpdate"),Tex105==3?4:6);
    Number(TEXT("r.Streaming.Boost"),Tex105==3?1.3f:Tex105==0?.86f:1.f);
    Number(TEXT("r.Streaming.MaxTempMemoryAllowed"),96);
    Number(TEXT("r.Streaming.MipBias"),0);
    Number(TEXT("r.ViewDistanceScale"),1.f);
    Number(TEXT("r.Nanite.MaxPixelsPerEdge"),Fine.Edge());
    Number(TEXT("r.LODDistanceScale"),1.f);
    Number(TEXT("r.ShadowQuality"),Sun105==3?5:4);
    Number(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),Fine.Bias());
    Number(TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"),Lamp105==3?0.f:Lamp105<2?1.63f:1.25f);
    Number(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),Sun105==3?6:Sun105<2?1:2);
    Number(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),Sun105==3?6:Sun105<2?2:3);
    Number(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayLocal"),Lamp105<2?2:8);
    Number(TEXT("r.Shadow.Virtual.SMRT.RayCountLocal"),Lamp105==3?4:1);
    Number(TEXT("r.Shadow.Virtual.MaxPhysicalPages"),Sun105==3||Lamp105==3?2304:1472);
    // GreenStrand's detailed walk casts individual blades. Keep all detail pages, wind
    // and casts, but do not submit non-Nanite geometry to coarse-only fog pages.
    // Always restore the original policy when switching to photography or another preset.
    if(FPlatformProperties::RequiresCookedData())
    {
        Number(TEXT("r.Shadow.Virtual.NonNanite.IncludeInCoarsePages"),GreenWalk&&!LegacyPages?0:1);
        // UE-347709: avoid the main-view HZB staging-surface readback on the RT.
        // 0 selects hardware queries. Keep their normal one-frame history and
        // leave occlusion, Nanite and shadow culling enabled.
        Number(TEXT("r.HZBOcclusion"),StableVisibility?0:1);
        // The sun stays fixed within a weather preset. Give animated shadow pages
        // their own hierarchical depth buffer without lowering shadow resolution.
        Number(TEXT("r.Shadow.Virtual.DynamicHZB"),StableVisibility?1:0);
        // Keep two levels of animated shadow overlap beyond the WPO range.
        // This only affects sun clipmaps, never the visible mesh or its LOD.
        const bool bWind=UseGardenFix&&!FParse::Param(FCommandLine::Get(),TEXT("TH77Wind"));
        Number(TEXT("r.Shadow.Virtual.Clipmap.WPODisableDistance.LodBias"),bWind?2:3);
        // UE 5.8 previous-frame Nanite cluster feedback. The load heuristic
        // is dimensionless. This does not enable dynamic screen resolution or
        // change the page pool / memory-pressure fallback. Respect a separate
        // time budget if the renderer already uses one.
        const auto* Timed=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.DynamicRes.TimeBudgetMs"));
        const bool bLoad=UseGardenFix&&Timed&&Timed->GetFloat()<=0.f&&
            !FParse::Param(FCommandLine::Get(),TEXT("TH77Budget"));
        Number(TEXT("r.Shadow.Virtual.DynamicRes.MaxComputeResolutionLodBiasDirectional"),bLoad?.38f:99999.f);
        Number(TEXT("r.Shadow.Virtual.DynamicRes.MaxComputeResolutionLodBiasLocal"),bLoad?.20f:99999.f);
        Number(TEXT("r.Shadow.Virtual.DynamicRes.LoadBudget"),bLoad?1.5f:0.f);
    }
    Number(TEXT("r.DynamicGlobalIlluminationMethod"),EnableGI?1:0);
    Number(TEXT("r.ReflectionMethod"),Reflect?1:2);
    Number(TEXT("r.Lumen.DiffuseIndirect.Allow"),EnableGI?1:0);
    Number(TEXT("r.Lumen.Reflections.Allow"),Reflect?1:0);
    Number(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),Bounce105==3?16:32);
    Number(TEXT("r.Lumen.Reflections.DownsampleFactor"),Return105==3?1:2);
    Number(TEXT("r.Lumen.Reflections.MaxRoughnessToTrace"),Return105==3?.415f:.276f);
    Number(TEXT("r.Lumen.TranslucencyReflections.FrontLayer.Enable"),Return105==3?1:0);
    // The full-resolution probe cache is for photography. Keep the user-selected
    // GI and reflection methods, giving interactive views the UE High budgets.
    const bool bEconomy=Bounce105==1;
    // GreenStrand already uses global distance fields. Keep the tracing
    // settings, screen probe count, filters and reflection reconstruction taps.
    const bool bWalkGI=Bounce105==2&&(UseGardenFix||Tune105.Use105||Tune105.Stored[P105::Bounce]>=0)&&!FParse::Param(FCommandLine::Get(),TEXT("TH77GI"));
    if(FPlatformProperties::RequiresCookedData())
    {
        // UE's opaque rough reflection path only, starting at roughness .2.
        // Mirror-like surfaces and translucent front layers don't use this shortcut.
        Number(TEXT("r.Lumen.Reflections.RadianceCache"),bWalkGI&&Reflect?1:0);
    }
    Number(TEXT("r.LumenScene.DirectLighting.MaxLightsPerTile"),bEconomy?4:8);
    Number(TEXT("r.LumenScene.DirectLighting.UpdateFactor"),bEconomy?64:32);
    Number(TEXT("r.LumenScene.Radiosity.UpdateFactor"),bEconomy?128:64);
    Number(TEXT("r.LumenScene.Radiosity.ProbeSpacing"),bEconomy?8:4);
    Number(TEXT("r.LumenScene.Radiosity.HemisphereProbeResolution"),(bEconomy||bWalkGI)?3:4);
    Number(TEXT("r.Lumen.TraceMeshSDFs.Allow"),bEconomy?0:1);
    Number(TEXT("r.Lumen.ScreenProbeGather.RadianceCache.ProbeResolution"),(bEconomy||bWalkGI)?16:32);
    Number(TEXT("r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget"),bEconomy?100:150);
    Number(TEXT("r.Lumen.ScreenProbeGather.SpatialFilterNumPasses"),bEconomy?2:3);
    Number(TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.DownsampleFactor"),Ground105<3?2:1);
    Number(TEXT("r.Lumen.Reflections.MaxRoughnessToTraceForFoliage"),(bEconomy&&Return105!=3)?.06f:.4f);
    Number(TEXT("r.Lumen.Reflections.ScreenSpaceReconstruction.NumSamples"),(bEconomy&&Return105!=3)?3:5);
    Number(TEXT("r.AOQuality"),Ground105<2?1:2);
    Number(TEXT("r.DistanceFieldAO"),EnableGI?0:1);
    Number(TEXT("r.AmbientOcclusionLevels"),Ground105==3?3:Ground105<2?1:2);
    const bool PrevSSR=Tune105.Stored[P105::Glass]<0&&!Tune105.Use105;
    Number(TEXT("r.SSR.HalfResSceneColor"),PrevSSR?int(Balanced):int(Return105==0));
    Number(TEXT("r.SSR.Quality"),PrevSSR?(Photo?4:Fine.Tier==0?2:3):Return105==3?4:Return105?3:2);
    Number(TEXT("r.SSR.Temporal"),1);
    Number(TEXT("r.VolumetricFog"),Fine[P105::Mist]?1:0);
    Number(TEXT("r.VolumetricFog.GridPixelSize"),Fine.Pixel());
    Number(TEXT("r.VolumetricFog.GridSizeZ"),Fine.Layers());
    const int Bloom105=Fine[P105::Glow];
    Number(TEXT("r.BloomQuality"),Bloom105==4?5:Bloom105);
    Number(TEXT("r.Tonemapper.Quality"),5);
    Number(TEXT("r.Tonemapper.Sharpen"),Fine.Detail());
    if(bTest)ThamesProbes::Graphics(&FThamesOptions::Number);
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
    bUsingFG=Generated;
    const bool bBoost=(bTest&&ThamesProbes::Name()==TEXT("boost"))||
        (Cap<0&&!Photo&&bUsingFG&&!FPlatformMisc::IsRunningOnBattery());
    if(bReflexCapable)UStreamlineLibraryReflex::SetReflexMode((bReflex||bUsingFG)?(bBoost?EStreamlineReflexMode::Boost:EStreamlineReflexMode::Enabled):EStreamlineReflexMode::Off);
    if(bFGCapable)UStreamlineLibraryDLSSG::SetDLSSGMode(bUsingFG?EStreamlineDLSSGMode::On2X:EStreamlineDLSSGMode::Off);
    THAMES_EVENT96(Display,TEXT("THAMES_PROFILE quality=%d sky=%d output=%d,%d AA=%s fraction=%.5f availableDLSS=%d enabled=%d requestedFG=%d supportedFG=%d mode=%d reflex=%d GI=%d reflections=%d"),
           Quality,Weather,Output.X,Output.Y,*ResolveName(),Screen,bDLSSCapable,bDLSSCapable&&UDLSSLibrary::IsDLSSEnabled(),bFrameGen,bFGCapable,
           bFGCapable?int(UStreamlineLibraryDLSSG::GetDLSSGMode()):0,bReflexCapable?int(UStreamlineLibraryReflex::GetReflexMode()):0,EnableGI,Reflect);
    if(bTest&&FParse::Param(FCommandLine::Get(),TEXT("THSettings105"))){
        auto Read105=[](const TCHAR* Key)->double{
            if(auto* V=IConsoleManager::Get().FindConsoleVariable(Key))return V->GetFloat();
            return -111.;
        };
        int32 Tree105=-1,Turf105=-1,Cast105=-1;
        if(auto* Meadow=PC->GetWorld()->GetSubsystem<UThamesMeadow>())Meadow->Current105(Tree105,Turf105,Cast105);
        FString Entries;
        for(int X:Fine.Steps)Entries.AppendChar(TCHAR('0'+X));
        THAMES_EVENT96(Display,TEXT("DETAIL105 mode=%d seed=%d mix=%s key=%d sun=%.2f lamp=%.2f vol=%.0f grid=%.0f gi=%.0f bounce=%.0f glass=%.0f refl=%.0f model=%.2f tex=%.0f pool=%.0f blade=%d tree=%d turf=%d glow=%.0f edge=%.3f width=%d height=%d aa=%d gen=%d cap=%d"),
            Fine.Match(),Fine.Tier,*Entries,Lumen,Read105(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional")),
            Read105(TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal")),Read105(TEXT("r.VolumetricFog")),Read105(TEXT("r.VolumetricFog.GridPixelSize")),
            Read105(TEXT("r.DynamicGlobalIlluminationMethod")),Read105(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor")),
            Read105(TEXT("r.ReflectionMethod")),Read105(TEXT("r.Lumen.Reflections.DownsampleFactor")),Read105(TEXT("r.Nanite.MaxPixelsPerEdge")),
            Read105(TEXT("r.MaxAnisotropy")),Read105(TEXT("r.Streaming.PoolSize")),Cast105,Tree105,Turf105,
            Read105(TEXT("r.BloomQuality")),Read105(TEXT("r.Tonemapper.Sharpen")),Output.X,Output.Y,Upscale,int(bUsingFG),Cap);
    }
    bApplied=true;
}
void FThamesOptions::Recheck(APlayerController* PC)
{
    if(!PC)return;
    FIntPoint Size;
    PC->GetViewportSize(Size.X,Size.Y);
    if(bManagedDisplay)UpdateDisplay(PC,Size);
    if(DisplayPhase!=0)return;
    if(Size.X>16&&Size.Y>16&&(!bApplied||Size!=Output))Apply(PC,false);
}
