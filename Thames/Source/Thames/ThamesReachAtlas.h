#pragma once
#include "CoreMinimal.h"

class UTexture2D;
struct FThamesInk;
class FThamesAtlasPages;

// Shares the same overview and tile cache between the M map, the mini-map
// and place cards. Only the compressed index and overview load synchronously.
class FThamesReachAtlas
{
    TSharedPtr<FThamesAtlasPages> Pages;
public:
    UTexture2D* Open();
    void Draw(FThamesInk& D,UTexture2D* Base,FVector2D Left,FVector2D Size,FVector2D Top,FVector2D Area);
    int32 Cached()const;
    int32 Pending()const;
    int32 Failed()const;
};

