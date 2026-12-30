#include "ThamesWalker.h"
#include "ThamesInk.h"
#include "ThamesLocalGuide.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

// Opt-in riverside field notes. No spawned actors or polling traces. Save only first visits in the current local profile.
namespace ThamesWalkUp98
{
    struct FStop
    {
        FVector Stand,Face;
        const TCHAR* Title;
        const TCHAR* Street;
        const TCHAR* Note;
    };
    static const FStop Stops[]={
#include "ThamesImprints98.inl"
    };
    constexpr int32 Count=UE_ARRAY_COUNT(Stops);
    static_assert(Count>2&&Count<=32&&Count==ThamesLocalGuide::ImprintsCount98);
    struct FDrink { const TCHAR* Name; const TCHAR* Line; uint32 Ink; };
    constexpr FDrink Drinks[]={
        {TEXT("手冲咖啡"),TEXT("深烘焙    /    可可与烤坚果"),0x9B5339},
        {TEXT("英式红茶"),TEXT("红茶    /    佛手柑与柑橘"),0x277367},
        {TEXT("热可可"),TEXT("热牛奶    /    黑巧克力与肉桂"),0x723F51}
    };
    static void Cup(FThamesInk& D,double X,double Y,uint32 Color,double T)
    {
        constexpr uint32 Paper=0xF6F1E4;
        D.Dot(X+17,Y-1,9,Color);
        D.Dot(X+17,Y-1,5,Paper);
        D.Round(X-18,Y-11,35,24,9,Color);
        D.Round(X-18,Y-12,35,9,2,Color);
        D.Line(X-21,Y+17,X+22,Y+17,Color,3.f);
        for(int32 I=-1;I<=1;I++)
        {
            const double A=X+I*8.;
            for(int32 K=0;K<5;K++)
            {
                const double U=T*2.7+I+K*.82;
                D.Line(A+FMath::Sin(U)*1.9,Y-17-K*3.,A+FMath::Sin(U+.82)*1.9,Y-20-K*3.,Color,2.f,.76f-.085f*K);
            }
        }
    }
}
// Stable map addresses, separate from stars and history. Ignore unknown or corrupt IDs.
static constexpr TCHAR WalkLog98[]=TEXT("Thames.RiverJournal");
void AThamesWalker::ReadWalkLog98()
{
    if(Ephemeral96()||!UI.bReach||!GConfig)return;
    FString List;
    if(!GConfig->GetString(WalkLog98,TEXT("StampsV1"),List,GGameUserSettingsIni)||List.Len()>256)return;
    TArray<FString> Codes;
    List.ParseIntoArray(Codes,TEXT(","),true);
    for(const auto& Code:Codes)
    {
        int32 Id=0;
        if(Code.Len()!=3||!LexTryParseString(Id,*Code))continue;
        const int32 K=Id-ThamesLocalGuide::ImprintsBegin98;
        if(K>=0&&K<ThamesWalkUp98::Count)WalkMarks98|=1u<<K;
    }
}
void AThamesWalker::MarkWalkUp98(int32 K)
{
    using namespace ThamesWalkUp98;
    if(K<0||K>=Count||(WalkMarks98&(1u<<K)))return;
    WalkMarks98|=1u<<K;
    if(Ephemeral96()||!UI.bReach||!GConfig)return;
    FString List;
    for(int32 I=0;I<Count;++I)
    {
        if(!(WalkMarks98&(1u<<I)))continue;
        if(!List.IsEmpty())List+=TEXT(",");
        List+=FString::FromInt(ThamesLocalGuide::ImprintsBegin98+I);
    }
    GConfig->SetString(WalkLog98,TEXT("StampsV1"),*List,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}
int32 AThamesWalker::NextWalkUp98() const
{
    using namespace ThamesWalkUp98;
    if(WalkFocus98<0||WalkFocus98>=Count||bWalkMenu98)return INDEX_NONE;
    // Rank across-bank walks via Lambeth Bridge. Do not recommend straight across water.
    constexpr int32 Bridge=171-ThamesLocalGuide::ImprintsBegin98;
    auto Shore=[](int32 K){return K==0||(K>=2&&K<=6);};
    auto Delta=[](int32 A,int32 B){return FVector::Dist2D(Stops[A].Stand,Stops[B].Stand);};
    int32 Pick=INDEX_NONE;
    double Best=1.e12;
    for(int32 I=0;I<Count;++I)
    {
        if(WalkMarks98&(1u<<I))continue;
        const bool Cross=I!=Bridge&&WalkFocus98!=Bridge&&Shore(I)!=Shore(WalkFocus98);
        const double Cost=Cross?Delta(WalkFocus98,Bridge)+Delta(Bridge,I):Delta(WalkFocus98,I);
        if(Cost<Best){Best=Cost;Pick=I;}
    }
    return Pick;
}
int32 AThamesWalker::AtWalkUp98() const
{
    if(Cycling()||bFlying||bWaiting||Riding()||RidingMetro()||bTour||bInAir||Resting()||bCamera||!bLegends)return INDEX_NONE;
    const FVector Sight=Look.Vector().GetSafeNormal2D();
    using namespace ThamesWalkUp98;
    for(int32 K=0;K<Count;K++)
    {
        const auto& H=Stops[K];
        const FVector To=H.Face-Feet;
        const double Radius=K<2?236.:373.;
        if(FMath::Abs(To.Z)>93.||To.SizeSquared2D()>Radius*Radius)continue;
        const FVector Front=(H.Face-H.Stand).GetSafeNormal2D();
        if((To|Front)<17.||(To.GetSafeNormal2D()|Sight)<.29)continue;
        return K;
    }
    return INDEX_NONE;
}
FString AThamesWalker::WalkUpHint98() const
{
    const int32 K=AtWalkUp98();
    if(K<0)return FString();
    if(K<2)return TEXT("E    看看饮品单");
    return FString::Printf(TEXT("E    %s    ·    %s"),(WalkMarks98&(1u<<K))?TEXT("查看纪念章"):TEXT("盖纪念章"),ThamesWalkUp98::Stops[K].Title);
}
bool AThamesWalker::UseWalkUp98()
{
    const int32 K=AtWalkUp98();
    if(K<0)return false;
    WalkFocus98=K;
    bWalkMenu98=K<2;
    if(!bWalkMenu98)MarkWalkUp98(K);
    WalkMoment98=UI.Time;
    HintTime=IntroTime=0.f;
    if(bWalkMenu98)Speed=FVector::ZeroVector;
    return true;
}
void AThamesWalker::CloseWalkUp98()
{
    WalkFocus98=INDEX_NONE;
    bWalkMenu98=false;
}
bool AThamesWalker::WalkInput98(APlayerController* PC)
{
    if(WalkFocus98<0)return false;
    const auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    if(!bLegends||bCamera||bFlying||RidingMetro()||Cycling()||bTour||bWaiting||bAtlas||Stay96.Open()||bHelp||
       Press(EKeys::M)||Press(EKeys::H)||Press(EKeys::F)||Press(EKeys::V)||Press(EKeys::F7)||Press(EKeys::N)||
       Press(EKeys::G)||Press(EKeys::P)||Press(EKeys::B)||Press(EKeys::Tab))
    {CloseWalkUp98();return false;}
    if(Press(EKeys::Escape))
    {
        const bool bConsume=bWalkMenu98;
        CloseWalkUp98();
        return bConsume;
    }
    if(bWalkMenu98)
    {
        if(WalkFocus98!=AtWalkUp98()||PC->IsInputKeyDown(EKeys::W)||PC->IsInputKeyDown(EKeys::S)||Press(EKeys::SpaceBar))
        {CloseWalkUp98();return false;}
        Speed=FVector::ZeroVector;
        if(Press(EKeys::A)||Press(EKeys::Left)||Press(EKeys::MouseScrollUp))Flavour98=(Flavour98+2)%3;
        if(Press(EKeys::D)||Press(EKeys::Right)||Press(EKeys::MouseScrollDown))Flavour98=(Flavour98+1)%3;
        if(Press(EKeys::E)||Press(EKeys::Enter))
        {
            MarkWalkUp98(WalkFocus98);
            bWalkMenu98=false;
            WalkMoment98=UI.Time;
        }
        return true;
    }
    if(Press(EKeys::Enter)&&UI.bReach&&double(UI.Time)-WalkMoment98>.24)
    {
        const int32 Next=NextWalkUp98();
        if(Next!=INDEX_NONE)
        {
            CloseWalkUp98();
            ShowPlan(PC,true);
            FocusPlace(ThamesLocalGuide::ImprintsBegin98+Next,true);
            return true;
        }
    }
    if(Press(EKeys::E))
    {
        const bool bHere=AtWalkUp98()==WalkFocus98;
        CloseWalkUp98();
        if(bHere)return true;
    }
    if(double(UI.Time)-WalkMoment98>5.15)CloseWalkUp98();
    return false;
}
bool AThamesWalker::DrawWalkUp98(FThamesInk& D) const
{
    using namespace ThamesWalkUp98;
    if(WalkFocus98<0||WalkFocus98>=Count||!bLegends||bFlying||bCamera||Riding()||Cycling()||bPendingShot||bWaiting||RidingMetro())return false;
    const auto& Stop=Stops[WalkFocus98];
    const double T=FMath::Max(0.,double(UI.Time)-WalkMoment98);
    constexpr uint32 Paper=0xFCF6E7,Navy=0x0E2230,Soft=0x49676D,Brass=0xFFCC58,Tint=0x116D6D;
    const double Width=bWalkMenu98?484.:512.;
    const double X=D.X*.5-Width*.5;
    const double Travel=bWalkMenu98?0.:FMath::Clamp((T-4.9)*4.,0.,1.);
    const double Height=bWalkMenu98?172.:159.;
    const double Y=D.Y-Height-42.+(UI.bReduced100?0.:Height+43.)*(FMath::Square(1.-FMath::Min(1.,T*5.))+Travel*Travel);
    D.Box(X+1,Y+4,Width+1,Height+3,0x0C151A,.23);
    D.Box(X,Y,Width,Height,Paper,.979f);
    D.Box(X,Y,5,Height,bWalkMenu98?Navy:Tint);
    for(int J=1;J<=9;J++)D.Box(X+Width-5,Y+Height*J*.1-2,5,4,Navy,.78f);
    if(bWalkMenu98)
    {
        const auto& Item=Drinks[Flavour98];
        D.Print(Stop.Street,X+23,Y+23,17,Tint,0,true,false,227.f);
        D.Print(TEXT("沿河咖啡"),X+Width-21,Y+23,13,Soft,2,true);
        D.Line(X+22,Y+43,X+Width-23,Y+43,Soft,1,.28f);
        Cup(D,X+48,Y+88,Item.Ink,T);
        D.Print(Item.Name,X+93,Y+73,24,Navy,0,true);
        D.Print(Item.Line,X+94,Y+103,15,Soft);
        for(int I=0;I<3;I++)D.Dot(X+399+19*I,Y+84,I==Flavour98?6.:4.,I==Flavour98?Item.Ink:0xC0C6BC);
        D.Box(X+5,Y+123,Width-10,49,Navy);
        D.Print(TEXT("A   D    选择         E    取一杯         Esc    返回"),X+Width*.5,Y+144,16,Paper,1,true);
    }
    else
    {
        int32 Num=0;for(int32 I=0;I<Count;++I)if(WalkMarks98&(1u<<I))++Num;
        const bool bDrink=WalkFocus98<2;
        uint32 Hue=bDrink?Drinks[Flavour98].Ink:Tint;
        const double CX=X+61,CY=Y+62;
        D.Dot(CX,CY,39,Hue);D.Dot(CX,CY,36,Paper);
        if(bDrink)Cup(D,CX,CY+4,Hue,T);
        else
        {
            for(int I=0;I<28;I++)
            {
                const double A=I*(2.*UE_DOUBLE_PI)/28.;
                D.Dot(CX+FMath::Cos(A)*31,CY+FMath::Sin(A)*31,1.2,Hue);
            }
            D.Print(FString::Printf(TEXT("%02d"),1+WalkFocus98),CX,CY-4,24,Hue,1,true);
            D.Print(TEXT("SE  •  SW"),CX,CY+15,10,Hue,1,true);
        }
        D.Print(Stop.Street,X+116,Y+25,15,Soft,0,true,false,201);
        D.Print(FString::Printf(TEXT("%s    %02d / %02d"),Num==Count?TEXT("全套集齐"):TEXT("两岸手记"),Num,Count),X+Width-24,Y+25,14,Hue,2,true);
        D.Print(bDrink?Drinks[Flavour98].Name:Stop.Title,X+115,Y+59,23,Navy,0,true,false,365);
        D.Print(Stop.Note,X+116,Y+96,16,Soft,0,false,false,368);
        const int32 Next=NextWalkUp98();
        D.Line(X+22,Y+115,X+Width-22,Y+115,Soft,1,.19f);
        if(Next!=INDEX_NONE)
        {
            D.Box(X+23,Y+122,58,23,Navy);
            D.Print(TEXT("Enter"),X+52,Y+133,13,Paper,1,true);
            D.Print(Stops[Next].Title,X+94,Y+133,15,Tint,0,true,false,245);
            D.Print(TEXT("在地图看下一站"),X+Width-24,Y+133,14,Soft,2);
        }
        else
        {
            D.Dot(X+30,Y+134,7,0xA07325);
            D.Dot(X+30,Y+134,4,Brass);
            D.Print(TEXT("两岸印记已集齐，打开地图可以重访每一站。"),X+48,Y+133,15,Tint,0,true,false,431);
        }
        D.Round(X+16,Y+Height-5.,(Width-32.)*FMath::Clamp(1.-T/5.15,0.,1.),3.,1.,Brass);
    }
    return true;
}
