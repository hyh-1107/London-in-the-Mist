#pragma once
#include "CoreMinimal.h"
#include "ThamesCourier100.h"
#include "ThamesPocketGames104.h"
#include "ThamesRadio107.h"

namespace ThamesPocket
{
enum class EApp:uint8 {Dial,Finder,Album,Train,Places,Story,Post,Full,Scan,Archive,Print,Pairs,Tiles,Music};
inline bool IsLens(EApp A){return A==EApp::Finder||A==EApp::Scan;}
inline bool Game(EApp A){return A==EApp::Post||A==EApp::Pairs||A==EApp::Tiles;}
// Keep the original shortcuts 1..6. Home selection travels in visual order.
inline constexpr int Desk104[]={3,2,4,9,10,11,5,7,8,0,6,1};
inline constexpr EApp Page104[]={EApp::Finder,EApp::Album,EApp::Train,EApp::Places,EApp::Story,EApp::Post,EApp::Scan,EApp::Pairs,EApp::Tiles,EApp::Archive,EApp::Places,EApp::Places};
inline constexpr int Author104=3141,Collect104=3142,Link104=3143,Pair104=3760,
    Arrow104=3780,Archive104=3790,Accept104=3791;
struct FView104
{
    int Guide=INDEX_NONE;
    double Distance=0.;
    FVector2D Screen=FVector2D::ZeroVector;
    bool Inside=false;
};
struct FLocal104
{
    FTilePlay104 Tiles;
    FPairs104 Pairs;
    FView104 Aim;
    TArray<int32> Seen,Order;
    TMap<FString,int32> Exif;
    int Selected=-1,Loaded=-1,Serial=0,SavedScene=-1,ReturnTo=-1;
    int Delay=0;
    double Auto=0.,Count=0.,LastAim=0.,DelayUntil=0.;
    float ShotFov=74.f;
    FRotator Pose=FRotator::ZeroRotator;
    bool Stamps=false,Lines=false,Credits=false,Reading=false,ArtBusy=false,ArtFailed=false,Failed=false;
    uint32 Shuffle=42u;
};
inline constexpr int Back=3100,Stow=3101,Select=3102,Next=3103,Prev=3104,Pin=3105,
    Map=3106,Go=3107,Reroll=3108,Hint=3109,Send=3110,Options=3111,Resume=3112,
    Shoot=3113,Gallery=3114,Branch=3115,Stand=3116,Home=3118,
    Music107=3120,Random107=3121,Record107=3130,Apps=3150,Rows=3200;
struct FCard
{
    FString ZH,EN,Story,Print;
    FVector P=FVector::ZeroVector;
    bool Ready=false;
};
struct FHandset
{
    bool Dirty=false,StarOnly=false,SeenArrival=false,Traveling=false,Help=false,Visible=false,Loaded=false,OnTrip=false,Deck=false,Suspend=false,Dragging=false,FromLens=false,
        Orbit=false,Decode=false,Listing=false,Rescan=false,Pending=false,Preview=false;
    EApp App=EApp::Dial;
    ThamesRadio107::FPocket Music;
    int32 HomeAt=0,Place=0,Item=0,Site=0,To=0,RailGoal=-1,Gate=-1,PhotoStamp=-1;
    int32 Serial=0;
    FVector2D DragAt=FVector2D::ZeroVector;
    FRotator StreetView=FRotator::ZeroRotator;
    FString Caption,PendingTag,InGallery,SeenFile;
    TArray<int32> Stops;
    TArray<FString> Reel;
    TArray<FCard> Cards;
    TMap<FString,FString> Notes;
    ThamesPost100::FRun Run;
    FLocal104 Local;
    FRotator Facing=FRotator::ZeroRotator;
    double IdleSave=0.,Zoom=76.,Message=0.,Motion=0.,Finger=0.,Time=0.,Change=0.,Pulse=0.;
    bool Lens()const{return Visible&&IsLens(App);}
    bool OnPage()const{return Visible&&!IsLens(App);}
    void Tell(FString Text,double Seconds=2.0){Caption=MoveTemp(Text);Message=Seconds;}
};
inline int StopID(int Hub,int Index){return Hub==0?Index:4-Index;}
inline const TCHAR* StopName(int Id)
{
    const TCHAR* const Labels[]={TEXT("沃克斯豪尔"),TEXT("皮姆利科"),TEXT("维多利亚"),TEXT("圣詹姆斯公园"),TEXT("威斯敏斯特")};
    return Id>=0&&Id<5?Labels[Id]:TEXT("站台");
}
inline const TCHAR* StopEN(int Id)
{
    const TCHAR* const Labels[]={TEXT("Vauxhall"),TEXT("Pimlico"),TEXT("Victoria"),TEXT("St James’s Park"),TEXT("Westminster")};
    return Id>=0&&Id<5?Labels[Id]:TEXT("Platform");
}
}
