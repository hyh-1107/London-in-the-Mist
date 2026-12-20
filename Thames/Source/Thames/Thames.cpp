#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "ThamesLighting.h"

class FThamesGameModule : public FDefaultGameModuleImpl
{
public:
    virtual void StartupModule() override
    {
        FDefaultGameModuleImpl::StartupModule();
#if WITH_EDITOR
        if(IsRunningCookCommandlet()&&FParse::Param(FCommandLine::Get(),TEXT("THBakeLights")))
        {
            FThamesLighting::Bake();
        }
#endif
    }
};
IMPLEMENT_PRIMARY_GAME_MODULE(FThamesGameModule, Thames, "Thames");
