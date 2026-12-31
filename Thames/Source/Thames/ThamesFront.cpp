#include "ThamesPress100.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/KismetSystemLibrary.h"

void AThamesWalker::PointerMode(APlayerController* PC,bool bOpen)
{
    if(!PC||bBatch)return;
    PC->bShowMouseCursor=bOpen;
    PC->CurrentMouseCursor=EMouseCursor::Default;
    if(bOpen)
        PC->SetInputMode(FInputModeGameAndUI().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false));
    else PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
}

void AThamesWalker::Welcome(APlayerController* PC,bool Open)
{
    if(Open)
    {
        if(Riding())Leave(true);
        ParkCycle();bLandWhenReady=false;LeaveBench(true);StopJump();bFlying=bCamera=bStop=bTour=false;
        Speed=FVector::ZeroVector;
        LensDial=-1;LatchedSpeed=0;UI.Focus=ThamesUI::Play;
        if(!Options.BeforeTitle)
        {
            Options.BeforeTitle=Options.Weather;SetWeather(3);
            TeleportLens(Survey.bPilot?212:1,false);
        }
    }
    else if(Options.BeforeTitle)
    {
        const int W=Options.BeforeTitle;
        Options.BeforeTitle=0;SetWeather(W);
    }
    UI.Leave100=true;UI.Prev100=UI.Menu100=0.;UI.Enter100=-7.;
    UI.bPage100=false;UI.Slide100=0;UI.Travel100=0.;UI.Restart100=Open?0.:-1.;
    bHelp=false;bAtlas=false;UI.bTitle=Open;UI.bConfirm=false;UI.bKeys=false;UI.Begin();
    IntroTime=Open?0:4.6f;HintTime=0;
    PointerMode(PC,Open);
    if(PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    UE_LOG(LogTemp,Display,TEXT("THAMES_WELCOME title=%d"),int(Open));
}

void AThamesWalker::SampleInterface(APlayerController* PC)
{
    UI.Hover=0;
    if(!(Folio102.Open||bAtlas||bHelp||UI.bTitle||UI.bConfirm||Stay96.Paper100()||Pocket100.OnPage())||!PC)return;
    int32 W,H;PC->GetViewportSize(W,H);
    const float S=FMath::Max(.1f,FMath::Min(W/1600.f,H/1000.f));
    UI.Size=FVector2D(W/S,H/S);
    UI.Scale=FMath::Max(UI.Size.X/1440.,UI.Size.Y/900.);
    float A=0,B=0;
    UI.bCursor=!bBatch&&PC->GetMousePosition(A,B);
    if(!UI.bCursor)return;
    UI.Pointer=FVector2D(A/S,B/S);
    UI.Hover=UI.At(UI.Pointer);
    PC->CurrentMouseCursor=UI.Hover==ThamesUI::Find?EMouseCursor::TextEditBeam:
        UI.Hover?EMouseCursor::Hand:bAtlas?EMouseCursor::GrabHand:EMouseCursor::Default;
    if(FVector2D::Distance(UI.Pointer,LastMouse)>.68&&UI.Hover)
    {
        if(UI.bConfirm){if(UI.Hover==ThamesUI::Cancel||UI.Hover==ThamesUI::Confirm)UI.Confirm100=UI.Hover;}
        else if(!bAtlas){
            if(UI.bTitle&&!bHelp&&UI.Hover>=ThamesUI::Play&&UI.Hover<=ThamesUI::Exit)UI.Focus=UI.Hover;
            if(bHelp&&!UI.bPage100&&!UI.bKeys)UI.PauseChoice100=UI.Hover;
            if(bHelp&&UI.bPage100&&UI.Hover!=ThamesUI::DetailTab105&&(UI.Hover>ThamesUI::MenuBack100||UI.Hover==ThamesUI::ToggleMini||UI.Hover==ThamesUI::Motion100))UI.Row100=UI.Hover;
        }
    }
    LastMouse=UI.Pointer;
}

void AThamesWalker::Setting100(int Page)
{
    if(Page==2&&(!UI.bPage100||UI.Phase100!=2))Options.Remember105();
    UI.Phase100=FMath::Clamp(Page,0,3);UI.bKeys=false;UI.bPage100=true;
    UI.Row100=Page==0?int(ThamesUI::MenuSky)+Options.Weather-1:Page==1?int(ThamesUI::Setup):
        Page==2?int(ThamesUI::Quick105)+Options.Visual105().Tier:int(ThamesUI::Setup)+8;
    UI.Begin();
}
void AThamesWalker::Back100(APlayerController* PC)
{
    if(UI.bKeys){UI.bKeys=false;UI.Begin();return;}
    if(bHelp&&UI.bPage100&&!UI.bTitle){UI.bPage100=false;UI.Begin();return;}
    if(bHelp){HelpScreen(PC,false);return;}
    if(UI.bTitle){UI.Confirm100=ThamesUI::Cancel;UI.bConfirm=true;UI.Begin();}
}

FKey AThamesWalker::MenuInput(APlayerController* PC)
{
    using namespace ThamesUI;
    using ThamesPress100::PauseOrder;
    auto Key=[PC](const FKey& K){return PC->WasInputKeyJustPressed(K);};
    int32 Code=UI.Deferred;
    UI.Deferred=0;
    if(Key(EKeys::LeftMouseButton))Code=UI.Hover;
    const bool Back=Key(EKeys::Escape)||Key(EKeys::RightMouseButton);
    const bool Choose=Key(EKeys::Enter)||Key(EKeys::SpaceBar);
    const bool Prev=Key(EKeys::W)||Key(EKeys::Up)||Key(EKeys::MouseScrollUp);
    const bool Next=Key(EKeys::S)||Key(EKeys::Down)||Key(EKeys::MouseScrollDown);
    const int Shift=int(Next)-int(Prev);
    const int Step=int(Key(EKeys::Right)||Key(EKeys::D))-int(Key(EKeys::Left)||Key(EKeys::A));
    if(UI.bConfirm)
    {
        if(Step||Shift||Key(EKeys::Tab))UI.Confirm100=UI.Confirm100==Cancel?Confirm:Cancel;
        if(Choose)Code=UI.Confirm100;
        if(Back||Code==Cancel){UI.bConfirm=false;UI.Begin();}
        else if(Code==Confirm)
        {
            Options.Write();
            if(!bBatch)UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
        }
        return FKey();
    }
    if(Back||Key(EKeys::F1)||Code==MenuBack100){Back100(PC);return FKey();}
    if(Key(EKeys::M))Code=City;
    if(Key(EKeys::X))Code=ThamesUI::Exit;
    if(bHelp)
    {
        if(UI.bKeys)
        {
            if(Key(EKeys::Tab)||Choose){UI.bKeys=false;UI.Begin();return FKey();}
            if(Code!=City)return FKey();
        }
        else if(UI.bPage100)
        {
            if(Code==WeatherTab100||Code==GraphicsTab100||Code==DetailTab105||Code==StreetTab100){
                Setting100(Code==DetailTab105?2:Code==StreetTab100?3:Code-WeatherTab100);return FKey();
            }
            if(Key(EKeys::Tab)||(Step&&UI.Phase100!=2)){
                const int32 Direction=Key(EKeys::Tab)?
                    ((PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift))?-1:1):Step;
                Setting100((UI.Phase100+4+Direction)%4);return FKey();
            }
            if(UI.Phase100==2){
                using Kit=FThamesVisual105;
                auto Current=Options.Visual105();
                const int32 Limit=Layer105+8*int(Kit::N);
                const int32 Focus=UI.Row100;
                const int Row=Focus>=Layer105&&Focus<Limit?(Focus-Layer105)/8:-1;
                if(Shift){
                    const int R=(Row+1+Shift+Kit::N+1)%(Kit::N+1)-1;
                    UI.Row100=R<0?Quick105+Current.Tier:Layer105+8*R+Current[R];
                    return FKey();
                }
                if(Key(EKeys::BackSpace)||Code==Undo105||(Choose&&Focus==Undo105)){
                    Options.Restore105();UI.Row100=Quick105+Options.Visual105().Tier;
                    RefreshSettings(PC);return FKey();
                }
                if(Step||Choose){
                    const int32 Count=Row<0?4:Kit::Limit(Row)+1;
                    const int32 First=Row<0?int(Quick105):int(Layer105)+8*Row;
                    const int32 Now=Row<0?Current.Tier:Current[Row];
                    // Enter follows a pointed label. On the current value it steps once.
                    Code=Choose&&Focus>=First&&Focus<First+Count&&Focus!=First+Now?
                        Focus:First+(Now+Count+(Step?Step:1))%Count;
                }
                if((Code>=Quick105&&Code<Quick105+4)||(Code>=Layer105&&Code<Limit)){
                    const int Index=Code<Layer105?-1:(Code-Layer105)/8;
                    const int Selection=Index<0?Code-Quick105:(Code-Layer105)%8;
                    UI.Row100=Code;
                    if(Index<0?Current.Match()!=Selection:Current[Index]!=Selection){
                        Options.SetVisual105(Index,Selection);
                        RefreshSettings(PC);
                    }
                    return FKey();
                }
            }
            if(Shift){
                TArray<int32,TInlineAllocator<28>> Rows;
                for(const FZone& Z:UI.Hot)if((Z.Action>MenuBack100&&Z.Action!=DetailTab105)||Z.Action==Motion100||Z.Action==ToggleMini)Rows.AddUnique(Z.Action);
                if(Rows.Num())UI.Row100=Rows[(FMath::Max(0,Rows.Find(UI.Row100))+Shift+Rows.Num())%Rows.Num()];
            }
            if(Choose)Code=UI.Row100;
        }
        else
        {
            int Row=0,Num=int(UE_ARRAY_COUNT(PauseOrder));
            while(Row<Num&&UI.PauseChoice100!=PauseOrder[Row])++Row;
            if(Shift)UI.PauseChoice100=PauseOrder[(Row+Shift+Num)%Num];
            if(Choose)Code=UI.PauseChoice100;
            if(Key(EKeys::Tab))Code=Controls;
        }
        if(Code==PauseEnv100){UI.PauseChoice100=Code;Setting100(0);return FKey();}
        if(Code==Photo&&!UI.bTitle){TakePhoto96();return FKey();}
        if(Code==Motion100){Options.bStill100=!Options.bStill100;UI.bReduced100=Options.bStill100;Options.Write();return FKey();}
        static const FKey Switches[]={EKeys::F2,EKeys::F3,EKeys::F4,EKeys::F5,EKeys::F6,EKeys::F7,EKeys::F8,EKeys::F9,EKeys::F10,EKeys::L,EKeys::U};
        static const FKey Climate[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
        if(Code>=MenuSky&&Code<MenuSky+6)
        {
            UI.Row100=Code;Options.BeforeTitle=0;SetWeather(Code-MenuSky+1);return FKey();
        }
        for(int J=0;J<6;J++)if(Key(Climate[J])){if(UI.bPage100&&UI.Phase100==0)UI.Row100=MenuSky+J;Options.BeforeTitle=0;SetWeather(J+1);return FKey();}
        for(int J=0;J<int32(UE_ARRAY_COUNT(Switches));J++)if(Code==Setup+J||Key(Switches[J]))
        {
            if(J==5&&UI.bTitle)return FKey();
            return Switches[J];
        }
        if(Code>=ThamesUI::Street95&&Code<ThamesUI::Street95+4)
        {
            Options.Activity95^=1<<(Code-ThamesUI::Street95);
            Options.Write();
            return FKey();
        }
        if(Code==DiscDown107||Code==DiscUp107){
            Options.RadioVolume107=FMath::Clamp(Options.RadioVolume107+(Code==DiscUp107?10:-10),0,100);
            Options.Write();return FKey();
        }
        if(Code==Quieter105||Code==Louder105){
            Options.CycleVolume105=FMath::Clamp(Options.CycleVolume105+(Code==Louder105?10:-10),0,100);
            Options.Write();return FKey();
        }
        if(Code==ThamesUI::NarrowLens||Key(EKeys::Comma))return EKeys::Comma;
        if(Code==ThamesUI::WidenLens||Key(EKeys::Period))return EKeys::Period;
        if(Code==ThamesUI::Slower||Key(EKeys::Hyphen))return EKeys::Hyphen;
        if(Code==ThamesUI::Faster||Key(EKeys::Equals))return EKeys::Equals;
        if(Code==ToggleMini||Key(EKeys::I))return EKeys::I;
        if(Code==Legends||Key(EKeys::H))return EKeys::H;
        if(Code==ThamesUI::Camera||Key(EKeys::V)){Options.bThird=!Options.bThird;Options.Write();return FKey();}
        if(!UI.bTitle&&Key(EKeys::G))Code=Guided;
        if(!UI.bTitle&&Key(EKeys::F))Code=Vista;
    }
    else if(UI.bTitle)
    {
        if(Prev)UI.Focus=UI.Focus<=Play?int(ThamesUI::Exit):UI.Focus-1;
        if(Next)UI.Focus=UI.Focus>=ThamesUI::Exit?int(Play):UI.Focus+1;
        if(Choose)Code=UI.Focus;
    }
    if(UI.bTitle&&(Code==Play||Code==Guided)&&!Options.bClassic103&&!Options.Profile102.bPresent)
    {
        BeginFitting102(PC,true);
        Folio102.PendingCode=Code==Guided?-2:-1;
        return FKey();
    }
    if(Code==Play)Welcome(PC,false);
    else if(Code==City){ShowPlan(PC,true);}
    else if(Code==Guided)
    {
        if(UI.bTitle)Welcome(PC,false);
        if(bHelp)HelpScreen(PC,false);
        if(Riding())Leave(true);
        EnterTour(14,0.);
    }
    else if(Code==Configure){HelpScreen(PC,true);Setting100(0);}
    else if(Code==Resume)HelpScreen(PC,false);
    else if(Code==Controls){UI.PauseChoice100=Controls;UI.bKeys=true;UI.Begin();}
    else if(Code==ThamesUI::Home)Welcome(PC,true);
    else if(Code==Vista&&!UI.bTitle){HelpScreen(PC,false);return EKeys::F;}
    else if(Code==ThamesUI::Exit){UI.Confirm100=Cancel;UI.bConfirm=true;UI.Begin();}
    return FKey();
}
