#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ThamesVisual105.h"
#include "ThamesMeadow.generated.h"

class AThamesDistrict;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;

// Shares the original leaf shader, textures, uniforms and wind. Only the maximum
// displacement reported to the primitive proxy differs for audited plant meshes.
UCLASS(Transient, NotBlueprintable)
class THAMES_API UThamesGustMaterial final : public UMaterialInstanceDynamic
{
    GENERATED_BODY()
public:
    void Bind(UMaterialInterface* Source,float InBoundCm=6.f) { BoundCm=InBoundCm; InitializeMID(Source); }
    virtual float GetMaxWorldPositionOffsetDisplacement() const override { return BoundCm; }
private:
    float BoundCm=6.f;
};

// World-local settings, also for cells that stream in after the player changed presets.
// The subsystem holds no reference to the district or its meshes.
UCLASS()
class THAMES_API UThamesMeadow final : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    void Select(bool bPhotography,bool bTrial,int32 Lighting,bool bGarden,const FThamesVisual105::View& Fine);
    void Configure(AThamesDistrict& District) const;
    void SetRaceStreets107(uint8 Active);
    uint8 RaceMask107()const{return RaceStreets107;}
    void Current105(int32& Tree,int32& End,int32& Cast)const{Tree=TreeWind;End=Reach;Cast=int32(bShade);}
    static void RecordGraphics(UWorld* World,const FString& Folder);
private:
    void ConfigureGust(UInstancedStaticMeshComponent* Grass) const;
    void ConfigureCanopy(UStaticMeshComponent* Part) const;
    mutable TWeakObjectPtr<UThamesGustMaterial> Gust;
    mutable TWeakObjectPtr<UThamesGustMaterial> Crown;
    mutable TWeakObjectPtr<UThamesGustMaterial> Branch;
    bool bTightCanopy=false;
    bool bTightGust=false;
    int32 Reach=12200;
    int32 Wind=0;
    bool bShade=true;
    int32 TreeWind=10700;
    int32 RangeMode=3;
    int32 Turf105=3;
    uint8 RaceStreets107=0;
};
