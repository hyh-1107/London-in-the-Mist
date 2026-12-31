#pragma once
#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "ThamesSound.generated.h"

struct FThamesLife;
struct FThamesMetro;
class FThamesGenerator;

UCLASS(ClassGroup=Audio, meta=(BlueprintSpawnableComponent))
class THAMES_API UThamesSound : public USynthComponent
{
    GENERATED_BODY()
public:
    UThamesSound(const FObjectInitializer& Init);
    bool Open(const FThamesLife& Life, bool bOffline);
    void Listen(const FThamesLife& Life, const FVector& P, const FRotator& R, int Weather, float Pace, int Mode, bool bTransition, float Delta, const FThamesMetro* Trip=nullptr, bool Airborne=false, float Rush=0.f, float Pulse=0.f);
    void ChangeSheet106(bool Back){++SheetCount106;Reverse106=Back;}
    void GridCue106(bool Release106){++GridCount106;Go106=Release106;}
    void Record(const FString& Folder, int Frame, double FPS);
    void Release();
    virtual ISoundGeneratorPtr CreateSoundGenerator(const FSoundGeneratorInitParams& InParams) override;
private:
    TSharedPtr<FThamesGenerator, ESPMode::ThreadSafe> Generator;
    TUniquePtr<FArchive> Recording;
    TArray<float> Wave;
    TSharedPtr<struct FAcoustic100> Street;
    float NextBird=2.1f;
    int Bird=0,GridCount106=0,SheetCount106=0;
    bool Reverse106=false;
    bool Go106=false;
};
