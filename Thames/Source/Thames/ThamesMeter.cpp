#include "ThamesMeter.h"
#include "Engine/World.h"
#include "Engine/LevelStreaming.h"
#include "WorldPartition/WorldPartitionLevelStreamingDynamic.h"
#include "WorldPartition/WorldPartitionRuntimeCell.h"
#include "Engine/GameViewportClient.h"
#include "SceneView.h"
#include "SceneViewExtension.h"
#include "SceneRendering.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "ContentStreaming.h"
#include "RenderTimer.h"
#include "RHICommandList.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "RHI.h"
#include "RHIStats.h"
#include "Features/IModularFeatures.h"
#include "Performance/LatencyMarkerModule.h"
#include "DynamicRHI.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformApplicationMisc.h"
#include "StreamlineLibraryDLSSG.h"
#include "StreamlineLibraryReflex.h"
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <dxgi1_4.h>
#include "Windows/HideWindowsPlatformTypes.h"

// Report the renderer's actual view rectangle after screen percentage, not percentage * desktop.
class FThamesViewSize final : public FSceneViewExtensionBase
{
public:
    FThamesViewSize(const FAutoRegister& Registration,bool bTimed):FSceneViewExtensionBase(Registration),bMeasure(bTimed)
    {
        if(bTimed&&FParse::Param(FCommandLine::Get(),TEXT("THGraphicsAudit")))Samples.Reserve(4096);
    }
    const bool bMeasure;
    struct FWaitRow
    {
        int64 Frame;
        uint32 RTIdle,RTCritical,GTIdle,Swap,Query;
        float Total=-1,Simulation=-1,Submit=-1,Present=-1,Driver=-1,Queue=-1,Gpu=-1,Offset=-1;
        // Read only completed Reflex data. Durations are smoothed, overlapping
        // marker intervals, not exact frame spans or displayed frame times.
        void Gather()
        {
            auto& Features=IModularFeatures::Get();
            static const FName Type=ILatencyMarkerModule::GetModularFeatureName();
            const int32 Num=Features.GetModularFeatureImplementationCount(Type);
            for(int32 Id=0;Id<Num;++Id)
            {
                auto* M=static_cast<ILatencyMarkerModule*>(Features.GetModularFeatureImplementation(Type,Id));
                if(!M||!M->GetEnabled()||M->GetTotalLatencyInMs()<=0)continue;
                Total=M->GetTotalLatencyInMs();
                Simulation=M->GetSimulationLatencyInMs();
                Submit=M->GetRenderSubmitLatencyInMs();
                Present=M->GetPresentLatencyInMs();
                Driver=M->GetDriverLatencyInMs();
                Queue=M->GetOSRenderQueueLatencyInMs();
                Gpu=M->GetGPURenderLatencyInMs();
                Offset=M->GetGPURenderOffsetFromFrameStartInMs();
                break;
            }
        }
    };
    TArray<FWaitRow> Samples; // Game thread only. No allocations or file writes during sampling.
    std::atomic<uint32> QueryCycles{0};
    void SaveWaits(const FString& Folder) const
    {
        if(Samples.IsEmpty())return;
        FString Rows(TEXT("frame,rt_wait_ms,rt_critical_ms,gt_wait_ms,swap_ms,query_latest_ms,reflex_total_ms,sim_ms,submit_ms,present_ms,driver_ms,queue_ms,gpu_render_ms,gpu_offset_ms\n"));
        for(const FWaitRow& S:Samples)
            Rows+=FString::Printf(TEXT("%lld,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n"),S.Frame,
                FPlatformTime::ToMilliseconds(S.RTIdle),FPlatformTime::ToMilliseconds(S.RTCritical),
                FPlatformTime::ToMilliseconds(S.GTIdle),FPlatformTime::ToMilliseconds(S.Swap),
                FPlatformTime::ToMilliseconds(S.Query),S.Total,S.Simulation,S.Submit,S.Present,S.Driver,S.Queue,S.Gpu,S.Offset);
        FFileHelper::SaveStringToFile(Rows,*(Folder/TEXT("render-waits.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
    std::atomic<int32> Bounded{0},Pass{0};
    virtual void PrePostProcessPass_RenderThread(FRDGBuilder&,const FSceneView& V,const FPostProcessingInputs&) override
    {
        if(!bMeasure||V.bIsSceneCapture||V.bIsReflectionCapture||V.bIsPlanarReflection||!V.Family||!V.Family->EngineShowFlags.Game)return;
        const auto& Visibility=static_cast<const FViewInfo&>(V).PrimitiveVisibilityMap;
        // Primitive slots, not GPU Nanite clusters. Expose only when profiling.
        Bounded.store(Visibility.Num(),std::memory_order_relaxed);
        Pass.store(Visibility.CountSetBits(),std::memory_order_relaxed);
        // Latest available RT view. This counter is reset by Slate after rendering.
        QueryCycles.store(GRenderThreadIdle[ERenderThreadIdleTypes::WaitingForGPUQuery],std::memory_order_relaxed);
    }
    std::atomic<int32> X{0},Y{0},OutX{0},OutY{0};
    virtual void PreRenderView_RenderThread(FRDGBuilder& Builder,FSceneView& V) override
    {
        if(V.bIsSceneCapture||V.bIsReflectionCapture||V.bIsPlanarReflection||!V.Family||!V.Family->EngineShowFlags.Game)return;
        const auto& Info=static_cast<const FViewInfo&>(V);
        X.store(Info.ViewRect.Width(),std::memory_order_relaxed);
        Y.store(Info.ViewRect.Height(),std::memory_order_relaxed);
        OutX.store(V.UnscaledViewRect.Width(),std::memory_order_relaxed);
        OutY.store(V.UnscaledViewRect.Height(),std::memory_order_relaxed);
    }
};
struct FThamesGraphicsMemory
{
    IDXGIAdapter3* Adapter=nullptr;
    FThamesGraphicsMemory()
    {
        IDXGIFactory1* Factory=nullptr;
        if(FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&Factory))))return;
        IDXGIAdapter1* A=nullptr;
        for(UINT Index=0;Factory->EnumAdapters1(Index,&A)==S_OK;++Index)
        {
            DXGI_ADAPTER_DESC1 Desc;
            if(SUCCEEDED(A->GetDesc1(&Desc))&&uint32(Desc.VendorId)==uint32(GRHIVendorId)&&Desc.DedicatedVideoMemory>0)
            {
                A->QueryInterface(IID_PPV_ARGS(&Adapter));
                if(Adapter)UE_LOG(LogTemp,Display,TEXT("THAMES_ADAPTER %s dedicated %.1f MiB"),Desc.Description,Desc.DedicatedVideoMemory/1048576.);
            }
            A->Release();if(Adapter)break;
        }
        Factory->Release();
    }
    ~FThamesGraphicsMemory(){if(Adapter)Adapter->Release();}
    void Query(double& Local,double& Budget,double& Shared)
    {
        if(!Adapter)return;
        DXGI_QUERY_VIDEO_MEMORY_INFO Info{};
        if(SUCCEEDED(Adapter->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&Info)))
        {
            Local=Info.CurrentUsage/1048576.;Budget=Info.Budget/1048576.;
        }
        if(SUCCEEDED(Adapter->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL,&Info)))Shared=Info.CurrentUsage/1048576.;
    }
};
void FThamesMeter::Begin(FThamesOptions& Options,const FString& LogFolder)
{
    Settings=&Options;Folder=LogFolder;
    View=FSceneViewExtensions::NewExtension<FThamesViewSize>(!Folder.IsEmpty());
    Graphics=MakeShared<FThamesGraphicsMemory>();
    if(!Folder.IsEmpty())
    {
        IFileManager::Get().MakeDirectory(*Folder,true);
        Report.Reset(IFileManager::Get().CreateFileWriter(*(Folder/TEXT("frames.csv")),FILEWRITE_AllowRead));
        Block.Reserve(196608);
        Write(TEXT("frame,t,phase,leg,ms,gt_ms,rt_ms,rhi_ms,gpu_ms,fg_api_fps,actually_presented,reflex_ms,internal_x,internal_y,out_x,out_y,local_mib,budget_mib,nonlocal_mib,ram_mib,commit_mib,stream_mib,nonstream_mib,pool_mib,over_mib,wanted,cells,visible,wp_busy,live,lamps,loading,draws,rhi_tris,x,y,z,yaw,pitch,fg_request,fg_active,quality,aa,weather,focused,free_commit_mib,free_ram_mib,hlod_loaded,hlod_visible,scene_slots,visible_slots,gi,walk_style,third\n"));
    }
    Start=FPlatformTime::Seconds();Last=Start;
}
void FThamesMeter::Write(const FString& Row)
{
    if(!Report)return;
    FTCHARToUTF8 Str(*Row);Block.Append(reinterpret_cast<const uint8*>(Str.Get()),Str.Length());
    if(Block.Num()>131072){Report->Serialize(Block.GetData(),Block.Num());Block.Reset();}
}
void FThamesMeter::Measure(UWorld* World,const FVector& P,const FRotator& R,int WpPending,int Live,int Lamps,int Waiting)
{
    if(!Settings||!View)return;
    const double Now=FPlatformTime::Seconds();
    const double Elapsed=Now-Last;Last=Now;
    Total=Now-Start;
    if(Elapsed<1.e-6)return;
    Frames++;
    Game=FPlatformTime::ToMilliseconds(GGameThreadTime);
    Render=FPlatformTime::ToMilliseconds(GRenderThreadTime);
    if(Report&&View->Samples.Num()<View->Samples.Max())
    {
        auto& Sample=View->Samples.Add_GetRef(FThamesViewSize::FWaitRow{Frames,GRenderThreadWaitTime,GRenderThreadTimeCriticalPath,
            GGameThreadWaitTime,GSwapBufferTime,View->QueryCycles.load(std::memory_order_relaxed)});
        if(Settings->bReflexCapable)Sample.Gather();
    }
    RHI=FPlatformTime::ToMilliseconds(GRHIThreadTime);
    GPU=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
    const double F=1./Elapsed;
    FPS=Frames==1?F:FMath::Lerp(FPS,F,FMath::Min(1.,Elapsed*4.));
    RenderWidth=View->X.load(std::memory_order_relaxed);RenderHeight=View->Y.load(std::memory_order_relaxed);
    OutputWidth=View->OutX.load(std::memory_order_relaxed);OutputHeight=View->OutY.load(std::memory_order_relaxed);
    if(Settings->bFGCapable)UStreamlineLibraryDLSSG::GetDLSSGFrameTiming(Display,Presented);
    bForeground=FPlatformApplicationMisc::IsThisApplicationForeground();
    PanelTick(float(Elapsed*1000.));
    if(Settings->bReflexCapable)Latency=UStreamlineLibraryReflex::GetGameToRenderLatencyInMs();
    if(Total>=NextMemory)
    {
        NextMemory=Total+.311;
        Graphics->Query(Local,Budget,Shared);
        auto RAM=FPlatformMemory::GetStats();
        Physical=RAM.UsedPhysical/1048576.;CPUCommitted=RAM.UsedVirtual/1048576.;
        FreeCommit=RAM.AvailableVirtual/1048576.;FreeRAM=RAM.AvailablePhysical/1048576.;
        FTextureMemoryStats TM;RHIGetTextureMemoryStats(TM);
        Tex=TM.StreamingMemorySize/1048576.;NonTex=TM.NonStreamingMemorySize/1048576.;Pool=TM.TexturePoolSize/1048576.;
        auto& Streaming=IStreamingManager::Get().GetRenderAssetStreamingManager();
        Over=Streaming.GetMemoryOverBudget()/1048576.;Wanting=Streaming.GetNumWantingResources();
        Cells=0;Shown=0;HlodLoaded=0;HlodShown=0;
        for(auto* L:World->GetStreamingLevels())
        {
            if(!L||!L->IsLevelLoaded())continue;
            ++Cells;Shown+=L->IsLevelVisible()?1:0;
            if(Report)
            {
                if(const auto* WP=Cast<UWorldPartitionLevelStreamingDynamic>(L))
                {
                    const auto* Cell=WP->GetWorldPartitionRuntimeCell();
                    if(Cell&&Cell->GetIsHLOD()){++HlodLoaded;HlodShown+=L->IsLevelVisible()?1:0;}
                }
            }
        }
        if(!First&&RenderWidth>0)
        {
            First=Total;
            UE_LOG(LogTemp,Display,TEXT("THAMES_FRAME %dx%d > %dx%d working set %.2f MiB budget %.1f"),RenderWidth,RenderHeight,OutputWidth,OutputHeight,Local,Budget);
        }
    }
    if(Report)Write(FString::Printf(TEXT("%lld,%.6f,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%d,%.4f,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.3f,%.3f,%d,%d,%d,%d,%d,%d,%.2f,%.2f,%d,%d,%d,%d,%d,%d,%d\n"),
        Frames,Total,Phase,Leg,Elapsed*1000,Game,Render,RHI,GPU,Display,Presented,Latency,RenderWidth,RenderHeight,OutputWidth,OutputHeight,
        Local,Budget,Shared,Physical,CPUCommitted,Tex,NonTex,Pool,Over,Wanting,Cells,Shown,WpPending,Live,Lamps,Waiting,GNumDrawCallsRHI[0],GNumPrimitivesDrawnRHI[0],P.X,P.Y,P.Z,R.Yaw,R.Pitch,
        int(Settings->bFrameGen),int(Settings->bUsingFG),Settings->Quality,Settings->Upscale,Settings->Weather,int(bForeground),FreeCommit,FreeRAM,
        HlodLoaded,HlodShown,View->Bounded.load(std::memory_order_relaxed),View->Pass.load(std::memory_order_relaxed),Settings->Lumen,Settings->WalkStyle,int(Settings->bThird)));
}
void FThamesMeter::PanelTick(float Time)
{
    Recent[Tail]={Time,Settings->bUsingFG&&bForeground?FMath::Max(0,Presented):0};
    Tail=(Tail+1u)&2047u;
    RecentCount=FMath::Min(RecentCount+1,2048u);
    if(Total<LatestPanel)return;
    LatestPanel=Total+.383;
    TArray<float,TInlineAllocator<1024>> Intervals;
    double Duration=0,Window=0;
    int Count=0,Real=0;bool Multi=false;
    for(uint32 j=1;j<=RecentCount&&Duration<5000.;++j)
    {
        const auto& Q=Recent[(Tail-j)&2047u];
        Intervals.Add(Q.Interval);
        if(Duration<810.)
        {
            Count+=Q.Count;Window+=Q.Interval;Real++;
            Multi|=Q.Count>1;
        }
        Duration+=Q.Interval;
    }
    Intervals.Sort();
    const int N=FMath::Max(1,FMath::CeilToInt(Intervals.Num()*.01f));
    double Sum=0;
    for(int j=0;j<N;j++)Sum+=Intervals[Intervals.Num()-1-j];
    HUDLow=Sum>0?float(1000.*N/Sum):0;
    HasOutputRate=Settings->bUsingFG&&bForeground&&Multi&&Window>100.;
    HUDDisplay=HasOutputRate?float(1000.*Count/Window):0;
    HUDReal=Window>0?float(1000.*Real/Window):0;
}
void FThamesMeter::Close()
{
    if(Report)
    {
        if(Block.Num())Report->Serialize(Block.GetData(),Block.Num());
        Report->Flush();Report->Close();Report.Reset();
        if(View)View->SaveWaits(Folder);
        UE_LOG(LogTemp,Display,TEXT("THAMES_MEASURE frames=%lld duration=%.2f"),Frames,Total);
    }
    View.Reset();Graphics.Reset();Settings=nullptr;
}
