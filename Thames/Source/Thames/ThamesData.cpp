#include "ThamesData.h"
#include "Misc/FileHelper.h"
#if WITH_EDITOR
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#endif
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"

FThamesKnot FThamesPath::Sample(double S) const
{
    if(Steps.IsEmpty())return {0,FVector::ZeroVector,FVector::ForwardVector};
    if(S<=Steps[0].Distance)return Steps[0];
    if(S>=Steps.Last().Distance)return Steps.Last();
    int lo=0,hi=Steps.Num()-1;
    while(hi-lo>1){int Mid=(lo+hi)/2;if(Steps[Mid].Distance>S)hi=Mid;else lo=Mid;}
    const auto& A=Steps[lo];const auto& B=Steps[hi];
    double F=FMath::Clamp((S-A.Distance)/FMath::Max(1.e-5,B.Distance-A.Distance),0.,1.);
    return {S,FMath::Lerp(A.Feet,B.Feet,F),FMath::Lerp(A.Tangent,B.Tangent,F).GetSafeNormal()};
}
double FThamesPath::Nearest(const FVector& Position,double* OutDistance) const
{
    double Distance=DBL_MAX,At=0;
    if(Steps.Num()==1){At=Steps[0].Distance;Distance=FVector::DistSquared(Position,Steps[0].Feet);}
    for(int i=1;i<Steps.Num();++i)
    {
        const auto& A=Steps[i-1];const auto& B=Steps[i];
        const FVector AB=B.Feet-A.Feet;
        const double T=FMath::Clamp(FVector::DotProduct(Position-A.Feet,AB)/FMath::Max(AB.SizeSquared(),1.e-8),0.,1.);
        const double D=FVector::DistSquared(Position,A.Feet+T*AB);
        if(D<Distance){Distance=D;At=FMath::Lerp(A.Distance,B.Distance,T);}
    }
    if(OutDistance)*OutDistance=FMath::Sqrt(Distance);
    return At;
}
FString FThamesSurvey::Asset(const FString& Name)
{
#if WITH_EDITOR
    // Isolated game-in-editor review can exercise the exact new door and light data
    // without changing the map, operator's profile or production Survey files.
    if((Name==TEXT("Lights.json") || Name==TEXT("Population.json")) &&
       FParse::Param(FCommandLine::Get(),TEXT("game")) && FParse::Param(FCommandLine::Get(),TEXT("SurveyTest")) &&
       FParse::Param(FCommandLine::Get(),TEXT("THNorth101")))
    {
        const TCHAR* Path103=FParse::Param(FCommandLine::Get(),TEXT("THOrange103"))?TEXT("../build/Review103/Survey"):TEXT("../build/Review101/Survey");
        return FPaths::Combine(FPaths::ProjectDir(),Path103,Name);
    }
    if((Name==TEXT("Lights.json") || Name==TEXT("Population.json")) &&
       FParse::Param(FCommandLine::Get(),TEXT("game")) && FParse::Param(FCommandLine::Get(),TEXT("SurveyTest")) &&
       FParse::Param(FCommandLine::Get(),TEXT("THLayers98")))
    {
        return FPaths::Combine(FPaths::ProjectDir(),TEXT("../build/Review98/Survey"),Name);
    }
#endif
    return FPaths::Combine(FPaths::ProjectContentDir(),TEXT("Survey"),Name);
}
FThamesSurvey::FEntry FThamesSurvey::Read(const FString& Name)
{
    FString Text;
    if(!FFileHelper::LoadFileToString(Text,*Asset(Name)))
    {
        UE_LOG(LogTemp,Error,TEXT("THAMES file missing %s"),*Name);return {};
    }
    const TSharedRef<TJsonReader<>> Reader=TJsonReaderFactory<>::Create(Text);
    FEntry Data;
    if(!FJsonSerializer::Deserialize(Reader,Data)){UE_LOG(LogTemp,Error,TEXT("THAMES JSON %s : %s"),*Name,*Reader->GetErrorMessage());return {};}
    return Data;
}
FVector FThamesSurvey::V(const FNumbers& N,int i)
{
    return FVector(N[i]->AsNumber(),N[i+1]->AsNumber(),N[i+2]->AsNumber());
}
FQuat FThamesSurvey::Q(const FNumbers& N,int i)
{
    return FQuat(N[i]->AsNumber(),N[i+1]->AsNumber(),N[i+2]->AsNumber(),N[i+3]->AsNumber()).GetNormalized();
}
bool FThamesSurvey::Open()
{
    const FEntry Data=Read(TEXT("Survey.json"));if(!Data)return false;
    bPilot=Data->GetStringField(TEXT("stage"))==TEXT("pilot");
    for(const auto& Entry:Data->GetArrayField(TEXT("cameras")))
    {
        const auto& Rec=Entry->AsObject();FThamesLens Cam;
        Cam.Number=Rec->GetIntegerField(TEXT("number"));Cam.Name=Rec->GetStringField(TEXT("name"));
        Cam.Centre=V(Rec->GetArrayField(TEXT("p")));Cam.Q=Q(Rec->GetArrayField(TEXT("q")));
        Cam.Fov=Rec->GetNumberField(TEXT("fov"));
        const auto& Shift=Rec->GetArrayField(TEXT("shift"));
        Cam.Shift=FVector2D(Shift[0]->AsNumber(),Shift[1]->AsNumber());
        const auto& Seat=Rec->GetArrayField(TEXT("seat"));
        if(Seat.Num()>=3){Cam.Capsule=V(Seat);Cam.bAboard=true;}
        Lenses.Add(MoveTemp(Cam));
    }
    int Knots=0;
    for(const auto& Entry:Data->GetArrayField(TEXT("routes")))
    {
        auto& Rec=Entry->AsObject();auto& Curve=Routes.AddDefaulted_GetRef();
        Curve.Name=Rec->GetStringField(TEXT("title"));
        auto& Path=Rec->GetArrayField(TEXT("waypoints"));Curve.Steps.Reserve(Path.Num());
        for(auto& Step:Path)
        {
            const auto& P=Step->AsArray();
            FThamesKnot K={P[0]->AsNumber(),V(P,1),FVector(P[4]->AsNumber(),P[5]->AsNumber(),0).GetSafeNormal()};
            if(!Curve.Steps.IsEmpty()&&Curve.Steps.Last().Distance>K.Distance)
            {
                UE_LOG(LogTemp,Error,TEXT("Unordered path %s"),*Curve.Name);return false;
            }
            Curve.Steps.Add(K);Knots++;
        }
    }
    if(Routes.Num()==14)
    {
        FThamesPath Through;
        Through.Name=TEXT("15 • Golden Jubilee to Whitehall");
        auto Extend=[&](int N,double A,double B)
        {
            auto& Source=Routes[N-1];
            const bool Back=B<A;
            int j=Back?Source.Steps.Num()-1:0;
            for(;j>=0&&j<Source.Steps.Num();j+=Back?-1:1)
            {
                FThamesKnot Step=Source.Steps[j];
                if(Step.Distance<FMath::Min(A,B)*100-.005||Step.Distance>FMath::Max(A,B)*100+.005)continue;
                if(Back)Step.Tangent*=-1;
                if(Through.Steps.IsEmpty())Step.Distance=0;
                else
                {
                    double Gap=FVector::Dist(Step.Feet,Through.Steps.Last().Feet);
                    if(Gap<.1)continue;
                    if(Gap>37.)UE_LOG(LogTemp,Warning,TEXT("Thames path discontinuity %.3f cm on %d"),Gap,N);
                    Step.Distance=Through.Steps.Last().Distance+Gap;
                }
                Through.Steps.Add(Step);
            }
        };
        Extend(3,297.69,0.);Extend(2,732.6176,0.);Extend(1,498.9638,650.9262);
        FThamesPath Common=Through;
        Extend(4,0.,1000.);
        Routes.Add(MoveTemp(Through));
        Through=MoveTemp(Common);
        Through.Name=TEXT("16 • The Red Lion via the South Bank");
        while(!Through.Steps.IsEmpty()&&FVector::Dist(Through.Steps.Last().Feet,Routes[10].Steps[0].Feet)>.3)Through.Steps.Pop(EAllowShrinking::No);
        if(!Through.Steps.IsEmpty()){Extend(11,0.,500.);Routes.Add(MoveTemp(Through));}
    }
    UE_LOG(LogTemp,Display,TEXT("THAMES_SURVEY stage=%s cameras=%d routes=%d knots=%d"),bPilot?TEXT("pilot"):TEXT("city"),Lenses.Num(),Routes.Num(),Knots);
    return Lenses.Num()==346&&Routes.Num()>=14;
}
