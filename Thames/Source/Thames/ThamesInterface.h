#pragma once
#include "CoreMinimal.h"

// Design pixels at a 1600 x 1000 viewport. Hit rectangles and displayed
// geometry use the same coordinates, including arbitrary aspect ratios.
namespace ThamesUI
{
    enum Action : int32
    {
        None=0,Play=1,City,Guided,Configure,Exit,Resume,Controls,Home,ToggleMini,Photo,Cancel,Confirm,
        WeatherTab100=13,GraphicsTab100,StreetTab100,Motion100,MenuBack100,View100,Skip100,PauseEnv100,DetailTab105,MapExit=24,Find,Clear,ZoomIn,ZoomOut,Locate,All,Go,OpenWeb,OpenMap,Return,Collapse,Expand,
        Saved,Save,Recent,PrevList,NextList,BaseMap,ResetMap,
        Setup=60,Music=72,Slower,Faster,Camera,Stop,Legends,Stats,Vista,
        MenuSky=80,DiscDown107=88,DiscUp107=89,NarrowLens=91,WidenLens,Street95=93,Quieter105=97,Louder105,Category=100,List=200,Pin=800,Select=1400
    };
    static_assert(Pin-List>=512 && Select-Pin>=512, "Atlas hits require separate list and pin ranges");
    enum PaperAction100 : int32 {
        ClosePage=2110,ConfirmPage,RestartRide,RetryGate,LeaveRide,SwitchStyle,SwitchAssist,SwitchFormat,RoadPaint102,
        GuidePage,GoPage,EnlargePage,PageNext,PageLast,
        CourseAt=2140,GiftAt=2160,SheetAt=2200,DayAt=2230,
        WorkshopAt=2250,LineAt=2260,SwatchAt=2270,TurnAt=2290,ZoomAt=2295,Reset102=2300,Focus102,Spin102,
        Undo105=2400,Quick105=2410,Layer105=2420
    };
    struct FZone
    {
        FBox2D Box;
        int32 Action=0;
    };
    struct FPage
    {
        // Owned by AThamesWalker, retained across modal pages.
        TWeakObjectPtr<UTexture2D> Velo102;
        bool bReach=false,bFitReach=false;
        bool bTitle=false,bConfirm=false,bKeys=false,bMini=true,bCursor=false;
        bool bFromSetup=false,bCollapsed=true,bTyping=false,bDrag=false,bPanned=false,bNight=false,bPointerDown=false;
        int32 Focus=Play,Hover=0,MouseDown=0,Selected=INDEX_NONE,Category=0,Start=0,Row=0;
        int32 Deferred=0;
        bool bPage100=false,bReduced100=false,Leave100=true,bPlace100=false;
        int32 Phase100=0,PauseChoice100=Resume,Row100=MenuSky,Confirm100=Cancel;
        double Enter100=-4,Menu100=0,Prev100=0,Travel100=1.,Restart100=0.,MapFade100=0.,MapZoom100=0.,LastClock100=0.;
        double Idle100=0.,Banner100=-4.,CloseMap100=0.,PhotoMessage100=0.;
        int32 Slide100=0;
        void Fade100(bool Showing){
            const double Now=Time;
            const double Span=FMath::Clamp((Now-Enter100)/.205,0.,1.);
            Menu100=FMath::Lerp(Prev100,Leave100?0.:1.,Span);
            Prev100=Menu100;Enter100=Now;Leave100=!Showing;
        }
        void Tick100(double DT,bool Idle){
            LastClock100=DT;Idle100=Idle?FMath::Min(8.,Idle100+DT):0.;
            Menu100=FMath::Lerp(Prev100,Leave100?0.:1.,bReduced100?1.:FMath::Clamp((Time-Enter100)/.205,0.,1.));
            MapFade100=FMath::Max(0.,MapFade100-DT);
            CloseMap100=FMath::Max(0.,CloseMap100-DT);
            PhotoMessage100=FMath::Max(0.,PhotoMessage100-DT);
        }
        float Time=0,Entered=0,Scale=1.f;
        double Zoom=1.;
        FString Query;
        FVector2D Pointer{-9999,-9999},StartDrag{0,0},Anchor{0,0},Centre{450,405},Size{1600,1000};
        TArray<int32> Stars,History,Search;
        TArray<FZone> Hot;
        float Seconds()const{return Time-Entered;}
        void Begin(){Hot.Reset();Hover=0;Entered=Time;}
        void Add(int32 Action,double X,double Y,double W,double H)
        {
            if(Action)Hot.Add({FBox2D(FVector2D(X,Y),FVector2D(X+W,Y+H)),Action});
        }
        int32 At(FVector2D P)const
        {
            for(int32 I=Hot.Num()-1;I>=0;--I)if(Hot[I].Box.IsInsideOrOn(P))return Hot[I].Action;
            return None;
        }
        double MinZoom()const
        {
            if(!bReach)return 1.;
            return FMath::Max(.01,FMath::Min((Size.X-172.)/(6155.181*.75),(Size.Y-161.)/(5040.851*.75))/Scale);
        }
        void Overview()
        {
            bFitReach=bReach;
            if(!bReach){Zoom=1.04;Centre=FVector2D(450.,405.);}
            Bounds();
        }
        void Bounds()
        {
            const FVector2D Extent=bReach?FVector2D(7680,4992):FVector2D(1440,900);
            const FVector2D Origin=bReach?FVector2D(-2739,-1777.5):FVector2D(-270,-45);
            if(bFitReach&&bReach)
            {
                Zoom=MinZoom();
                Centre=FVector2D(1085.882625,659.551125)-FVector2D(36,17)/(Scale*Zoom);
            }
            Zoom=FMath::Clamp(Zoom,MinZoom(),17.);
            const FVector2D Half=Size/(Zoom*Scale*2.);
            // Keep a margin at the edge; the paper map and surrounding area remain reachable.
            for(int32 I=0;I<2;++I)
                Centre[I]=2*Half[I]>=Extent[I]?Origin[I]+Extent[I]*.5:FMath::Clamp(Centre[I],Origin[I]+Half[I],Origin[I]+Extent[I]-Half[I]);
        }
        FVector2D Point(const FVector2D& P)const{return Size*.5+(P-Centre)*(Scale*Zoom);}
        FVector2D Grid(const FVector2D& P)const{return Centre+(P-Size*.5)/(Scale*Zoom);}
        void ZoomTo(double Value,FVector2D Pin)
        {
            const auto Ref=Grid(Pin);
            bFitReach=false;
            Zoom=FMath::Clamp(Value,MinZoom(),17.);
            Centre+=Ref-Grid(Pin);Bounds();
        }
    };
}
