#pragma once
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/IConsoleManager.h"

// Test-only switches. Player settings and the photographic preset never inherit an experiment.
namespace ThamesProbes
{
    inline const FString& Name()
    {
        static const FString Selected=[]()
        {
            FString Test;
            const TCHAR* Args=FCommandLine::Get();
            if(FParse::Param(Args,TEXT("SurveyTest"))) FParse::Value(Args,TEXT("THProbe="),Test);
            return Test;
        }();
        return Selected;
    }
    inline bool Hide(const FName Layer,const FName Survey)
    {
        const FString& P=Name();
        if(P.IsEmpty())return false;
        if(P==TEXT("books"))return Layer!=TEXT("Walk")&&Survey.ToString().StartsWith(TEXT("Fin_Books_"));
        if(P==TEXT("sashes"))return Layer==TEXT("Terraces");
        if(P==TEXT("furniture"))return Layer==TEXT("Detail");
        if(P==TEXT("quays"))return Layer==TEXT("Horizon")||Layer==TEXT("Vista");
        if(P==TEXT("blocks"))return Layer==TEXT("Blocks")||Layer==TEXT("Terraces");
        if(P==TEXT("water"))return Layer==TEXT("Water");
        if(P==TEXT("street"))return Layer==TEXT("Street");
        if(P==TEXT("monuments"))return Layer==TEXT("Monument");
        if(P==TEXT("trees"))return Layer==TEXT("Foliage");
        if(P==TEXT("turfOnly"))return Layer==TEXT("Detail") &&
            (Survey.ToString().StartsWith(TEXT("Fin_Blades_"))||Survey.ToString().StartsWith(TEXT("Fin_Meadow_")));
        if(P==TEXT("oldCanopy"))return Layer==TEXT("Foliage")&&!Survey.ToString().StartsWith(TEXT("Fin_"));
        if(P==TEXT("newCanopy"))return Layer==TEXT("Foliage")&&Survey.ToString().StartsWith(TEXT("Fin_"));
        return false;
    }
    inline void Graphics(void (*Set)(const TCHAR*,float))
    {
        const FString& P=Name();
        // Measurement only. Diagnostic captures never count toward acceptance.
        if(P==TEXT("farCost"))
        {
            if(IConsoleObject* Variable=IConsoleManager::Get().FindConsoleObject(TEXT("wp.Runtime.HLOD")))
                if(IConsoleCommand* Command=Variable->AsCommand())
                    Command->Execute({TEXT("0")},nullptr,*GLog);
        }
        if(P==TEXT("subpixel"))
        {
            Set(TEXT("r.Shadow.Virtual.NonNanite.IncludeInCoarsePages"),0);
            Set(TEXT("r.Shadow.Virtual.NonNanite.UseRadiusThreshold"),1);
            Set(TEXT("r.Shadow.RadiusThreshold"),.035f);
            Set(TEXT("r.Shadow.Virtual.Clipmap.WPODisableDistance.LodBias"),1);
        }
        if(P==TEXT("adaptiveTiles"))
        {
            Set(TEXT("r.VRS.Enable"),1);
            Set(TEXT("r.VRS.EnableSoftware"),1);
            Set(TEXT("r.VRS.ContrastAdaptiveShading"),1);
            Set(TEXT("r.VRS.EnableImage"),1);
            Set(TEXT("r.Nanite.SoftwareVRS"),1);
            Set(TEXT("r.VRS.BasePass"),2);
            Set(TEXT("r.VRS.NaniteEmitGBuffer"),2);
        }
        if(P==TEXT("shadowCache"))
        {
            Set(TEXT("r.Shadow.Virtual.Clipmap.WPODisableDistance.LodBias"),0);
            Set(TEXT("r.Shadow.Virtual.NonNanite.IncludeInCoarsePages"),0);
            Set(TEXT("r.Shadow.Virtual.MarkCoarsePagesDirectional"),0);
            Set(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),1);
        }
        if(P==TEXT("fog"))Set(TEXT("r.VolumetricFog"),0);
        if(P==TEXT("mirror"))Set(TEXT("r.SSR.Quality"),0);
        if(P==TEXT("ao"))Set(TEXT("r.DistanceFieldAO"),0);
        if(P==TEXT("shadow"))Set(TEXT("r.ShadowQuality"),0);
        if(P==TEXT("shade2"))Set(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),1.5f);
        if(P==TEXT("contact"))Set(TEXT("r.ContactShadows"),0);
        if(P==TEXT("ao2"))Set(TEXT("r.AmbientOcclusionLevels"),0);
        if(P==TEXT("reduce"))Set(TEXT("r.Nanite.MaxPixelsPerEdge"),1.5f);
        if(P==TEXT("nanoBudget"))
        {
            Set(TEXT("r.Nanite.PrimaryRaster.PixelsPerEdgeScaling"),74);
            Set(TEXT("r.Nanite.PrimaryRaster.TimeBudgetMs"),1.55f);
            Set(TEXT("r.Nanite.ShadowRaster.PixelsPerEdgeScaling"),64);
            Set(TEXT("r.Nanite.ShadowRaster.TimeBudgetMs"),.65f);
        }
        if(P==TEXT("shortRange"))Set(TEXT("r.ViewDistanceScale"),.56f);
        if(P==TEXT("engineCap"))Set(TEXT("t.Streamline.Reflex.HandleMaxTickRate"),0);
        if(P==TEXT("nearBudget"))
        {
            Set(TEXT("r.Nanite.MaxPixelsPerEdge"),1.36f);
            Set(TEXT("r.SSR.Quality"),2);
            Set(TEXT("r.BloomQuality"),2);
            Set(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),1);
            Set(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayLocal"),1);
        }
        if(P==TEXT("uncovered"))
        {
            Set(TEXT("r.AllowOcclusionQueries"),0);
            Set(TEXT("r.HZBOcclusion"),0);
            Set(TEXT("r.Nanite.Culling.HZB"),0);
        }
        if(P==TEXT("lightBudget"))
        {
            Set(TEXT("r.LumenScene.DirectLighting.MaxLightsPerTile"),4);
            Set(TEXT("r.LumenScene.DirectLighting.UpdateFactor"),64);
            Set(TEXT("r.LumenScene.Radiosity.UpdateFactor"),128);
            Set(TEXT("r.LumenScene.Radiosity.ProbeSpacing"),8);
            Set(TEXT("r.LumenScene.Radiosity.HemisphereProbeResolution"),3);
            Set(TEXT("r.Lumen.TraceMeshSDFs.Allow"),0);
            Set(TEXT("r.Lumen.ScreenProbeGather.RadianceCache.ProbeResolution"),16);
            Set(TEXT("r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget"),100);
            Set(TEXT("r.Lumen.ScreenProbeGather.SpatialFilterNumPasses"),2);
            Set(TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.DownsampleFactor"),2);
            Set(TEXT("r.Lumen.Reflections.MaxRoughnessToTraceForFoliage"),.06f);
            Set(TEXT("r.Lumen.Reflections.ScreenSpaceReconstruction.NumSamples"),3);
        }
        if(P==TEXT("tileShadows")||P==TEXT("fastBudget"))
        {
            Set(TEXT("r.Shadow.Virtual.NonNanite.IncludeInCoarsePages"),0);
            Set(TEXT("r.Shadow.Virtual.MarkCoarsePagesDirectional"),0);
            Set(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),1);
            Set(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayLocal"),1);
        }
        if(P==TEXT("fastBudget"))
        {
            Set(TEXT("r.Nanite.MaxPixelsPerEdge"),1.36f);
            Set(TEXT("r.AmbientOcclusion.HalfRes"),1);
            Set(TEXT("r.BloomQuality"),2);
            Set(TEXT("r.SSR.Quality"),1);
        }
        if(P==TEXT("aoSoft"))
        {
            Set(TEXT("r.DistanceFieldAO"),0);
            Set(TEXT("r.AmbientOcclusionLevels"),2);
        }
        if(P==TEXT("lights"))Set(TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"),2.f);
        if(P==TEXT("vrs"))Set(TEXT("r.VRS.ContrastAdaptiveShading"),0);
        if(P==TEXT("ssrHalf"))Set(TEXT("r.SSR.HalfResSceneColor"),1);
        if(P==TEXT("aoMid"))Set(TEXT("r.AOQuality"),1);
        if(P==TEXT("lamps20"))Set(TEXT("th.LightLimit"),20);
        if(P==TEXT("lamps30"))Set(TEXT("th.LightLimit"),30);
        if(P==TEXT("occlusion"))Set(TEXT("r.AmbientOcclusionLevels"),1);
        if(P==TEXT("gloss"))Set(TEXT("r.SSR.Quality"),2);
        if(P==TEXT("smooth"))Set(TEXT("r.SSR.Quality"),1);
        if(P==TEXT("reflect"))Set(TEXT("r.SSR.Temporal"),0);
        if(P==TEXT("clear"))Set(TEXT("r.VolumetricFog.GridPixelSize"),24);
        if(P==TEXT("cache"))Set(TEXT("r.Shadow.Virtual.Cache.StaticSeparate"),1);
        if(P==TEXT("slope"))Set(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),2);
        if(P==TEXT("edge"))Set(TEXT("r.Nanite.MaxPixelsPerEdge"),1.86f);
        if(P==TEXT("soft"))Set(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),1);
        if(P==TEXT("coarse"))Set(TEXT("r.Shadow.Virtual.NonNanite.IncludeInCoarsePages"),0);
        if(P==TEXT("fine"))Set(TEXT("r.Shadow.Virtual.MarkCoarsePagesDirectional"),0);
        if(P==TEXT("aoFast"))
        {
            Set(TEXT("r.DistanceFieldAO"),0);
            Set(TEXT("r.AmbientOcclusionLevels"),1);
            Set(TEXT("r.AmbientOcclusion.Method"),1);
        }
        if(P==TEXT("wpo"))Set(TEXT("r.Shadow.Virtual.Cache.MaxMaterialPositionInvalidationRange"),3200.f);
        if(P==TEXT("river")||P==TEXT("lane")||P==TEXT("steady")||P==TEXT("arc"))
        {
            // Candidate presets. Use the same fixed stream, mesh detail and texture pool.
            const bool bFine=P==TEXT("river");
            const bool bExtra=P==TEXT("arc");
            const bool bMid=P==TEXT("lane");
            Set(TEXT("r.AOQuality"),1);
            Set(TEXT("r.DistanceFieldAO"),(bFine||bMid)?1.f:0.f);
            Set(TEXT("r.AmbientOcclusionLevels"),bFine?2:1);
            Set(TEXT("r.SSR.HalfResSceneColor"),1);
            Set(TEXT("r.SSR.Quality"),bFine?3:2);
            Set(TEXT("r.VolumetricFog.GridPixelSize"),bFine?20:24);
            Set(TEXT("r.VolumetricFog.GridSizeZ"),bFine?56:48);
            Set(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),bFine?.95f:1.26f);
            Set(TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"),1.63f);
            Set(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),bExtra?0:1);
            Set(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),2);
            Set(TEXT("r.Shadow.Virtual.SMRT.RayCountLocal"),1);
            Set(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayLocal"),2);
            if(bExtra)
            {
                Set(TEXT("r.VolumetricFog"),0);
                Set(TEXT("r.SSR.Temporal"),0);
            }
        }
        if(P==TEXT("smrt"))
        {
            Set(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),0);
            Set(TEXT("r.Shadow.Virtual.SMRT.RayCountLocal"),0);
        }
    }
}

