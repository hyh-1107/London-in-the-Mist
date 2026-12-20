#include "ThamesMeter.h"
#include "Engine/World.h"
#include "Engine/LevelStreaming.h"
#include "Streaming/LevelStreamingDelegates.h"
#include "Misc/FileHelper.h"
#include "Engine/GameViewportClient.h"
#include "SceneView.h"
#include "SceneViewExtension.h"
#include "SceneRendering.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "ProfilingDebugging/MiscTrace.h"
#include "ContentStreaming.h"
#include "RenderTimer.h"
#include "RHI.h"
#include "RHIStats.h"
#include "DynamicRHI.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UObjectArray.h"
#include "DLSSLibrary.h"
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
    FThamesViewSize(const FAutoRegister& Registration):FSceneViewExtensionBase(Registration){}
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
// Only record events for explicit captures. The level delegates count completed
// transitions, not time spent in async IO or on the render thread.
struct FThamesFrameEvents
{
    struct FCellEvent
    {
        double Time;
        FName Package;
        ELevelStreamingState From,To;
    };
    TArray<FCellEvent> Changes;
    int32 Dropped=0;
    void OnState(UWorld* W,const ULevelStreaming* Stream,ULevel*,ELevelStreamingState From,ELevelStreamingState To)
    {
        if(!W || W!=World.Get() || !Stream || From==To)return;
        if(Changes.Num()>=16384){++Dropped;return;}
        Changes.Add(FCellEvent{FPlatformTime::Seconds(),Stream->GetWorldAssetPackageFName(),From,To});
    }
    void SaveChanges(const FString& Folder,double Start)
    {
        if(!Changes.Num())return;
        FString Data(TEXT("t,package,from_state,to_state,dropped\n"));
        for(const auto& Change:Changes)
            Data+=FString::Printf(TEXT("%.6f,%s,%d,%d,%d\n"),Change.Time-Start,
                *Change.Package.ToString(),int32(Change.From),int32(Change.To),Dropped);
        FFileHelper::SaveStringToFile(Data,*(Folder/TEXT("cells.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
    struct FGCEvent
    {
        double Time;
        const TCHAR* Event;
        int32 Occupied;
        bool Async;
    };
    TArray<FGCEvent> GCEvents;
    int32 LostGC=0;
    bool TraceGC=false;
    void MarkGC(const TCHAR* Event)
    {
        if(!TraceGC)return;
        if(GCEvents.Num()>=2048){++LostGC;return;}
        GCEvents.Add(FGCEvent{FPlatformTime::Seconds(),Event,
            GUObjectArray.GetObjectArrayNumMinusAvailable(),IsAsyncLoading()});
    }
    void BeginDestroyPhase(){MarkGC(TEXT("destroy_begin"));}
    void EndDestroyPhase(){MarkGC(TEXT("destroy_end"));}
    void AfterPurge(){MarkGC(TEXT("purge"));}
    void Complete(){MarkGC(TEXT("complete"));}
    void SaveGC(const FString& Folder,double Start)
    {
        if(!TraceGC)return;
        FString Data(TEXT("t,event,occupied_slots,async_loading,dropped\n"));
        for(const auto& E:GCEvents)
            Data+=FString::Printf(TEXT("%.6f,%s,%d,%d,%d\n"),E.Time-Start,E.Event,E.Occupied,int(E.Async),LostGC);
        FFileHelper::SaveStringToFile(Data,*(Folder/TEXT("gc.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
    TWeakObjectPtr<UWorld> World;
    int32 Added=0,Removed=0,Collections=0;
    double Started=0,Collecting=0,Reachable=0;
    double GCSeconds=0,BeforeSeconds=0,ReachSeconds=0,AfterSeconds=0;
    void OnAdded(ULevel*,UWorld* W){if(W&&W==World.Get())++Added;}
    void OnRemoved(ULevel*,UWorld* W){if(W&&W==World.Get())++Removed;}
    void BeforeGC()
    {
        Started=FPlatformTime::Seconds();
        MarkGC(TEXT("pre"));
        Collecting=Reachable=0;
    }
    void StartGC(){Collecting=FPlatformTime::Seconds();MarkGC(TEXT("start"));}
    void PostReachability(){Reachable=FPlatformTime::Seconds();MarkGC(TEXT("reach"));}
    void AfterGC()
    {
        MarkGC(TEXT("post"));
        if(Started==0)return;
        const double End=FPlatformTime::Seconds();
        GCSeconds+=End-Started;
        // Delegate intervals include any waits. Report the total even if a
        // particular collection does not broadcast all intermediate events.
        if(Started<=Collecting&&Collecting<=Reachable&&Reachable<=End)
        {
            BeforeSeconds+=Collecting-Started;
            ReachSeconds+=Reachable-Collecting;
            AfterSeconds+=End-Reachable;
        }
        Started=0;
        ++Collections;
    }
    void Unbind()
    {
        FCoreUObjectDelegates::PreGarbageCollectConditionalBeginDestroy.RemoveAll(this);
        FCoreUObjectDelegates::PostGarbageCollectConditionalBeginDestroy.RemoveAll(this);
        FCoreUObjectDelegates::GetPostPurgeGarbageDelegate().RemoveAll(this);
        FCoreUObjectDelegates::GarbageCollectComplete.RemoveAll(this);
        FLevelStreamingDelegates::OnLevelStreamingStateChanged.RemoveAll(this);
        FWorldDelegates::LevelAddedToWorld.RemoveAll(this);
        FWorldDelegates::LevelRemovedFromWorld.RemoveAll(this);
        FCoreUObjectDelegates::GetPreGarbageCollectDelegate().RemoveAll(this);
        FCoreUObjectDelegates::GetGarbageCollectStartedDelegate().RemoveAll(this);
        FCoreUObjectDelegates::PostReachabilityAnalysis.RemoveAll(this);
        FCoreUObjectDelegates::GetPostGarbageCollect().RemoveAll(this);
    }
};
void FThamesMeter::Begin(UWorld* World,FThamesOptions& Options,const FString& LogFolder)
{
    Settings=&Options;Folder=LogFolder;
    View=FSceneViewExtensions::NewExtension<FThamesViewSize>();
    Graphics=MakeShared<FThamesGraphicsMemory>();
    if(!Folder.IsEmpty())
    {
        IFileManager::Get().MakeDirectory(*Folder,true);
        Report.Reset(IFileManager::Get().CreateFileWriter(*(Folder/TEXT("frames.csv")),FILEWRITE_AllowRead));
        if(Report)
        {
            Events=MakeShared<FThamesFrameEvents>();
            Events->World=World;
            const auto Observer=Events.ToSharedRef();
            if(Options.bTest && FParse::Param(FCommandLine::Get(),TEXT("THCellEvents")))
            {
                FCoreUObjectDelegates::PreGarbageCollectConditionalBeginDestroy.AddSP(Observer,&FThamesFrameEvents::BeginDestroyPhase);
                FCoreUObjectDelegates::PostGarbageCollectConditionalBeginDestroy.AddSP(Observer,&FThamesFrameEvents::EndDestroyPhase);
                FCoreUObjectDelegates::GetPostPurgeGarbageDelegate().AddSP(Observer,&FThamesFrameEvents::AfterPurge);
                FCoreUObjectDelegates::GarbageCollectComplete.AddSP(Observer,&FThamesFrameEvents::Complete);
                Events->TraceGC=true;
                Events->GCEvents.Reserve(2048);
                Events->Changes.Reserve(4096);
                FLevelStreamingDelegates::OnLevelStreamingStateChanged.AddSP(Observer,&FThamesFrameEvents::OnState);
            }
            FWorldDelegates::LevelAddedToWorld.AddSP(Observer,&FThamesFrameEvents::OnAdded);
            FWorldDelegates::LevelRemovedFromWorld.AddSP(Observer,&FThamesFrameEvents::OnRemoved);
            FCoreUObjectDelegates::GetPreGarbageCollectDelegate().AddSP(Observer,&FThamesFrameEvents::BeforeGC);
            FCoreUObjectDelegates::GetGarbageCollectStartedDelegate().AddSP(Observer,&FThamesFrameEvents::StartGC);
            FCoreUObjectDelegates::PostReachabilityAnalysis.AddSP(Observer,&FThamesFrameEvents::PostReachability);
            FCoreUObjectDelegates::GetPostGarbageCollect().AddSP(Observer,&FThamesFrameEvents::AfterGC);
        }
        Block.Reserve(196608);
        Write(TEXT("frame,t,phase,leg,ms,gt_ms,rt_ms,rhi_ms,gpu_ms,fg_api_fps,actually_presented,reflex_ms,internal_x,internal_y,out_x,out_y,local_mib,budget_mib,nonlocal_mib,ram_mib,commit_mib,stream_mib,nonstream_mib,pool_mib,over_mib,wanted,cells,visible,wp_busy,live,lamps,loading,draws,rhi_tris,x,y,z,yaw,pitch,fg_request,fg_active,quality,aa,weather,focused,free_commit_mib,free_ram_mib,levels_added,levels_removed,gc_count,gc_ms,dx12,dlss_on,gc_pre_ms,gc_reach_ms,gc_post_ms\n"));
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
    // Mark the end of the interval so Insights can look back from the CSV frame.
    if(Report && Phase==1 && Elapsed>.020)
    {
        TRACE_BOOKMARK(TEXT("Thames hitch frame=%lld us=%d wp=%d pending=%d"),
                       Frames,int32(Elapsed*1000000.),WpPending,Waiting);
    }
    Game=FPlatformTime::ToMilliseconds(GGameThreadTime);
    Render=FPlatformTime::ToMilliseconds(GRenderThreadTime);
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
        TRACE_CPUPROFILER_EVENT_SCOPE(Thames_MemoryAndLevels);
        NextMemory=Total+.311;
        Graphics->Query(Local,Budget,Shared);
        auto RAM=FPlatformMemory::GetStats();
        Physical=RAM.UsedPhysical/1048576.;CPUCommitted=RAM.UsedVirtual/1048576.;
        FreeCommit=RAM.AvailableVirtual/1048576.;FreeRAM=RAM.AvailablePhysical/1048576.;
        FTextureMemoryStats TM;RHIGetTextureMemoryStats(TM);
        Tex=TM.StreamingMemorySize/1048576.;NonTex=TM.NonStreamingMemorySize/1048576.;Pool=TM.TexturePoolSize/1048576.;
        auto& Streaming=IStreamingManager::Get().GetRenderAssetStreamingManager();
        Over=Streaming.GetMemoryOverBudget()/1048576.;Wanting=Streaming.GetNumWantingResources();
        Cells=0;Shown=0;
        for(auto* L:World->GetStreamingLevels())
        {
            if(L){Cells+=L->IsLevelLoaded()?1:0;Shown+=L->IsLevelVisible()?1:0;}
        }
        if(!First&&RenderWidth>0)
        {
            First=Total;
            UE_LOG(LogTemp,Display,TEXT("THAMES_FRAME %dx%d > %dx%d working set %.2f MiB budget %.1f"),RenderWidth,RenderHeight,OutputWidth,OutputHeight,Local,Budget);
        }
    }
    if(Report)
    {
        Write(FString::Printf(TEXT("%lld,%.6f,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%d,%.4f,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.3f,%.3f,%d,%d,%d,%d,%d,%d,%.2f,%.2f,%d,%d,%d,%.4f,%d,%d,%.4f,%.4f,%.4f\n"),
            Frames,Total,Phase,Leg,Elapsed*1000,Game,Render,RHI,GPU,Display,Presented,Latency,RenderWidth,RenderHeight,OutputWidth,OutputHeight,
            Local,Budget,Shared,Physical,CPUCommitted,Tex,NonTex,Pool,Over,Wanting,Cells,Shown,WpPending,Live,Lamps,Waiting,GNumDrawCallsRHI[0],GNumPrimitivesDrawnRHI[0],P.X,P.Y,P.Z,R.Yaw,R.Pitch,
            int(Settings->bFrameGen),int(Settings->bUsingFG),Settings->Quality,Settings->Upscale,Settings->Weather,int(bForeground),FreeCommit,FreeRAM,
            Events->Added,Events->Removed,Events->Collections,Events->GCSeconds*1000,
            int(GDynamicRHI&&GDynamicRHI->GetInterfaceType()==ERHIInterfaceType::D3D12),
            int(Settings->bUsingDLSS&&UDLSSLibrary::IsDLSSEnabled()),
            Events->BeforeSeconds*1000,Events->ReachSeconds*1000,Events->AfterSeconds*1000));
        Events->Added=Events->Removed=Events->Collections=0;
        Events->GCSeconds=0;
        Events->BeforeSeconds=Events->ReachSeconds=Events->AfterSeconds=0;
    }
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
    if(Events){Events->Unbind();Events->SaveChanges(Folder,Start);Events->SaveGC(Folder,Start);Events.Reset();}
    if(Report)
    {
        if(Block.Num())Report->Serialize(Block.GetData(),Block.Num());
        Report->Flush();Report->Close();Report.Reset();
        UE_LOG(LogTemp,Display,TEXT("THAMES_MEASURE frames=%lld duration=%.2f"),Frames,Total);
    }
    View.Reset();Graphics.Reset();Settings=nullptr;
}
