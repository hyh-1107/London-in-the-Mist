#pragma once
#include "CoreMinimal.h"
#include "ThamesSitter102.h"
#include "ThamesVisual105.h"

class APlayerController;
class UWorld;

struct FThamesOptions
{
    int32 Quality=0;       // 0 walk, 1 photograph
    int32 Upscale=0;       // 0 DLSS Quality, 1 Balanced, 2 TSR, 3 DLAA
    int32 Resolution=0;
    int32 Weather=1,BeforeTitle=0;
    int32 Lumen=-1;
    const TCHAR* LightName() const
    {
        if(Lumen<0)return Quality?TEXT("自动 · 完整"):TEXT("自动 · 关");
        return Lumen==2?TEXT("间接光＋场景反射"):Lumen==1?TEXT("间接光＋屏幕反射"):TEXT("关闭");
    }
    int32 WalkStyle=1;      // Light, grass shadow casting and distant wind. Photo has its own full preset.
    FThamesVisual105 Tune105;
    FThamesVisual105::View Visual105() const {return Tune105.Read(Quality,WalkStyle,Lumen);}
    void SetVisual105(int32 K,int32 Value){
        if(K<0)Tune105.Choose(Value,Quality,WalkStyle,Lumen);
        else Tune105.Edit(K,Value,Quality,WalkStyle,Lumen);
    }
    FThamesVisual105 Initial105;
    int32 BasePhoto105=0,BaseWalk105=0,BaseGI105=-1;
    void Remember105(){Initial105=Tune105;BasePhoto105=Quality;BaseWalk105=WalkStyle;BaseGI105=Lumen;}
    void Restore105(){Tune105=Initial105;Quality=BasePhoto105;WalkStyle=BaseWalk105;Lumen=BaseGI105;}
    int32 TrialLampLimit=-1;
    const TCHAR* WalkName() const {return WalkStyle==0?TEXT("精细"):WalkStyle==1?TEXT("均衡"):TEXT("流畅");}
    int32 Preset=0;
    int32 Audio=0,CycleVolume105=60,RadioVolume107=50;
    bool bStill100=false;
    int32 Cap=0;
    // Negative selects the calibrated cap. Manual targets remain absolute
    // displayed FPS, including when Streamline owns the frame limiter.
    int32 DisplayCap() const;
    FString CapName() const;
    void NextCap();
    float SpeedScale=1;
    float Sensitivity=.107f;
    float WalkFov=92.f; // horizontal degrees, independent of the photographic zoom
    float Screen=100;
    float RequestedScale=0;
    bool bFrameGen=false;
    bool bReflex=true;
    // Runtime switches stay independent of the offline test pass filters.
    // Bits 0..3 are walks, roads, wildlife and river service.
    int32 Activity95=15;
    bool Shows95(int32 Bit) const {return (Activity95 & (1 << Bit))!=0;}
    bool bThird=false;
    bool bClassic103=true;
    FThamesProfiles102 Profile102;
    int32 Coat96=0,Bike99=0;
    int32 BikeLens102=0,AirLens102=0,AirGear102=1;
    int32 Tune102[8]={52,52,52,52,52,52,52,52};
    bool bTest=false,bTestProfile=false;
    bool bDLSSCapable=false,bUsingDLSS=false,bFGCapable=false,bUsingFG=false,bReflexCapable=false;
    bool bIsolateCars=false,bIsolatePeople=false,bAuditShadows=false,bIsolateWheel=false;
    bool bApplied=false,bScreenSet=false,bNoLife=false,bNoLights=false,bNoTrees=false;
    FIntPoint Output=FIntPoint(2560,1600);
    // Only real full-screen changes own the viewport. CLI windows and headless work are left alone.
    int32 DisplayPhase=0,DisplayTicks=0,MatchedFrames=0;
    bool bDisplayRecovery=false,bManagedDisplay=false;
    void StartDisplay(APlayerController* PC);
    void ResizeDisplay(APlayerController* PC);
    void UpdateDisplay(APlayerController* PC,FIntPoint Size);
    void TraceDisplay(APlayerController* PC,const TCHAR* Event) const;
    FString ResolveName() const;
    FIntPoint Pixels() const;
    void Read();
    void Write() const;
    void Apply(APlayerController* PC,bool Resize=false);
    void Recheck(APlayerController* PC);
    static void Number(const TCHAR* Name,float Value);
};
