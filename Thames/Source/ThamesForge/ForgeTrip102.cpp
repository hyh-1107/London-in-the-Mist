#include "ForgeIO.h"
#include "ThamesTrip102.h"
#include "Engine/StaticMesh.h"
#include "Misc/FileHelper.h"

bool Survey::BakeTrip102()
{
    const FString Path=TEXT("/Game/Thames/Voyage102/Launch102");
    const FString Home=TEXT("build/Portrait102/voyage/");
    const FDoc Inventory=Read(Home+TEXT("Chart.json"));
    if(!Inventory)return false;
    const bool CheckOnly=FParse::Param(*Options,TEXT("Readback"));
    auto* It=CheckOnly?Get<UThamesTrip102>(Path):Create<UThamesTrip102>(Path);
    if(!It)return false;
    FString Chart;
    TArray<uint8> Frames;
    if(!FFileHelper::LoadFileToString(Chart,*File(Home+TEXT("Chart.json")))||
       !FFileHelper::LoadFileToArray(Frames,*File(Home+TEXT("Locks.bin")))||
       Frames.Num()!=9*792*40)return false;
    TArray<TSoftObjectPtr<UStaticMesh>> Addresses;
    for(const auto& V:Inventory->GetArrayField(TEXT("meshes")))
    {
        const FString Name=V->AsString();
        const FString P=TEXT("/Game/Thames/Mesh/")+Name.Mid(2,2)+TEXT("/")+Name;
        auto* Mesh=Get<UStaticMesh>(P);
        if(!Mesh||Mesh->GetFName()!=FName(*Name))return false;
        Addresses.AddUnique(TSoftObjectPtr<UStaticMesh>(Mesh));
    }
    if(Addresses.Num()!=19)return false;
    if(CheckOnly)return It->Furniture==Addresses && It->Chart==Chart && It->Positions==Frames;
    It->Chart=MoveTemp(Chart);
    It->Positions=MoveTemp(Frames);
    It->Furniture=MoveTemp(Addresses);
    return Save(It);
}
