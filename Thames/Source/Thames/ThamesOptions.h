#pragma once
#include "CoreMinimal.h"

class APlayerController;
class UWorld;

struct FThamesOptions
{
    int32 Quality=0;       // 0 walk, 1 photograph
    int32 Upscale=0;       // 0 DLSS Quality, 1 Balanced, 2 TSR, 3 DLAA
    int32 Resolution=0;
    int32 Weather=1,BeforeTitle=0;
    int32 Lumen=-1;
    int32 Preset=0;
    int32 Audio=0;
    int32 Cap=0;
    float SpeedScale=1;
    float Sensitivity=.107f;
    float Screen=100;
    float RequestedScale=0;
    bool bFrameGen=false;
    bool bReflex=true;
    bool bThird=false;
    bool bTest=false,bTestProfile=false;
    bool bDLSSCapable=false,bUsingDLSS=false,bFGCapable=false,bUsingFG=false,bReflexCapable=false;
    bool bIsolateCars=false,bIsolatePeople=false,bAuditShadows=false,bIsolateWheel=false;
    bool bLegacyVegetation=false;
    bool bApplied=false,bScreenSet=false,bNoLife=false,bNoLights=false,bNoTrees=false;
    FIntPoint Output=FIntPoint(2560,1600);
    FString ResolveName() const;
    FIntPoint Pixels() const;
    void Read();
    void Write() const;
    void Apply(APlayerController* PC,bool Resize=false);
    void Recheck(APlayerController* PC);
    static void Number(const TCHAR* Name,float Value);
};
