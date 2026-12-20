#include "ThamesLighting.h"
#include "ThamesData.h"
#include "HAL/FileManager.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace ThamesLights
{
// Bump this when either the record layout or the JSON classification rules change.
constexpr uint32 Version=0x314C4854; // THL1
constexpr int32 MaxBytes=64*1024*1024;
constexpr int32 MaxRecords=200000;
using FS=FThamesSurvey;

static FString CachePath()
{
    return FS::Asset(TEXT("ThamesLights.bin"));
}

static bool Parse(const TArray<uint8>& Source,FThamesLighting& Out)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_ParseLights);
    FString Text;
    FFileHelper::BufferToString(Text,Source.GetData(),Source.Num());
    auto Reader=TJsonReaderFactory<>::Create(Text);
    FS::FEntry Lighting;
    if(!FJsonSerializer::Deserialize(Reader,Lighting)||!Lighting||!Lighting->HasTypedField<EJson::Array>(TEXT("fixtures")))return false;
    const TArray<TSharedPtr<FJsonValue>>* Planes=nullptr;
    if(Lighting->TryGetArrayField(TEXT("displays"),Planes))
    {
        Out.bHasDisplays=true;
        for(const auto& Val:*Planes)
        {
            const auto& V=Val->AsArray();
            if(V.Num()!=7)continue;
            FThamesLighting::FShopPlane D;
            D.Where=FVector(V[0]->AsNumber(),V[1]->AsNumber(),V[2]->AsNumber());
            D.Normal=FVector(V[3]->AsNumber(),V[4]->AsNumber(),0.).GetSafeNormal();
            D.HalfWidth=V[5]->AsNumber();
            D.Id=V[6]->AsNumber();
            if(D.HalfWidth>16. && !D.Normal.ContainsNaN() && !D.Where.ContainsNaN())Out.Displays.Add(D);
        }
    }
    Out.Fixtures.Reserve(Lighting->GetArrayField(TEXT("fixtures")).Num());
    for(const auto& Val:Lighting->GetArrayField(TEXT("fixtures")))
    {
        auto& Item=Val->AsObject();auto& P=Out.Fixtures.AddDefaulted_GetRef();
        const FString Mode=Item->GetStringField(TEXT("kind"));
        P.Type=(Mode==TEXT("AREA"))?1:(Mode==TEXT("SPOT"))?2:0;
        auto C=FS::V(Item->GetArrayField(TEXT("color")));P.Colour=FLinearColor(C.X,C.Y,C.Z);
        P.Power=Item->GetNumberField(TEXT("watts"));P.bEvening=Item->GetBoolField(TEXT("night"));
        const FString Fixture=Item->GetStringField(TEXT("name"));
        P.bShop=Fixture.StartsWith(TEXT("Hospitality"))||Fixture.StartsWith(TEXT("Café"))||Fixture.StartsWith(TEXT("Saloon"));
        P.bStreet=Fixture.StartsWith(TEXT("Pavement"))||Fixture.StartsWith(TEXT("Sturgeon"))||Fixture.StartsWith(TEXT("Pier light"));
        P.bBridge=Fixture.StartsWith(TEXT("Arch "));
        P.bFascia=Fixture.Contains(TEXT("Red Lion"))||Fixture.Contains(TEXT("fascia"));
        P.bSconce=Fixture.Contains(TEXT("Pub • wall"))||Fixture.Contains(TEXT("Pub • threshold"));
        P.bArcade=P.bShop&&Fixture.Contains(TEXT("Bridge Street •"));
        P.bLibrary=P.bShop&&!P.bArcade&&Fixture.Contains(TEXT("Bridge Street"));
        P.bCanopy=P.bShop&&Fixture.Contains(TEXT("Arcade"));
        P.bDisplay=P.bShop&&Fixture.Contains(TEXT("display"));
        P.bDeepCase=P.bDisplay&&Fixture.StartsWith(TEXT("Hospitality | Embankment display |"));
        P.bCrown=P.bShop&&Fixture.Contains(TEXT("fascia"));
        P.bClock=Fixture.StartsWith(TEXT("Clock chamber"))||Fixture.StartsWith(TEXT("Clock & Palace"));
        P.bPalace=P.bClock||Fixture.StartsWith(TEXT("Flood • Victoria"))||Fixture.StartsWith(TEXT("Terrace • warm"));
        P.bWash=!P.bShop&&P.Type==1&&(P.Power>980||Fixture.Contains(TEXT("Flood"))||Fixture.StartsWith(TEXT("Façade")));
        P.Radius=Item->GetNumberField(TEXT("radius"));P.Width=Item->GetNumberField(TEXT("w"));P.Height=Item->GetNumberField(TEXT("h"));P.Cone=Item->GetNumberField(TEXT("cone"));
        const FVector Direction=FS::V(Item->GetArrayField(TEXT("forward")));
        const FVector Up=FS::V(Item->GetArrayField(TEXT("up")));
        P.Base=FTransform(FRotationMatrix::MakeFromXZ(Direction,Up).ToQuat(),FS::V(Item->GetArrayField(TEXT("at"))));
        P.Track=Item->GetIntegerField(TEXT("track"));
    }
    return true;
}

// Archive fields explicitly. Never persist UObject handles, runtime mounts or struct padding.
static bool Records(FArchive& Ar,FThamesLighting& Data)
{
    int32 Count=Data.Fixtures.Num(),Panels=Data.Displays.Num();
    Ar<<Count<<Panels<<Data.bHasDisplays;
    if(Ar.IsError()||Count<0||Count>MaxRecords||Panels<0||Panels>MaxRecords||(!Data.bHasDisplays&&Panels))return false;
    if(Ar.IsLoading())
    {
        if(Ar.TotalSize()-Ar.Tell()<int64(Count)*100+int64(Panels)*56)return false;
        Data.Fixtures.SetNum(Count);
        Data.Displays.SetNum(Panels);
    }
    for(auto& P:Data.Fixtures)
    {
        Ar<<P.Base<<P.Colour<<P.Power<<P.Radius<<P.Width<<P.Height<<P.Cone<<P.Type<<P.Track;
        Ar<<P.bWash<<P.bShop<<P.bBridge<<P.bStreet<<P.bFascia<<P.bSconce<<P.bArcade<<P.bLibrary
          <<P.bCanopy<<P.bDisplay<<P.bDeepCase<<P.bCrown<<P.bPalace<<P.bClock<<P.bEvening;
        if(Ar.IsError()||P.Type<0||P.Type>2||!P.Base.IsValid())return false;
    }
    for(auto& D:Data.Displays)
    {
        Ar<<D.Where<<D.Normal<<D.HalfWidth<<D.Id;
        if(Ar.IsError()||D.Where.ContainsNaN()||D.Normal.ContainsNaN()||!(D.HalfWidth>16.f))return false;
    }
    return true;
}

static bool Decode(TArray<uint8>& Bytes,uint32 SourceCrc,FThamesLighting& Out)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_DecodeLights);
    if(Bytes.Num()<24||Bytes.Num()>MaxBytes)return false;
    FMemoryReader Reader(Bytes,true);
    uint32 Tag=0,Original=0,Payload=0;
    Reader<<Tag<<Original<<Payload;
    const int32 Start=int32(Reader.Tell());
    if(Tag!=Version||Original!=SourceCrc||Payload!=FCrc::MemCrc32(Bytes.GetData()+Start,Bytes.Num()-Start))return false;
    FThamesLighting Temp;
    if(!Records(Reader,Temp)||Reader.Tell()!=Bytes.Num())return false;
    Temp.bFromCache=true;
    Out=MoveTemp(Temp);
    return true;
}

#if WITH_EDITOR
static bool Encode(FThamesLighting& Data,uint32 SourceCrc,TArray<uint8>& Bytes)
{
    FMemoryWriter Writer(Bytes,true);
    uint32 Tag=Version,Payload=0;
    Writer<<Tag<<SourceCrc<<Payload;
    const int32 Start=int32(Writer.Tell());
    if(!Records(Writer,Data)||Bytes.Num()>MaxBytes)return false;
    Payload=FCrc::MemCrc32(Bytes.GetData()+Start,Bytes.Num()-Start);
    Writer.Seek(Start-sizeof(uint32));
    Writer<<Payload;
    return !Writer.IsError();
}
#endif
}

TUniquePtr<FThamesLighting> FThamesLighting::Load(bool bForceJson)
{
    using namespace ThamesLights;
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_LoadLights);
    const double Start=FPlatformTime::Seconds();
    TArray<uint8> Source;
    if(!FFileHelper::LoadFileToArray(Source,*FS::Asset(TEXT("Lights.json")))||Source.IsEmpty())
    {
        UE_LOG(LogTemp,Error,TEXT("THAMES missing Lights.json"));
        return nullptr;
    }
    auto Result=MakeUnique<FThamesLighting>();
    if(!bForceJson)
    {
        const FString Path=CachePath();
        const int64 Size=IFileManager::Get().FileSize(*Path);
        if(Size>=0)
        {
            TArray<uint8> Bytes;
            if(Size>MaxBytes||!FFileHelper::LoadFileToArray(Bytes,*Path)||
               !Decode(Bytes,FCrc::MemCrc32(Source.GetData(),Source.Num()),*Result))
            {
                UE_LOG(LogTemp,Warning,TEXT("THAMES stale or invalid light cache, using Lights.json"));
            }
        }
    }
    if(!Result->bFromCache&&!Parse(Source,*Result))
    {
        UE_LOG(LogTemp,Error,TEXT("THAMES invalid Lights.json"));
        return nullptr;
    }
    Result->LoadMs=(FPlatformTime::Seconds()-Start)*1000.;
    return Result;
}

#if WITH_EDITOR
void FThamesLighting::Bake()
{
    using namespace ThamesLights;
    TArray<uint8> Source,Bytes,Check;
    FThamesLighting Data,Decoded;
    if(!FFileHelper::LoadFileToArray(Source,*FS::Asset(TEXT("Lights.json")))||Source.IsEmpty()||!Parse(Source,Data))
    {
        UE_LOG(LogTemp,Error,TEXT("THAMES cannot bake Lights.json"));
        return;
    }
    const uint32 Key=FCrc::MemCrc32(Source.GetData(),Source.Num());
    if(!Encode(Data,Key,Bytes)||!Decode(Bytes,Key,Decoded)||!Encode(Decoded,Key,Check)||Bytes!=Check)
    {
        UE_LOG(LogTemp,Error,TEXT("THAMES light cache round-trip failed"));
        return;
    }
    const FString Path=CachePath();
    const FString Temp=Path+TEXT(".tmp");
    if(!FFileHelper::SaveArrayToFile(Bytes,*Temp)||!IFileManager::Get().Move(*Path,*Temp,true,false))
    {
        IFileManager::Get().Delete(*Temp);
        UE_LOG(LogTemp,Warning,TEXT("THAMES light cache write failed, JSON remains available"));
        return;
    }
    UE_LOG(LogTemp,Display,TEXT("THAMES_LIGHT_BAKE bytes=%d fixtures=%d displays=%d"),Bytes.Num(),Data.Fixtures.Num(),Data.Displays.Num());
}
#endif
