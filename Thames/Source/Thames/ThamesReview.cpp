// Editor-only look development. A survey still can use a small manifest of new
// components against an unchanged shipping district. No preview data in a game build.
#if WITH_EDITOR
#include "ThamesDistrict.h"
#include "ThamesData.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"

namespace ThamesReview
{
static bool Active()
{
    static const bool bReview=FParse::Param(FCommandLine::Get(),TEXT("SurveyTest")) &&
        (FParse::Param(FCommandLine::Get(),TEXT("THLayers96"))||FParse::Param(FCommandLine::Get(),TEXT("THLayers98"))||
         FParse::Param(FCommandLine::Get(),TEXT("THMargins99"))||FParse::Param(FCommandLine::Get(),TEXT("THNorth101"))) &&
        FParse::Param(FCommandLine::Get(),TEXT("game"));
    return bReview;
}
static TSharedPtr<FJsonObject> Sheet()
{
    static TSharedPtr<FJsonObject> Doc;
    if(Doc.IsValid())return Doc;
    FString Text;
    const TCHAR* SheetFile=FParse::Param(FCommandLine::Get(),TEXT("THOrange103"))?
        TEXT("../build/Review103/review.json"):FParse::Param(FCommandLine::Get(),TEXT("THNorth101"))?
        TEXT("../build/Review101/review.json"):FParse::Param(FCommandLine::Get(),TEXT("THMargins99"))?
        TEXT("../build/Review99E/review.json"):FParse::Param(FCommandLine::Get(),TEXT("THLayers98"))?
        TEXT("../build/Review98/review.json"):TEXT("../build/Review96/review.json");
    if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectDir()/SheetFile)) ||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Doc))
    {
        UE_LOG(LogTemp,Fatal,TEXT("THAMES_REVIEW missing review manifest"));
    }
    return Doc;
}
void Mask(AThamesDistrict* District)
{
    if(!Active())return;
    const auto& Names=Sheet()->GetObjectField(TEXT("replace"));
    const TArray<TSharedPtr<FJsonValue>>* Ids=nullptr;
    if(!Names->TryGetArrayField(District->SurveyId.ToString(),Ids))return;
    TInlineComponentArray<UStaticMeshComponent*> Meshes(District);
    for(auto* Mesh:Meshes)if(Mesh->GetStaticMesh())
    {
        for(const auto& Key:*Ids)if(Key->AsString()==Mesh->GetStaticMesh()->GetName())
        {
            Mesh->SetVisibility(false);
            Mesh->SetHiddenInGame(true);
            Mesh->SetCastShadow(false);
            if(FParse::Param(FCommandLine::Get(),TEXT("THLayers98"))&&District->Layer==TEXT("Walk"))
            {
                // Retire the old body for this editor run; preview collision is supplied by Attach.
                UE_LOG(LogTemp,Display,TEXT("THAMES_CUT98 masked %s %s"),*District->SurveyId.ToString(),*Mesh->GetStaticMesh()->GetName());
                Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
                Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                if(Mesh->IsRegistered())Mesh->UnregisterComponent();
            }
            break;
        }
    }
}
void Attach(AThamesBindings* Host)
{
    if(!Active())return;
    auto Data=Sheet();
    int32 Groups=0,Instances=0;
    if(FParse::Param(FCommandLine::Get(),TEXT("THLayers98")))
    {
        for(const auto& Key:Data->GetArrayField(TEXT("movables")))
        {
            const FString Id=Key->AsString();
            const FString Path=FString(TEXT("/Game/Thames/Mesh/"))+Id.Mid(2,2)+TEXT("/")+Id+TEXT(".")+Id;
            Host->Movables.AddUnique(TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Path)));
        }
    }
    for(const auto& Value:Data->GetArrayField(TEXT("visible")))
    {
        auto Part=Value->AsObject();
        FString Id=Part->GetStringField(TEXT("mesh"));
        FString Path=FString(TEXT("/Game/Thames/Mesh/"))+Id.Mid(2,2)+TEXT("/")+Id+TEXT(".")+Id;
        UStaticMesh* Asset=LoadObject<UStaticMesh>(nullptr,*Path);
        if(!Asset){UE_LOG(LogTemp,Fatal,TEXT("THAMES_REVIEW missing %s"),*Path);return;}
        auto* Group=NewObject<UInstancedStaticMeshComponent>(Host,NAME_None,RF_Transient);
        Group->SetStaticMesh(Asset);
        Group->SetMobility(EComponentMobility::Movable);
        Group->SetCanEverAffectNavigation(false);
        Group->SetGenerateOverlapEvents(false);
        bool bWalk=false;
        Part->TryGetBoolField(TEXT("studioWalk"),bWalk);
        Group->SetCollisionProfileName(bWalk?TEXT("BlockAll"):TEXT("NoCollision"));
        Group->SetCollisionEnabled(bWalk?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
        Group->SetCastShadow(!bWalk&&Part->GetIntegerField(TEXT("kind"))!=0);
        if(bWalk){Group->SetVisibility(false);Group->SetHiddenInGame(true);}
        Group->SetupAttachment(Host->GetRootComponent());
        TArray<FTransform> Items;
        for(const auto& Entry:Part->GetArrayField(TEXT("items")))
        {
            const auto& Numbers=Entry->AsArray();
            Items.Emplace(FThamesSurvey::Q(Numbers,3),FThamesSurvey::V(Numbers),FThamesSurvey::V(Numbers,7));
        }
        Group->RegisterComponent();
        Group->AddInstances(Items,false,true,false);
        Instances+=Items.Num();++Groups;
    }
    UE_LOG(LogTemp,Display,TEXT("THAMES_REVIEW geometry=%d placed=%d"),Groups,Instances);
}
}
#endif
