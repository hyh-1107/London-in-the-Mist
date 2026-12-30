#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Journey198.generated.h"

class UAnimSequence;

// Kilometre-scale origins never enter compressed bone tracks. The bicycle,
// garment channels, and root travel have exactly one clock.
UCLASS(BlueprintType)
class RUNWAY_API UJourney198 : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Journey") TObjectPtr<UAnimSequence> Sequence;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Journey") FName RiderId;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Journey") int32 Frequency=60;
    UPROPERTY() TArray<float> Signals;
    static constexpr int Stride=24;
    int32 Frames() const {return Signals.Num()/Stride;}
    bool Read(float At,float* Out) const {
        const int32 N=Frames();
        if(N<2 || !Out || !FMath::IsFinite(At))return false;
        const float Time=FMath::Clamp(At,0.f,float(N-1));
        const int i=FMath::Min(int(Time),N-2);
        const auto* X=Signals.GetData()+i*Stride;
        for(int j=0;j<Stride;++j)Out[j]=FMath::Lerp(X[j],X[j+Stride],Time-i);
        return true;
    }
};