#pragma once
#include "CoreMinimal.h"

// Design pixels at a 1600 x 1000 viewport. Hit rectangles and displayed
// geometry use the same coordinates, including arbitrary aspect ratios.
namespace ThamesUI
{
    enum Action : int32
    {
        None=0,Play=1,City,Guided,Configure,Exit,Resume,Controls,Home,ToggleMini,Photo,Cancel,Confirm,
        MapExit=24,Find,Clear,ZoomIn,ZoomOut,Locate,All,Go,OpenWeb,OpenMap,Return,Collapse,Expand,
        Saved,Save,Recent,PrevList,NextList,BaseMap,ResetMap,WestPage,
        Setup=60,Music=72,Slower,Faster,Camera,Stop,Legends,Stats,Vista,
        MenuSky=80,Category=100,List=200,Pin=300,Select=400
    };
    struct FZone
    {
        FBox2D Box;
        int32 Action=0;
    };
    struct FPage
    {
        bool bTitle=false,bConfirm=false,bKeys=false,bMini=true,bCursor=false;
        bool bFromSetup=false,bCollapsed=true,bTyping=false,bDrag=false,bPanned=false,bNight=false,bPointerDown=false;
        int32 Focus=Play,Hover=0,MouseDown=0,Selected=INDEX_NONE,Category=0,Start=0,Row=0;
        int32 Deferred=0;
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
        void Bounds()
        {
            const FVector2D Extent(1440,900),Origin(-270,-45);
            Zoom=FMath::Clamp(Zoom,1.,17.);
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
            Zoom=FMath::Clamp(Value,1.,17.);
            Centre+=Ref-Grid(Pin);Bounds();
        }
    };
}
