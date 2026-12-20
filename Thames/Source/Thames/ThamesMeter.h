#pragma once
#include "CoreMinimal.h"
#include "ThamesOptions.h"
class UWorld;
class FThamesViewSize;
struct FThamesGraphicsMemory;
struct FThamesFrameEvents;
struct FThamesMeter
{
    TSharedPtr<FThamesViewSize,ESPMode::ThreadSafe> View;
    TSharedPtr<FThamesGraphicsMemory> Graphics;
    TSharedPtr<FThamesFrameEvents> Events;
    TUniquePtr<FArchive> Report;
    TArray<uint8> Block;
    FThamesOptions* Settings=nullptr;
    FString Folder;
    int64 Frames=0;
    int32 Phase=0,Leg=0;
    double FPS=0,Total=0,Last=0,Start=0,NextMemory=0,First=0;
    double GPU=0,Game=0,Render=0,RHI=0;
    double Local=0,Budget=0,Shared=0,Physical=0,CPUCommitted=0,Tex=0,NonTex=0,Pool=0,Over=0;
    double FreeCommit=0,FreeRAM=0;
    int32 Cells=0,Shown=0,Wanting=0;
    int32 RenderWidth=0,RenderHeight=0,OutputWidth=0,OutputHeight=0;
    // Short live readouts are separate from the raw log and its full-run aggregation.
    struct FDiagramTick { float Interval; int32 Count; };
    FDiagramTick Recent[2048]={};
    uint32 Tail=0,RecentCount=0;
    float Display=0,Latency=0,HUDDisplay=0,HUDLow=0,HUDReal=0;
    double LatestPanel=0;
    bool bForeground=false,HasOutputRate=false;
    void PanelTick(float Time);
    int32 Presented=0;
    void Begin(UWorld* World,FThamesOptions& Options,const FString& LogFolder);
    void Measure(UWorld* World,const FVector& P,const FRotator& R,int WpPending,int Live,int Lamps,int Waiting);
    void Close();
    void Write(const FString& Row);
};
