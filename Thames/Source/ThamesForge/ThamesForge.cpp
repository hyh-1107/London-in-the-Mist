#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Containers/Ticker.h"
#include "Subsystems/UnrealEditorSubsystem.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/LoaderAdapter/LoaderAdapterShape.h"
#include "WorldPartition/WorldPartitionEditorLoaderAdapter.h"

// Opt-in, one-time start view for the local editing shortcut. No saved region,
// camera actor or project-wide startup action. Normal editor sessions stay as-is.
class FThamesForgeModule final : public FDefaultModuleImpl
{
    FTSTicker::FDelegateHandle Handle;
    bool bCheck=false;
    int32 Attempts=0;
    bool Tick(float)
    {
        if(++Attempts>240)
        {
            UE_LOG(LogTemp,Warning,TEXT("MIST_WORKBENCH No active project viewport after startup"));
            if(bCheck)FPlatformMisc::RequestExitWithStatus(false,8);
            return false;
        }
        if(!GEditor||!GEditor->GetActiveViewport())return true;
        UWorld* W=GEditor->GetEditorWorldContext().World();
        if(!W||!W->GetPackage()->GetName().StartsWith(TEXT("/Game/Thames/Maps/")))return true;
        UWorldPartition* WP=W->GetWorldPartition();
        if(!WP||!WP->IsInitialized())return true;
        UUnrealEditorSubsystem* View=GEditor->GetEditorSubsystem<UUnrealEditorSubsystem>();
        FVector P; FRotator A;
        if(!View||!View->GetLevelViewportCameraInfo(P,A))return true;
        const bool bCounty=FParse::Param(FCommandLine::Get(),TEXT("MistCounty"));
        const bool bVega=FParse::Param(FCommandLine::Get(),TEXT("MistVega"));
        const FBox Region=bVega?FBox(FVector(-250000,-36400,-2600),FVector(-199000,3600,19800)):
            bCounty?FBox(FVector(-37200,-12900,-2600),FVector(4700,26600,17400)):
            FBox(FVector(-21800,-17200,-3400),FVector(17800,33800,24500));
        bool bCovered=false;
        for(const auto& Loader:WP->GetRegisteredEditorLoaderAdapters())
        {
            auto* Existing=Loader->GetLoaderAdapter();
            if(!Existing||!Existing->IsLoaded())continue;
            const auto Box=Existing->GetBoundingBox();
            if(Box.IsSet()&&Box->IsInsideOrOn(Region.GetCenter())){bCovered=true;break;}
        }
        if(!bCovered)
        {
            auto* RegionHandle=WP->CreateEditorLoaderAdapter<FLoaderAdapterShape>(W,Region,
                bVega?TEXT("Miles Street"):bCounty?TEXT("County Hall"):TEXT("Jubilee Gardens"));
            RegionHandle->GetLoaderAdapter()->Load();
        }
        const FVector Camera=bVega?FVector(-239900.,-19500.,1560.):
            bCounty?FVector(-32847.,820.,1870.):FVector(4010.,21100.,4100.);
        const FRotator Facing=bVega?FRotator(22.,18.,0.):
            bCounty?FRotator(6.,37.,0.):FRotator(-15.5,-119.,0.);
        View->SetLevelViewportCameraInfo(Camera,Facing);
        const bool bPositioned=View->GetLevelViewportCameraInfo(P,A)&&P.Equals(Camera,2.);
        int32 Count=0;
        for(TActorIterator<AActor> It(W);It;++It)
            if(It->GetActorLabel().StartsWith(TEXT("Fin_")))++Count;
        UE_LOG(LogTemp,Display,TEXT("MIST_WORKBENCH map=%s camera=%d loaded=%d modeling=%d"),
            *W->GetName(),int(bPositioned),Count,int(FModuleManager::Get().IsModuleLoaded(TEXT("ModelingToolsEditorMode"))));
        if(bCheck)FPlatformMisc::RequestExitWithStatus(false,(Count>0&&bPositioned)?0:9);
        return false;
    }
public:
    virtual void StartupModule() override
    {
        if(IsRunningCommandlet()||!GIsEditor||!FParse::Param(FCommandLine::Get(),TEXT("MistWorkbench")))return;
        bCheck=FParse::Param(FCommandLine::Get(),TEXT("MistCheckView"))&&FParse::Param(FCommandLine::Get(),TEXT("unattended"));
        Handle=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this,&FThamesForgeModule::Tick),.5f);
    }
    virtual void ShutdownModule() override
    {
        if(Handle.IsValid())FTSTicker::GetCoreTicker().RemoveTicker(Handle);
    }
};
IMPLEMENT_MODULE(FThamesForgeModule,ThamesForge)
