#include "ThamesWalker.h"
#include "ThamesKensington.h"
#include "ThamesAtlas.h"
#include "ThamesLocalGuide.h"
#include "ThamesStreets.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Misc/ConfigCacheIni.h"
#include "HAL/PlatformProcess.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/SOverlay.h"
#include "Styling/CoreStyle.h"

namespace ThamesJournal
{
    const TCHAR* Section=TEXT("Thames.LocalDirectory");
    FString Fold(FString Q)
    {
        Q=Q.ToLower();Q.ReplaceInline(TEXT("è"),TEXT("e"));Q.ReplaceInline(TEXT("é"),TEXT("e"));
        for(auto Ch:{TEXT(" "),TEXT("'"),TEXT("’"),TEXT("·"),TEXT("–"),TEXT("."),TEXT("-")})Q.ReplaceInline(Ch,TEXT(""));
        return Q;
    }
    bool External(const FString& URL)
    {
        static const TCHAR* Hosts[]={
            TEXT("divernet.com"),TEXT("ratings.food.gov.uk"),TEXT("restaurants.subway.com"),
            TEXT("www.accessable.co.uk"),TEXT("www.cityexperiences.com"),TEXT("jubileegardens.org.uk"),TEXT("southbank.london"),
            TEXT("www.betweenthebridges.co.uk"),TEXT("www.westminster-abbey.org"),TEXT("www.visitsealife.com"),
            TEXT("www.thedungeons.com"),TEXT("www.londoneye.com"),
            TEXT("www.tesco.com"),TEXT("www.pret.co.uk"),TEXT("www.lolas.co.uk"),
            TEXT("www.allinlondon.co.uk"),TEXT("www.treatsfoods.co.uk"),TEXT("www.londononline.co.uk"),
            TEXT("www.southbankcentre.co.uk"),TEXT("www.foyles.co.uk"),TEXT("historicengland.org.uk"),
            TEXT("www.redlionwestminster.co.uk"),TEXT("www.ststephenstavern.co.uk"),TEXT("www.shop.parliament.uk")
        };
        if(URL.Len()>540||URL.Contains(TEXT("\\"))||URL.Contains(TEXT("\""))||URL.Contains(TEXT(" ")))return false;
        for(auto Char:URL)if(Char<32||Char>126)return false;
        if(URL.StartsWith(TEXT("https://www.google.com/maps/search/?api=1&query=")))return true;
        for(auto H:Hosts)if(URL.StartsWith(FString(TEXT("https://"))+H+TEXT("/")))return true;
        return false;
    }
}

void AThamesWalker::LoadJournal()
{
    if(bJournalRead)return;
    bJournalRead=true;
    if(bBatch)return;
    GConfig->GetBool(ThamesJournal::Section,TEXT("Mini"),UI.bMini,GGameUserSettingsIni);
    auto Load=[&](const TCHAR* Tag,TArray<int32>& Out)
    {
        FString Data;
        GConfig->GetString(ThamesJournal::Section,Tag,Data,GGameUserSettingsIni);
        TArray<FString> Ids;Data.ParseIntoArray(Ids,TEXT(","),true);
        for(const auto& ID:Ids)
        {
            int32 N=FCString::Atoi(*ID);
            if(ID.IsNumeric()&&ValidPlace(N))Out.AddUnique(N);
        }
    };
    Load(TEXT("Stars"),UI.Stars);Load(TEXT("History"),UI.History);
}
void AThamesWalker::StoreJournal()
{
    if(bBatch)return;
    auto Save=[&](const TCHAR* Tag,const TArray<int32>& List)
    {
        const FString Data=FString::JoinBy(List,TEXT(","),[](int I){return FString::FromInt(I);});
        GConfig->SetString(ThamesJournal::Section,Tag,*Data,GGameUserSettingsIni);
    };
    GConfig->SetBool(ThamesJournal::Section,TEXT("Mini"),UI.bMini,GGameUserSettingsIni);
    Save(TEXT("Stars"),UI.Stars);Save(TEXT("History"),UI.History);
    GConfig->Flush(false,GGameUserSettingsIni);
}

// Reserve the gallery's IDs even if a partial installation has fewer shops.
int32 AThamesWalker::PlaceCount()const
{
    return Kensington?ThamesLocalGuide::GalleryCount+Kensington->Stops.Num():
        ThamesLocalGuide::Total(Life.Shops.Num());
}
bool AThamesWalker::ValidPlace(int32 ID)const
{
    return ID>=0&&(ID<ThamesLocalGuide::Total(Life.Shops.Num())||
        (Kensington&&Kensington->Stops.IsValidIndex(ID-ThamesLocalGuide::GalleryCount)));
}
const ThamesLocalGuide::FEntry* AThamesWalker::GuideEntry(int32 ID)const
{
    const int32 Index=ID-ThamesLocalGuide::GalleryCount;
    if(Kensington&&Kensington->Stops.IsValidIndex(Index))return &Kensington->Stops[Index];
    return ThamesLocalGuide::Find(ID);
}

FVector AThamesWalker::Where(int32 ID)const
{
    if(const auto* Extra=GuideEntry(ID))
    {
        const int Index=ID-ThamesLocalGuide::First;
        if(ID<ThamesLocalGuide::GalleryCount&&Index<UE_ARRAY_COUNT(ThamesStreets::Marks))
        {
            const auto& Pin=ThamesStreets::Marks[Index];
            return FVector(Pin.N*100.,Pin.E*100.,Extra->Height*100.);
        }
        return Extra->Feet();
    }
    if(ID>=0&&ID<ThamesPlan::Count)return StandingPlace(ID);
    const int J=ID-ThamesPlan::Count;
    return Life.Shops.IsValidIndex(J)?Life.Shops[J].Threshold.GetLocation():Feet;
}
FString AThamesWalker::PlaceTitle(int32 ID) const
{
    if(const auto* Extra=GuideEntry(ID))return Extra->Title;
    if(ID>=0&&ID<ThamesPlan::Count)return ThamesPlan::Stops[ID].Title;
    const int J=ID-ThamesPlan::Count;
    if(!Life.Shops.IsValidIndex(J))return FString();
    if(J==12)return TEXT("女王步道纪念品铺");
    if(J==13)return TEXT("女王步道冰淇淋亭");
    if(J==19)return TEXT("Derby Gate 门厅");
    if(J==5)return TEXT("News · 车站报刊亭");
    return Life.Shops[J].Name;
}
int32 AThamesWalker::KindOfPlace(int32 ID)const
{
    int I=ID-ThamesPlan::Count;
    if(const auto* Extra=GuideEntry(ID))return Extra->Type;
    if(I<0||I==19)return 1;
    if(I==0||I==5||I==9||I==12||I==18)return 3;
    if(I==1||I==2||I==3||I==4||I==8||I==13||I==14||I==15)return 4;
    return 2;
}
void AThamesWalker::IndexPlaces()
{
    UI.Search.Reset();UI.Row=UI.Start=0;
    const FString Q=ThamesJournal::Fold(UI.Query);
    TArray<int32> DirectMatches;
    if(UI.Category==5)UI.Search=UI.Stars;
    else if(UI.Category==6)UI.Search=UI.History;
    else for(int I=0;I<PlaceCount();I++)
    {
        if(!ValidPlace(I))continue;
        if(Q.IsEmpty()&&((I>=ThamesLocalGuide::GalleryCount)!=bWestPage))continue;
        if(UI.Category&&UI.Category!=KindOfPlace(I))continue;
        if(!Q.IsEmpty())
        {
            int J=I-ThamesPlan::Count;
            FString Keywords=PlaceTitle(I);
            if(const auto* Extra=GuideEntry(I))
            {
                Keywords+=FString(Extra->English)+Extra->Aliases+Extra->Address+Extra->Category;
                // Prefer the campus abbreviation over incidental matches in words like Victoria.
                if(Kensington&&I>=ThamesLocalGuide::GalleryCount&&
                   (ThamesJournal::Fold(Extra->English).StartsWith(Q)||
                    ThamesJournal::Fold(Extra->Title).StartsWith(Q)||
                    ThamesJournal::Fold(Extra->Aliases).StartsWith(Q)))
                    DirectMatches.Add(I);
            }
            else if(J>=0)
            {
                const auto& R=Life.Shops[J];
                Keywords+=R.Name+R.Area+R.Address+R.Description+R.Category;
                if(J==1||J==8)Keywords+=TEXT("Pret a Manger");
                if(J==0)Keywords+=TEXT("乐购便利店");
                if(J==9)Keywords+=TEXT("福伊尔书店");
                if(J==13)Keywords+=TEXT("ice cream gelato 冰激凌 甜点");
                if(J==16)Keywords+=TEXT("红狮酒吧");
            }
            else
            {
                Keywords+=ThamesPlan::Stops[I].English;
                if(I==2)Keywords+=TEXT("摩天轮 观景舱");
                if(I==5)Keywords+=TEXT("Big Ben Westminster Palace 议会大厦 伊丽莎白塔");
                if(I==6)Keywords+=TEXT("西敏寺");
                if(I==11)Keywords+=TEXT("泰伯恩码头 维多利亚堤岸 阶梯观景台 河滨公园 Victoria Embankment");
            }
            if(!ThamesJournal::Fold(Keywords).Contains(Q))continue;
        }
        UI.Search.Add(I);
    }
    if(UI.Category<5)
    {
        UI.Search.StableSort([this,&DirectMatches](int A,int B)
        {
            if(DirectMatches.Contains(A)!=DirectMatches.Contains(B))return DirectMatches.Contains(A);
            return FVector::DistSquared2D(Feet,Where(A))<FVector::DistSquared2D(Feet,Where(B));
        });
    }
    // A text search can include a neighbourhood outside the current view.
    // Keep the results to the right of the list, without moving the player.
    if(!Q.IsEmpty()&&!UI.Search.IsEmpty()&&UI.Size.X>620.)
    {
        FBox2D Results(ForceInit);
        // Search and bookmarks span both sheets. Fit only the leading result's sheet.
        SetPlanRegion(UI.Search[0]>=ThamesLocalGuide::GalleryCount);
        for(int32 I:UI.Search)if((I>=ThamesLocalGuide::GalleryCount)==bWestPage)
            Results+=ThamesPlan::Screen(Where(I),bWestPage);
        const FVector2D Ext=Results.GetSize()+FVector2D(45.,45.);
        const double K=FMath::Min((UI.Size.X-688.)/Ext.X,(UI.Size.Y-219.)/Ext.Y);
        UI.Zoom=FMath::Clamp(K/UI.Scale,1.,UI.Search.Num()==1?6.2:4.8);
        UI.Centre=Results.GetCenter()-FVector2D(228.,8.)/(UI.Zoom*UI.Scale);
        UI.Bounds();
    }
}
void AThamesWalker::FocusPlace(int32 ID,bool Zoom)
{
    using namespace ThamesPlan;
    if(!ValidPlace(ID))return;
    UI.Selected=ID;UI.bCollapsed=false;
    const int32 Pos=UI.Search.Find(ID);if(Pos>=0)UI.Row=Pos;
    UI.Start=FMath::Max(0,FMath::Min(UI.Row,UI.Search.Num()-7));
    const bool West=ID>=ThamesLocalGuide::GalleryCount;
    if(West!=bWestPage)SetPlanRegion(West);
    if(West||ID<Count)Spot=ID;
    if(Zoom)
    {
        UI.Zoom=ID>=44?12.45:ID>=Count?8.2:2.65;
        UI.Centre=ThamesPlan::Screen(Where(ID),bWestPage)-FVector2D(174./(UI.Zoom*UI.Scale),0.);
        UI.Bounds();
    }
    UI.History.Remove(ID);UI.History.Insert(ID,0);
    if(UI.History.Num()>12)UI.History.SetNum(12);
    StoreJournal();
}
void AThamesWalker::GoToLocation(APlayerController* PC,int32 ID)
{
    using namespace ThamesPlan;
    if(!ValidPlace(ID))return;
    UI.bFromSetup=false;ShowPlan(PC,false);
    if(UI.bTitle)Welcome(PC,false);
    if(Riding())Leave(true);
    StopJump();
    bCamera=bFlying=bTour=bStop=false;Speed=FVector::ZeroVector;
    if(ID<Count){Visit(ID);return;}
    if(const auto* Extra=GuideEntry(ID))
    {
        // These two stop positions include the interaction clearance for E.
        if(ID==32||ID==41){VisitStop(ID==41);return;}
        Look=FRotator(Extra->Pitch,Extra->Yaw,0.);
        LensShift=FVector2D::ZeroVector;Fov=GoalFov=77.f;
        Preload(Extra->Feet(),true);
        IntroTime=0;Notify(PlaceTitle(ID),3.6f);return;
    }
    const auto& Shop=Life.Shops[ID-Count];
    const auto& At=Shop.Threshold;
    Look=FRotator(-4.75,At.Rotator().Yaw,0.);
    LensShift=FVector2D::ZeroVector;Fov=GoalFov=77.f;
    const FVector WhereTo=At.TransformPositionNoScale(FVector(-213.,0.,Shop.Street+1.));
    Preload(WhereTo,true);
    IntroTime=0;Notify(PlaceTitle(ID),3.6f);
}

void AThamesWalker::OpenQuery(APlayerController* PC)
{
    if(!PC||!bAtlas)return;
    UI.bCollapsed=false;UI.Category=0;UI.Selected=INDEX_NONE;IndexPlaces();
    if(QueryBox.IsValid()||bBatch)return;
    UGameViewportClient* VC=GetWorld()->GetGameViewport();
    if(!VC)return;
    // Viewport overlays already include the project DPI curve. Size from the actual parent geometry.
    // A real Slate edit control is used for Windows IME composition and Unicode paste.
    TWeakObjectPtr<AThamesWalker> Weak(this);
    UI.bTyping=true;
    QuerySlot=SNew(SDPIScaler).Visibility(EVisibility::SelfHitTestInvisible)
    .DPIScale_Lambda([Weak]()
    {
        if(Weak.IsValid()&&Weak->QuerySlot.IsValid())
        {
            FVector2D Size=Weak->QuerySlot->GetCachedGeometry().GetLocalSize();
            if(Size.X>32&&Size.Y>32)return static_cast<float>(FMath::Min(Size.X/1600.,Size.Y/1000.));
        }
        return 1.f;
    })
    [
    SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
    +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(126,19,0,0)
    [
        SNew(SBox).WidthOverride(288).HeightOverride(47).VAlign(VAlign_Center)
        [
            SAssignNew(QueryBox,SEditableText)
            .Text(FText::FromString(UI.Query))
            .HintText(FText::FromString(TEXT("搜索地点或商店")))
            .Font(FCoreStyle::GetDefaultFontStyle("Regular",13))
            .ColorAndOpacity(FLinearColor(.018f,.028f,.045f,1.f))
            .SelectAllTextWhenFocused(true)
            .OnTextChanged_Lambda([Weak](const FText& Value)
            {
                if(!Weak.IsValid()||!Weak->UI.bTyping)return;
                Weak->UI.Query=Value.ToString().Left(80);Weak->UI.Selected=INDEX_NONE;
                Weak->IndexPlaces();
            })
            .OnTextCommitted_Lambda([Weak](const FText&,ETextCommit::Type Cause)
            {
                if(!Weak.IsValid()||!Weak->UI.bTyping)return;
                if(Cause==ETextCommit::OnEnter)Weak->UI.Deferred=ThamesUI::Select;
            })
        ]
    ] ];
    VC->AddViewportWidgetContent(QuerySlot.ToSharedRef(),132);
    FSlateApplication::Get().SetKeyboardFocus(QueryBox,EFocusCause::SetDirectly);
}
void AThamesWalker::CloseQuery(APlayerController* PC)
{
    UI.bTyping=false;
    if(!QuerySlot.IsValid())return;
    if(auto* W=GetWorld())if(auto* VC=W->GetGameViewport())VC->RemoveViewportWidgetContent(QuerySlot.ToSharedRef());
    QueryBox.Reset();QuerySlot.Reset();
    if(PC&&bAtlas&&FSlateApplication::IsInitialized())FSlateApplication::Get().SetAllUserFocusToGameViewport();
}

void AThamesWalker::GuideAction(APlayerController* PC,int32 Code)
{
    using namespace ThamesUI;
    auto& V=UI;
    if(!bAtlas||!Code)return;
    if(Code!=ThamesUI::Find)CloseQuery(PC);
    if(Code==WestPage&&Kensington)
    {
        V.Begin();V.bPointerDown=V.bDrag=V.bPanned=false;
        SetPlanRegion(!bWestPage);
        V.Deferred=0;V.bCollapsed=true;V.Selected=INDEX_NONE;
        V.Query.Reset();V.Category=0;V.Zoom=1.04;V.Centre=FVector2D(450.,405.);
        V.Bounds();IndexPlaces();return;
    }
    V.bDrag=V.bPanned=false;
    if(Code>=Pin&&Code<Pin+PlaceCount())
    {
        FocusPlace(Code-Pin,true);return;
    }
    if(Code>=List&&Code<List+PlaceCount())
    {
        FocusPlace(Code-List,true);return;
    }
    auto Results=[this](int K)
    {
        UI.Query.Reset();UI.Selected=INDEX_NONE;UI.Category=K;UI.bCollapsed=false;
        UI.Zoom=1.11;UI.Centre=FVector2D(363.,405.);UI.Bounds();IndexPlaces();
    };
    if(Code>=ThamesUI::Category&&Code<=ThamesUI::Category+6){Results(Code-ThamesUI::Category);return;}
    switch(Code)
    {
        case MapExit:ShowPlan(PC,false);break;
        case ThamesUI::Find:OpenQuery(PC);break;
        case Clear:Results(0);break;
        case All:case ResetMap:
            V.Zoom=1.04;V.Centre=FVector2D(450.,405.);V.Bounds();break;
        case ZoomIn:V.ZoomTo(V.Zoom*1.45,V.Size*.5);break;
        case ZoomOut:V.ZoomTo(V.Zoom/1.45,V.Size*.5);break;
        case Locate:
            if(bWestPage!=(Kensington&&FThamesKensington::West(Feet)))
            {
                SetPlanRegion(!bWestPage);
                V.Selected=INDEX_NONE;V.Query.Reset();V.Category=0;IndexPlaces();
            }
            V.Zoom=4.45;V.Centre=ThamesPlan::Screen(Feet,bWestPage);V.Bounds();V.bCollapsed=true;break;
        case Go:GoToLocation(PC,V.Selected);break;
        case ThamesUI::Select:
            if(!V.Search.IsEmpty())FocusPlace(V.Search[0],true);break;
        case ThamesUI::Return:
            V.Selected=INDEX_NONE;V.bCollapsed=false;break;
        case Collapse:V.bCollapsed=true;break;
        case Expand:V.bCollapsed=!V.bCollapsed;break;
        case Saved:Results(5);break;
        case Recent:Results(6);break;
        case Save:
            if(V.Selected>=0)
            {
                if(!V.Stars.Remove(V.Selected))V.Stars.AddUnique(V.Selected);
                StoreJournal();
                if(V.Category==5)IndexPlaces();
            }
            break;
        case BaseMap:V.bNight=!V.bNight;break;
        case PrevList:V.Start=FMath::Max(0,V.Start-7);break;
        case NextList:V.Start=FMath::Clamp(V.Start+7,0,FMath::Max(0,V.Search.Num()-7));break;
        case OpenMap:
        case OpenWeb:
        {
            const int32 J=V.Selected-ThamesPlan::Count;
            FString Address;
            if(Life.Shops.IsValidIndex(J))
            {
                const auto& Entry=Life.Shops[J];
                Address=Code==OpenMap?Entry.MapURL:Entry.Website;
            }
            else if(const auto* Extra=GuideEntry(V.Selected))
            {
                Address=Code==OpenMap?FString(TEXT("https://www.google.com/maps/search/?api=1&query="))+Extra->Query+TEXT("%20London%20UK"):FString(Extra->Site);
            }
            else if(Code==OpenMap&&V.Selected>=0&&V.Selected<ThamesPlan::Count)
            {
                static const TCHAR* Terms[]={TEXT("Golden%20Jubilee%20Bridges"),TEXT("Royal%20Festival%20Hall"),TEXT("London%20Eye"),TEXT("County%20Hall"),
                    TEXT("Westminster%20Bridge"),TEXT("Elizabeth%20Tower"),TEXT("Westminster%20Abbey"),TEXT("Parliament%20Street%20London%20SW1"),
                    TEXT("King%20Charles%20Street"),TEXT("Horse%20Guards%20Parade"),TEXT("Tattershall%20Castle"),TEXT("Tyburn%20Quay%20Victoria%20Embankment")};
                Address=FString(TEXT("https://www.google.com/maps/search/?api=1&query="))+Terms[V.Selected]+TEXT("%20London%20UK");
            }
            const bool Valid=ThamesJournal::External(Address);
            UE_LOG(LogTemp,Display,TEXT("THAMES_LINK place=%d action=%d verified=%d test=%d"),V.Selected,Code,int(Valid),int(bBatch));
            if(!bBatch&&Valid)
            {
                FString Issue;
                FPlatformProcess::LaunchURL(*Address,nullptr,&Issue);
                if(!Issue.IsEmpty())UE_LOG(LogTemp,Warning,TEXT("THAMES_LINK browser could not start"));
            }
            break;
        }
        default:break;
    }
}

void AThamesWalker::MapKeys(APlayerController* PC)
{
    using namespace ThamesUI;
    SampleInterface(PC);auto& V=UI;
    auto Press=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    const int32 Deferred=V.Deferred;V.Deferred=0;
    if(Deferred){GuideAction(PC,Deferred);return;}
    if(Press(EKeys::Escape)||Press(EKeys::RightMouseButton))
    {
        if(V.bTyping)CloseQuery(PC);
        else ShowPlan(PC,false);
        return;
    }
    if(!V.bTyping)
    {
        if(Press(EKeys::M)){ShowPlan(PC,false);return;}
        if(Press(EKeys::Slash)){OpenQuery(PC);return;}
        const bool Next=Press(EKeys::Down)||Press(EKeys::S);
        const bool Prev=Press(EKeys::Up)||Press(EKeys::W);
        if(Next||Prev)
        {
            if(V.bCollapsed||bPanelTest)
            {
                const int32 First=bWestPage?ThamesLocalGuide::GalleryCount:0;
                const int32 Num=bWestPage?PlaceCount()-First:ThamesPlan::Count;
                Spot=First+(Spot-First+(Next?1:-1)+Num)%Num;
                FocusPlace(Spot,true);
            }
            else if(V.Search.Num())
            {
                int32 Pos=(V.Row+(Next?1:-1)+V.Search.Num())%V.Search.Num();
                FocusPlace(V.Search[Pos],true);
            }
            return;
        }
        if(Press(EKeys::Enter))
        {
            if(V.Selected>=0)GuideAction(PC,Go);
            else if(V.bCollapsed)FocusPlace(Spot,true);
            else if(V.Search.Num())FocusPlace(V.Search[FMath::Clamp(V.Start,0,V.Search.Num()-1)],true);
            return;
        }
        if(Press(EKeys::Equals)||Press(EKeys::Add))GuideAction(PC,ZoomIn);
        if(Press(EKeys::Hyphen)||Press(EKeys::Subtract))GuideAction(PC,ZoomOut);
    }
    if(!V.bCursor)return;
    const auto P=V.Pointer;
    bool IsList=!V.bCollapsed&&P.X<521&&P.Y<820&&P.Y>78&&V.Selected<0;
    const int Direction=Press(EKeys::MouseScrollUp)?1:Press(EKeys::MouseScrollDown)?-1:0;
    if(Direction)
    {
        if(IsList)V.Start=FMath::Clamp(V.Start-Direction,0,FMath::Max(0,V.Search.Num()-7));
        else V.ZoomTo(V.Zoom*(Direction==1?1.338:1./1.338),P);
    }
    if(Press(EKeys::LeftMouseButton))
    {
        V.StartDrag=P;V.Anchor=V.Centre;V.bPointerDown=true;
        V.MouseDown=V.Hover;V.bDrag=V.MouseDown==0||V.MouseDown>=Pin;
        V.bPanned=false;
        if(V.bTyping&&V.MouseDown!=ThamesUI::Find)CloseQuery(PC);
    }
    if(V.bPointerDown&&PC->IsInputKeyDown(EKeys::LeftMouseButton)&&V.bDrag)
    {
        const FVector2D Motion=P-V.StartDrag;
        if(Motion.Size()>4)V.bPanned=true;
        if(V.bPanned){V.Centre=V.Anchor-Motion/(V.Scale*V.Zoom);V.Bounds();}
    }
    if(V.bPointerDown&&(PC->WasInputKeyJustReleased(EKeys::LeftMouseButton)||!PC->IsInputKeyDown(EKeys::LeftMouseButton)))
    {
        V.bPointerDown=false;
        if(!V.bPanned&&V.MouseDown==V.Hover)
        {
            if(V.Hover)GuideAction(PC,V.Hover);
            else V.bCollapsed=true;
        }
        V.bDrag=false;
    }
}
