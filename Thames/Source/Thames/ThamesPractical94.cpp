// Narrow cone practicals and conservative spatial screening for the original fixtures.
#include "ThamesLife.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Engine/World.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

namespace ThamesPractical
{
    struct FPool
    {
        float N,E,H,DX,DY,DZ,Radius,Cone,Day,Night,Temperature;
    };
    static constexpr FPool Pools[]={
#include "ThamesPools94.inl"
    };
    static constexpr double Travel=1800.;
}
void FThamesLife::BuildLightIndex94()
{
    using namespace ThamesPractical;
    const bool bPreview=FParse::Param(FCommandLine::Get(),TEXT("THLayers96"));
    const bool bNewStreet=bPreview||(World&&(World->GetMapName().Contains(TEXT("Landing96"))||World->GetMapName().Contains(TEXT("Borough97"))||World->GetMapName().Contains(TEXT("Confluence98"))||World->GetMapName().Contains(TEXT("Margins99E"))||World->GetMapName().Contains(TEXT("Borough103"))||World->GetMapName().Contains(TEXT("Crown102"))||World->GetMapName().Contains(TEXT("Dials101"))));
    if(bNewStreet&&!FParse::Param(FCommandLine::Get(),TEXT("TH90Light")))
    {
        for(const FPool& Q:Pools)
        {
            FPractical P;
            const FVector Direction(Q.DX,Q.DY,Q.DZ);
            P.Base=FTransform(Direction.Rotation(),FVector(Q.N,Q.E,Q.H));
            P.Power=Q.Day;
            P.Width=Q.Night;
            P.Type=2;
            P.Cone=Q.Cone;
            P.Radius=Q.Radius;
            P.Colour=FLinearColor::MakeFromColorTemperature(Q.Temperature);
            P.bPool94=true;
            Lamps.Add(MoveTemp(P));
        }
    }
    bLampWindow94=false;
    LightBounds94.Reset(Lamps.Num());
    LocalLights94.Reset();
    // 1.12 bounds the largest sky factor in Conditions including wet and night.
    // 1.42 covers photography. Include the entire hold band, camera movement
    // since last query and an extra metre for float conversion at map scale.
    for(const auto& L:Lamps)
    {
        const float Flux=FMath::Max(0.f,L.Power)*1.12f;
        float Limit=1.42f*FMath::Clamp(4600.f+575.f*FMath::Sqrt(Flux)+(L.Type==1?.6f*L.Width:0.f),4650.f,30700.f);
        if(L.bConcourse)Limit=2180.f;
        if(L.bStreet)Limit=FMath::Max(Limit,19000.f);
        if(L.bWash)Limit=FMath::Max(Limit,83900.f);
        if(L.bBridge)Limit=FMath::Max(Limit,49200.f);
        if(L.bPalace)Limit=FMath::Max(Limit,114000.f);
        if(L.bPool94)Limit=2850.f;
        const FVector P=L.Base.GetTranslation();
        LightBounds94.Emplace(float(P.X),float(P.Y),float(P.Z),
            L.Track<0?FMath::Square(Limit+float(Travel)+1570.f):TNumericLimits<float>::Max());
    }
    UE_LOG(LogTemp,Display,TEXT("THAMES_POOLS94 indexed=%d map=%d"),LightBounds94.Num(),int32(bNewStreet));
}
void FThamesLife::FindPracticalLights94(const FVector& Eye)
{
    using namespace ThamesPractical;
    if(bLampWindow94&&FVector::DistSquared(LastLampEye94,Eye)<Travel*Travel)return;
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_LampWindow94);
    static const bool bFull=FParse::Param(FCommandLine::Get(),TEXT("THAllLights"));
    static const bool bPrint=FParse::Param(FCommandLine::Get(),TEXT("THLampAudit"));
    LocalLights94.Reset();
    const float X=float(Eye.X),Y=float(Eye.Y),Z=float(Eye.Z);
    const bool bBounds=bFull||LightBounds94.Num()!=Lamps.Num();
    // Original order is intentional, including track-mounted lamps and equal scores.
    for(int32 I=0;I<Lamps.Num();++I)
    {
        if(!bBounds)
        {
            const auto& B=LightBounds94[I];
            const float D2=FMath::Square(X-B.X)+FMath::Square(Y-B.Y)+FMath::Square(Z-B.Z);
            if(D2>B.W)continue;
        }
        LocalLights94.Add(I);
    }
    bLampWindow94=true;
    LastLampEye94=Eye;
    if(bPrint)UE_LOG(LogTemp,Display,TEXT("THAMES_LAMP_WINDOW count=%d of=%d"),LocalLights94.Num(),Lamps.Num());
}
