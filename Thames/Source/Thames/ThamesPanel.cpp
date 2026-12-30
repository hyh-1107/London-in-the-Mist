#include "ThamesWalker.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

void AThamesWalker::HelpScreen(APlayerController* PC,bool bShow)
{
    if(bShow!=bHelp)UI.Fade100(bShow);
    bHelp=bShow;HoverAction=-1;IntroTime=0;
    if(bShow){UI.bPage100=false;UI.PauseChoice100=ThamesUI::Resume;UI.Slide100=0;UI.Banner100=UI.Time;UI.Travel100=0.;}
    UI.bKeys=false;UI.bConfirm=false;UI.Begin();
    if(bShow){Speed=FVector::ZeroVector;LensDial=-1;Dial.Reset();}
    PointerMode(PC,bShow||UI.bTitle);
}

FKey AThamesWalker::HelpPointer(APlayerController* PC)
{
    HoverAction=-1;FKey None;
    if(!bHelp||!PC||bBatch)return None;
    if(PC->WasInputKeyJustPressed(EKeys::RightMouseButton))return EKeys::Escape;
    int32 W,H;PC->GetViewportSize(W,H);
    float PX,PY;
    const float S=FMath::Min(W/1650.f,H/985.f);
    if(S<=.01f||!PC->GetMousePosition(PX,PY))return None;
    const float X=(PX-W*.5f)/S+555.f;
    const float Y=(PY-H*.5f)/S+383.f;
    return PanelHit(X,Y,PC->WasInputKeyJustPressed(EKeys::LeftMouseButton));
}
FKey AThamesWalker::PanelHit(float X,float Y,bool Click)
{
    HoverAction=-1;FKey None;
    FKey Hit;
    if(Y>=192&&Y<612)
    {
        int Row=FMath::FloorToInt((Y-192)/42.f);
        if(X>=566&&X<=1072)
        {
            static const FKey SettingsKeys[]={EKeys::F2,EKeys::F3,EKeys::F4,EKeys::F5,EKeys::F6,EKeys::F7,EKeys::F8,EKeys::F9,EKeys::F10};
            HoverAction=Row+10;
            if(Row<9)Hit=SettingsKeys[Row];else Hit=X<995?EKeys::Hyphen:EKeys::Equals;
        }
        if(X>=37&&X<=542)
        {
            static const FKey Actions[]={EKeys::Escape,FKey(),EKeys::Tab,EKeys::F,EKeys::G,EKeys::R,EKeys::C,EKeys::End,EKeys::One,EKeys::Four};
            Hit=Actions[Row];HoverAction=Row;
            if(Row==1)HoverAction=-1;
            if(Row==7&&X>339)Hit=EKeys::Home;
            if(Row>=8)
            {
                static const FKey Skies[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
                const int Choice=X<293?0:X<388?1:2;
                Hit=Skies[(Row-8)*3+Choice];
                HoverAction=30+(Row-8)*3+Choice;
            }
        }
    }
    if(Y>=649&&Y<=699)
    {
        if(X>=42&&X<=221){Hit=EKeys::Escape;HoverAction=20;}
        else if(X>=235&&X<=371){Hit=EKeys::M;HoverAction=21;}
        else if(X>=384&&X<=560){Hit=EKeys::H;HoverAction=22;}
        else if(X>=890&&X<=1069){Hit=EKeys::X;HoverAction=23;}
    }
    return Click?Hit:None;
}
