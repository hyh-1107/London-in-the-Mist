#pragma once

#include "ThamesMeter.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "RenderingThread.h"
#include <atomic>

// Batch-only intervention. Retain explicit requests through the measured walk.
// Never wait for a mesh, flush the render queue, or change a streaming source.
struct FThamesMeshProbe
{
    struct FEntry
    {
        FString Name;
        FSoftObjectPath Path;
        TSharedPtr<FStreamableHandle> Handle;
        double Requested=-1,Completed=-1;
        int32 Present=0,Vertices=0,Triangles=0;
    };
    struct FStamp
    {
        int64 Frame=0;
        double Tick=0,Begin=0,PreviousEnd=0,Submitted=0;
        std::atomic<double> Render{0.};
    };
    TArray<FEntry> Items;
    TArray<TSharedRef<FStamp,ESPMode::ThreadSafe>> Samples;
    FString Mode;
    int32 Next=0,Snapshot=0;
    double Earliest=8.,Begin=0,End=0;
    void FrameBegin(){Begin=FPlatformTime::Seconds();}
    void FrameEnd(){End=FPlatformTime::Seconds();}

    bool Init(const FString& Strategy,const FString& Folder)
    {
        Mode=Strategy;
        if(Mode!=TEXT("Watch")&&Mode!=TEXT("Burst")&&Mode!=TEXT("Paced"))return false;
        TArray<FString> Names;
        if(!FFileHelper::LoadFileToStringArray(Names,*(Folder/TEXT("walk-meshes.txt")))||Names.Num()!=14)return false;
        TSet<FString> Seen;
        for(const FString& Name:Names)
        {
            if(Name.Len()!=24||!Name.StartsWith(TEXT("W_"),ESearchCase::CaseSensitive)||Seen.Contains(Name))return false;
            for(int32 I=2;I<Name.Len();++I)if(!((Name[I]>='0'&&Name[I]<='9')||(Name[I]>='a'&&Name[I]<='f')))return false;
            Seen.Add(Name);
            auto& E=Items.AddDefaulted_GetRef();
            E.Name=Name;
            E.Path=FSoftObjectPath(FString::Printf(TEXT("/Game/Thames/Mesh/%s/%s.%s"),*Name.Mid(2,2),*Name,*Name));
        }
        Samples.Reserve(4096);
        return true;
    }
    bool Tick(double Age,const FThamesMeter& Meter)
    {
        if(Age<4.||Age>25.5)return true;
        if(Samples.Num()>=16384)return false;
        auto Stamp=MakeShared<FStamp,ESPMode::ThreadSafe>();
        Stamp->Frame=Meter.Frames;
        Stamp->Tick=Meter.Last;
        Stamp->PreviousEnd=End;
        Stamp->Begin=Begin;
        Samples.Add(Stamp);
        Stamp->Submitted=FPlatformTime::Seconds();
        // The RT only owns the timestamp. It cannot access the pawn or its assets.
        ENQUEUE_RENDER_COMMAND(ThamesProbeStamp)([Stamp](FRHICommandListImmediate&)
        {
            Stamp->Render.store(FPlatformTime::Seconds(),std::memory_order_relaxed);
        });
        if(Mode!=TEXT("Watch"))
        {
            for(int32 I=0;I<Next;++I)
            {
                auto& E=Items[I];
                if(E.Completed>=0)continue;
                if(!E.Handle->HasLoadCompleted())continue;
                if(!Cast<UStaticMesh>(E.Handle->GetLoadedAsset()))return false;
                E.Completed=FPlatformTime::Seconds()-Meter.Start;
            }
            while(Next<Items.Num()&&Age>=Earliest)
            {
                if(Next&&Mode==TEXT("Paced")&&Items[Next-1].Completed<0)break;
                auto& E=Items[Next++];
                E.Requested=FPlatformTime::Seconds()-Meter.Start;
                E.Handle=UAssetManager::GetStreamableManager().RequestAsyncLoad(E.Path,FStreamableDelegate(),
                    FStreamableManager::DefaultAsyncLoadPriority);
                if(!E.Handle)return false;
                if(Mode==TEXT("Paced"))Earliest=Age+.35;
            }
        }
        // ResolveObject performs a lookup only. Avoid polling unloaded objects
        // during the cell transition or accessing partially loaded render data.
        constexpr double Times[]={5.,18.,24.5};
        if(Snapshot<3&&Age>=Times[Snapshot])
        {
            for(auto& E:Items)
            {
                auto* Mesh=Cast<UStaticMesh>(E.Path.ResolveObject());
                if(!IsValid(Mesh)||Mesh->HasAnyFlags(RF_NeedLoad|RF_NeedPostLoad|RF_NeedPostLoadSubobjects))continue;
                E.Present|=1<<Snapshot;
                if(Snapshot==2&&Mesh->GetRenderData())
                {
                    E.Vertices=Mesh->GetNumVertices(0);
                    E.Triangles=Mesh->GetNumTriangles(0);
                }
            }
            ++Snapshot;
        }
        return true;
    }
    bool Save(const FString& Folder,double Origin) const
    {
        if(Snapshot!=3)return false;
        FString Meshes(TEXT("mode,mesh,requested_s,completed_s,present_mask,vertices,triangles\n"));
        for(const auto& E:Items)
        {
            Meshes+=FString::Printf(TEXT("%s,%s,%.6f,%.6f,%d,%d,%d\n"),*Mode,*E.Name,E.Requested,E.Completed,
                E.Present,E.Vertices,E.Triangles);
        }
        FString Timing(TEXT("frame,t,previous_end_s,begin_s,submitted_s,render_s\n"));
        for(const auto& S:Samples)
        {
            const double RT=S->Render.load(std::memory_order_relaxed);
            Timing+=FString::Printf(TEXT("%lld,%.6f,%.6f,%.6f,%.6f,%.6f\n"),S->Frame,S->Tick-Origin,
                S->PreviousEnd-Origin,S->Begin-Origin,S->Submitted-Origin,RT?RT-Origin:-1.);
        }
        using Encoding=FFileHelper::EEncodingOptions;
        return FFileHelper::SaveStringToFile(Meshes,*(Folder/TEXT("meshes.csv")),Encoding::ForceUTF8WithoutBOM)
            && FFileHelper::SaveStringToFile(Timing,*(Folder/TEXT("markers.csv")),Encoding::ForceUTF8WithoutBOM);
    }
    ~FThamesMeshProbe()
    {
        FCoreDelegates::OnBeginFrame.RemoveAll(this);
        FCoreDelegates::OnEndFrame.RemoveAll(this);
        for(auto& E:Items)if(E.Handle)E.Handle->CancelHandle();
    }
};
