#include "ThamesTrip102.h"
#include "ThamesLife.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"
#include "Serialization/JsonSerializer.h"

bool FThamesLife::LoadTrip102(TMap<FString,TSoftObjectPtr<UStaticMesh>>& Pool,const TSharedPtr<FJsonObject>& Source)
{
    constexpr int32 Members=9,Length=792;
    if(!Source||!Source->HasField(TEXT("instances"))||Source->HasField(TEXT("excursion")))return false;
    const TCHAR* Name=TEXT("/Game/Thames/Voyage102/Launch102.Launch102");
    // Map authoring and theatre projects may intentionally lack the river chart.
    if(!FPackageName::DoesPackageExist(TEXT("/Game/Thames/Voyage102/Launch102")))return true;
    auto* D=LoadObject<UThamesTrip102>(nullptr,Name);
    if(!D||D->Positions.Num()!=Members*Length*40||D->Furniture.Num()!=19)return false;
    TSharedPtr<FJsonObject> Doc;
    auto Reader=TJsonReaderFactory<>::Create(D->Chart);
    if(!FJsonSerializer::Deserialize(Reader,Doc)||!Doc||Doc->GetIntegerField(TEXT("version"))!=1)return false;
    const auto& Trip=Doc->GetObjectField(TEXT("excursion"));
    const auto& MembersAtDock=Doc->GetArrayField(TEXT("instances"));
    if(!Trip||Trip->GetArrayField(TEXT("tracks")).Num()!=Members||MembersAtDock.Num()!=22)return false;
    const int32 Base=Tracks.Num();
    if(Base!=Clips.Num()||!Base||(Keys.Num()-KeyBase)%40)return false;
    for(const auto& Pointer:D->Furniture)
    {
        if(Pointer.IsNull())return false;
        Pool.Add(Pointer.ToSoftObjectPath().GetAssetName(),Pointer);
    }
    auto Instances=Source->GetArrayField(TEXT("instances"));
    for(const auto& V:MembersAtDock)
    {
        auto Record=V->AsObject();
        const auto Id=Record->GetStringField(TEXT("id"));
        const int32 I=Record->GetIntegerField(TEXT("track"));
        if(!Pool.Contains(Id)||I < -1||I>=Members||Record->HasField(TEXT("passenger")))return false;
        if(I>=0)Record->SetNumberField(TEXT("track"),Base+I);
        Instances.Add(V);
    }
    const int32 RootIndex=Trip->GetIntegerField(TEXT("launch"));
    if(RootIndex<0||RootIndex>=Members)return false;
    const uint32 Clip0=uint32((Keys.Num()-KeyBase)/40);
    TArray<TSharedPtr<FJsonValue>> Motion;
    for(int32 I=0;I<Members;++I)
    {
        Clips.Add(FClip{Clip0+uint32(I*Length),uint32(Length),65.95833587646484f,Base+I,0});
        Motion.Add(MakeShared<FJsonValueNumber>(Base+I));
    }
    Keys.Append(D->Positions);
    Tracks.SetNum(Clips.Num());
    LaunchBody102=Base+RootIndex;
    Trip->SetArrayField(TEXT("tracks"),MoveTemp(Motion));
    Source->SetObjectField(TEXT("excursion"),Trip);
    Source->SetArrayField(TEXT("instances"),MoveTemp(Instances));
    return true;
}
