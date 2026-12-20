#include "ThamesAtlas.h"
#include "ThamesWalker.h"
#include "ThamesKensington.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "InputCoreTypes.h"

FVector AThamesWalker::StandingPlace(int Selection) const
{
    const auto& D=ThamesPlan::Stops[Selection];
    return Survey.Routes[D.Path-1].Sample(D.Metres*100.).Feet;
}
void AThamesWalker::Visit(int Selection)
{
    if(Selection<0||Selection>=ThamesPlan::Count)return;
    const auto& D=ThamesPlan::Stops[Selection];
    Route=D.Path-1;RouteAt=D.Metres*100;
    bTour=bFlying=bCamera=bStop=false;
    LensShift=FVector2D::ZeroVector;
    Look=FRotator(D.Pitch,D.Yaw,0);Fov=GoalFov=79;
    Preload(StandingPlace(Selection),true);
    Notify(FString::Printf(TEXT("%s     /     %s"),D.Title,D.English),4.f);
}
void AThamesWalker::SetPlanRegion(bool West)
{
    bWestPage=West&&Kensington.IsValid();
    const int32 First=bWestPage?ThamesLocalGuide::GalleryCount:0;
    const int32 End=bWestPage?PlaceCount():ThamesPlan::Count;
    double Best=DBL_MAX;
    for(int32 ID=First;ID<End;++ID)
    {
        const double D=FVector::DistSquared2D(Feet,Where(ID));
        if(D<Best){Spot=ID;Best=D;}
    }
}
void AThamesWalker::ShowPlan(APlayerController* PC,bool bVisible)
{
    auto& V=UI;
    if(bVisible)
    {
        SetPlanRegion(FThamesKensington::West(Feet));
        V.bFromSetup=bHelp;bHelp=false;LensDial=-1;IntroTime=0;
        Speed=FVector::ZeroVector;
        PrepareAtlas(true);V.Begin();
        V.bCollapsed=true;V.bDrag=V.bPanned=V.bTyping=V.bPointerDown=false;
        V.Query.Reset();V.Selected=INDEX_NONE;V.Category=0;V.Start=V.Row=0;
        V.Zoom=V.bTitle?1.04:2.23;V.Centre=V.bTitle?FVector2D(450.,405.):ThamesPlan::Screen(Feet,bWestPage);V.Bounds();
        IndexPlaces();
    }
    else
    {
        CloseQuery(PC);V.Begin();bHelp=V.bFromSetup;V.bFromSetup=false;
    }
    bAtlas=bVisible;
    PointerMode(PC,bVisible||bHelp||V.bTitle);
}
