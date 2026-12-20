#pragma once
#include "CoreMinimal.h"

// Only immutable fixture descriptions cross the worker boundary. Component
// handles, moving mounts and per-frame state belong to FThamesLife.
struct FThamesLighting
{
    struct FFixture
    {
        FTransform Base;
        FLinearColor Colour;
        float Power=0,Radius=0,Width=0,Height=0,Cone=0;
        bool bWash=false,bShop=false,bBridge=false,bStreet=false,bFascia=false,bSconce=false,bArcade=false,bLibrary=false,bCanopy=false,bDisplay=false,bDeepCase=false,bCrown=false,bPalace=false,bClock=false;

        bool bEvening=false;
        int Type=0,Track=-1;
    };
    struct FShopPlane
    {
        FVector Where,Normal;
        float HalfWidth=0.f;
        int32 Id=0;
    };
    TArray<FFixture> Fixtures;
    TArray<FShopPlane> Displays;
    bool bHasDisplays=false;
    bool bFromCache=false;
    double LoadMs=0.;

    static TUniquePtr<FThamesLighting> Load(bool bForceJson);
#if WITH_EDITOR
    static void Bake();
#endif
};
