#pragma once
#include "ThamesMeter.h"
#include "Engine/World.h"
#include "Engine/LevelStreaming.h"
#include "Engine/Level.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Streaming/LevelStreamingDelegates.h"
#include "WorldPartition/WorldPartitionLevelStreamingDynamic.h"
#include "WorldPartition/WorldPartitionRuntimeCell.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"

// Game-thread only. Same listener in the instrumented control and all treatment arms.
// No per-frame log formatting or file writes during measurement.
struct FThamesStreamTrace
{
    struct FChange
    {
        double At;
        FName Package;
        int32 Before,After;
    };
    struct FMark
    {
        double At;
        const TCHAR* Label;
        int32 Id;
        double X,Y,Z;
        FName Package;
    };
    UWorld* World;
    const FThamesMeter& Meter;
    TArray<FChange> Levels;
    TArray<FMark> Marks;
    TMap<FName,int32> Watched;
    int32 Dropped=0;
    bool Registered=true;
    double Now() const { return FPlatformTime::Seconds()-Meter.Start; }
    FThamesStreamTrace(UWorld* InWorld,const FThamesMeter& InMeter):World(InWorld),Meter(InMeter)
    {
        Levels.Reserve(4096);Marks.Reserve(4096);
        FLevelStreamingDelegates::OnLevelStreamingStateChanged.AddRaw(this,&FThamesStreamTrace::State);
        FLevelStreamingDelegates::OnLevelBeginMakingVisible.AddRaw(this,&FThamesStreamTrace::Show);
        FLevelStreamingDelegates::OnLevelBeginMakingInvisible.AddRaw(this,&FThamesStreamTrace::Hide);
        FCoreUObjectDelegates::GarbageCollectComplete.AddRaw(this,&FThamesStreamTrace::Collected);
    }
    void Stop()
    {
        if(!Registered)return;
        Registered=false;
        FLevelStreamingDelegates::OnLevelStreamingStateChanged.RemoveAll(this);
        FLevelStreamingDelegates::OnLevelBeginMakingVisible.RemoveAll(this);
        FLevelStreamingDelegates::OnLevelBeginMakingInvisible.RemoveAll(this);
        FCoreUObjectDelegates::GarbageCollectComplete.RemoveAll(this);
    }
    ~FThamesStreamTrace(){Stop();}
    void Note(const TCHAR* Label,int32 Id=-1,double X=0.,double Y=0.,double Z=0.,FName Package=NAME_None)
    {
        if(Marks.Num()<16384)Marks.Add(FMark{Now(),Label,Id,X,Y,Z,Package});else ++Dropped;
    }
    void Collected(){Note(TEXT("gc_end"));}
    void Change(const ULevelStreaming* L,int32 Before,int32 After)
    {
        if(Levels.Num()<16384)Levels.Add(FChange{Now(),L->GetWorldAssetPackageFName(),Before,After});else ++Dropped;
    }
    void Show(UWorld* W,const ULevelStreaming* L,ULevel*){if(W==World&&L)Change(L,-1,8);}
    void Hide(UWorld* W,const ULevelStreaming* L,ULevel*){if(W==World&&L)Change(L,-1,9);}
    void State(UWorld* W,const ULevelStreaming* L,ULevel* Level,ELevelStreamingState Before,ELevelStreamingState After)
    {
        if(W!=World||!L||Before==After)return;
        Change(L,int32(Before),int32(After));
        if(After!=ELevelStreamingState::LoadedVisible||!Level)return;
        // Count hits only from an ACTUALLY activated component carrying this exact mesh.
        for(AActor* Actor:Level->Actors)
        {
            if(!Actor||!Actor->GetActorEnableCollision())continue;
            TInlineComponentArray<UStaticMeshComponent*,8> Parts(Actor);
            for(const auto* C:Parts)
            {
                if(!C)continue;
                const UStaticMesh* M=C->GetStaticMesh();
                if(!M||C->GetCollisionEnabled()!=ECollisionEnabled::QueryOnly)continue;
                if(const int32* K=Watched.Find(M->GetFName()))
                    Note(TEXT("use"),*K,C->GetComponentLocation().X,C->GetComponentLocation().Y,
                         C->IsRegistered()?1.:0.,L->GetWorldAssetPackageFName());
            }
        }
    }
    void Save(const FString& Folder)
    {
        Stop();
        if(Folder.IsEmpty())return;
        auto Key=[](FName Name){return Name.IsNone()?FString():FPackageName::GetShortName(Name.ToString());};
        FString Csv(TEXT("t,cell,before,state\n"));
        for(const auto& R:Levels)Csv+=FString::Printf(TEXT("%.6f,%s,%d,%d\n"),R.At,*Key(R.Package),R.Before,R.After);
        FFileHelper::SaveStringToFile(Csv,*(Folder/TEXT("wp.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        Csv=TEXT("t,event,id,x,y,z,cell\n");
        Note(TEXT("dropped"),Dropped);
        for(const auto& R:Marks)Csv+=FString::Printf(TEXT("%.6f,%s,%d,%.4f,%.4f,%.4f,%s\n"),
            R.At,R.Label,R.Id,R.X,R.Y,R.Z,*Key(R.Package));
        FFileHelper::SaveStringToFile(Csv,*(Folder/TEXT("predict.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
};
