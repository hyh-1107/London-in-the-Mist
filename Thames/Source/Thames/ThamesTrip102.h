#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ThamesTrip102.generated.h"

class UStaticMesh;

// The game reads only the schedule and mesh addresses on entry.
// Geometry follows the same distance and async dispatch rules as the pier.
UCLASS()
class THAMES_API UThamesTrip102 final : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY()
    FString Chart;
    UPROPERTY()
    TArray<uint8> Positions;
    UPROPERTY()
    TArray<TSoftObjectPtr<UStaticMesh>> Furniture;
};
