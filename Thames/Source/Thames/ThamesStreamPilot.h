#pragma once
#include "CoreMinimal.h"


class UWorld;
struct FThamesMeter;

// Supplemental prediction only. The original three WP sources stay authoritative.
struct FThamesStreamPilot
{
    FThamesStreamPilot(UWorld* World,bool Enabled,const FThamesMeter& Meter,bool Trace);
    ~FThamesStreamPilot();
    void Reset(const FVector& P);
    void Ready(const FVector& P,bool Failed);
    void Verify(bool DLSS,bool Sound,bool Hud,bool Map);
    void Step(const FVector& Camera,const FVector& Lead,const FVector& Travel,const FVector& Bend,
              double Speed,double Dt,bool Supported,bool Paused,bool Busy,int32 Mode);
    void Close(const FString& Folder);
private:
    struct FCore;
    TUniquePtr<FCore> Core;
};
