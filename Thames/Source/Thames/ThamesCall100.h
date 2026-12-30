#pragma once
#include "CoreMinimal.h"
#include <atomic>
// A memory-only station voice. The audio renderer only reads immutable samples after publication.
struct FThamesCall100
{
    TArray<float> Lines[10];
    std::atomic<int32> Ready{0}; // LCID, zero while loading, -1 if not installed
    static TSharedRef<FThamesCall100,ESPMode::ThreadSafe> Start();
};
