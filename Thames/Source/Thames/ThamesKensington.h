#pragma once
#include "CoreMinimal.h"
#include "ThamesData.h"
#include "ThamesLocalGuide.h"
#include "Engine/StreamableManager.h"

class UStaticMeshComponent;
class UPointLightComponent;

// Loaded alongside PlaneWalk only when the optional district index is installed.
struct FThamesKensington
{
    struct FStreet
    {
        FString Name;
        double X,Y,Bearing;
        int32 Kind;
        double At;
    };
    static constexpr int32 Count=9;
    static bool West(const FVector& P){return P.Y < -200000.;}
    TArray<ThamesLocalGuide::FEntry> Stops;
    TArray<FStreet> Streets;
    TArray<FThamesPath> Guides;
    bool Open();
    void Update(AActor* Host,const FVector& Feet,bool Waiting,float Delta,int32 Weather);
    bool Ready=true,Failed=false;
    bool HasCellResources() const;
    ~FThamesKensington();

private:
    struct FCell
    {
        FVector Origin;
        FVector2D Min,Max;
        struct FLamp
        {
            FVector Position;
            FLinearColor Hue;
            float Day=0,Dusk=0;
            TWeakObjectPtr<UPointLightComponent> Light;
        };
        TArray<FLamp> Lamps;
        void LightStreet(AActor* Host,const FVector& Feet,bool Night);
        TArray<FSoftObjectPath> Paths;
        TArray<TArray<FTransform>> Kits;
        TSharedPtr<FStreamableHandle> Ticket;
        TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;
        bool Broken=false;
        void Release();
        bool Register(AActor* Host);
    };
    struct FBackdropSlot
    {
        TWeakObjectPtr<UStaticMeshComponent> Mesh;
        int32 Index=0;
    };
    TArray<FBackdropSlot> Backdrop;
    bool MaskBackdrop(AActor* Host);
    void RestoreBackdrop();
    TArray<FCell> Cells;
    float Next=0;
    bool Active=false;
};
