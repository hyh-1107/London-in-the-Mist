#include "ThamesWalker.h"
#include "ThamesMetro.h"
#include "ThamesJourney100.h"
#include "ThamesPress100.h"
#include "ThamesBikeDash99.h"
#include "ThamesStreetDial102.h"
#include "Engine/Texture2D.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetMathLibrary.h"
#include "UnrealClient.h"

void AThamesHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas||!PlayerOwner)return;
    AThamesWalker* P=Cast<AThamesWalker>(PlayerOwner->GetPawn());
    if(!P||P->bNoHud||P->bPendingShot)return;
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    const float S=FMath::Min(W/1650.f,H/985.f);
    if(S<=0)return;
    const float U=W/S,V=H/S;
    auto Box=[&](float X,float Y,float A,float B,FLinearColor C){DrawRect(C,X*S,Y*S,A*S,B*S);};
    if(!P->bContent||P->bWaiting)
    {
        FThamesInk D(*this,*Canvas,P->UI,P->InkMasks);
        DrawLaunch100(*P,D);return;
    }
    if(P->Folio102.Open){FThamesInk D(*this,*Canvas,P->UI,P->InkMasks);P->PaintFolio102(D);return;}
    if(P->FadeTime>0)Box(0,0,U,V,FLinearColor(.0085f,.0165f,.024f,FMath::Clamp(P->FadeTime/.43f,0.f,1.f)));
    if(P->Pocket100.Visible)
    {
        FThamesInk PhoneUI(*this,*Canvas,P->UI,P->InkMasks);
        P->PocketPaint100(PhoneUI);
        return;
    }
    if(P->bAtlas||P->bHelp||P->UI.bTitle||P->UI.bConfirm)
    {
        FThamesInk D(*this,*Canvas,P->UI,P->InkMasks);
        if(P->bAtlas)DrawLondon(*P,D,false);
        else if(P->bHelp)DrawSettings(*P,D);
        else if(P->UI.bTitle)DrawWelcome(*P,D);
        if(P->UI.bConfirm)DrawDialogue(*P,D);
        return;
    }
    if(P->UI.Leave100&&P->UI.Menu100>.004&&P->bLegends&&!P->Ride96.Active())
    {
        FThamesInk ExitPage(*this,*Canvas,P->UI,P->InkMasks);
        DrawSettings(*P,ExitPage);P->UI.Hot.Reset();
    }
    if(P->UI.CloseMap100>0.&&P->bLegends)
        Box(0,0,U,V,FLinearColor(.39f,.52f,.46f,.22f*float(P->UI.CloseMap100/.16)));
    if(P->Stay96.Open())
    {
        FThamesInk Paint(*this,*Canvas,P->UI,P->InkMasks);
        DrawStay96(*P,Paint);return;
    }
    if(P->Ride96.Holding106())
    {
        FThamesInk Paint(*this,*Canvas,P->UI,P->InkMasks);
        DrawCourse96(*P,Paint,false);return;
    }
    if(P->UI.bMini&&P->bLegends&&!P->bFlying&&P->LensDial<0&&P->HighStreet)
    {
        FThamesInk D(*this,*Canvas,P->UI,P->InkMasks);
        if(P->Cycling()&&P->Ride96.Active()&&P->Ride96.InMotion())
            ThamesMap102::Compass(D,P->Life,P->Ride96,P->Feet);
        else if(!P->Ride96.Active())DrawLondon(*P,D,true);
    }
    FThamesInk D(*this,*Canvas,P->UI,P->InkMasks);
    if(P->LensDial>=0)
    {
        namespace Ship=ThamesPress100;
        const double L=D.X*.5-323,G=D.Y-277,R=L+646.;
        const int Count=P->LensDial?P->Survey.Lenses.Num():P->Survey.Routes.Num();
        const int N=FCString::Atoi(*P->Dial)-1;
        const bool Valid=N>=0&&N<Count;
        const bool Empty=P->Dial.IsEmpty();
        D.Box(L,G,646,222,Ship::Deep,.965);
        D.Box(L,G,6,222,Ship::Gold);
        D.Print(P->LensDial?TEXT("摄影机位"):TEXT("沿河导览"),L+34,G+40,22,Ship::Parchment,0,true);
        D.Print(FString::Printf(TEXT("01    —    %02d"),Count),R-34,G+40,16.4,Ship::Cold,2,true);
        Ship::Thread(D,L+34,G+68,578,Ship::Line);
        Ship::Figures(D,Empty?FString(TEXT("···")):P->Dial,L+34,G+113,43,Valid||Empty?Ship::Gold:Ship::Coral);
        const FString Select=Valid?(P->LensDial?P->Survey.Lenses[N].Name:P->Survey.Routes[N].Name):Empty?FString(TEXT("输入编号查看地点")):FString(TEXT("找不到这个编号"));
        D.Print(Select,L+168,G+112,21,Valid?Ship::Parchment:Ship::Oat,0,false,false,440);
        D.Box(L+34,G+154,578,1,Ship::Line);
        Ship::Foot(D,L+34,G+188,TEXT("Enter"),TEXT("前往"));
        Ship::Foot(D,L+192,G+188,TEXT("Backspace"),TEXT("改写"));
        Ship::Foot(D,R-128,G+188,TEXT("Esc"),TEXT("返回"));
        return;
    }
    if(P->bStats)
    {
        namespace Ship=ThamesPress100;
        const auto& M=P->Meter;
        const double X=D.X-401,Y=P->Ride96.Active()?134.:29.;
        D.Box(X,Y,371,217,Ship::Deep,.935f);
        auto Column=[&](double L,const TCHAR* Name,const FString& Value,uint32 Hue){
            D.Print(Name,L,Y+24,14.8,Ship::Cold);
            if(!Value.IsEmpty()&&FChar::IsDigit(Value[0]))Ship::Figures(D,Value,L,Y+52,23,Hue);
            else D.Print(Value,L,Y+52,18,Hue,0,true);
        };
        Column(X+19,TEXT("实际 FPS"),M.HUDReal>0?FString::Printf(TEXT("%.1f"),M.HUDReal):TEXT("—"),Ship::Parchment);
        Column(X+132,TEXT("1% Low · 5 秒"),M.HUDLow>0?FString::Printf(TEXT("%.1f"),M.HUDLow):TEXT("—"),Ship::Water);
        Column(X+267,TEXT("显示 FPS"),M.HasOutputRate?FString::Printf(TEXT("%.1f"),M.HUDDisplay):P->Options.bUsingFG?TEXT("待测"):TEXT("未插帧"),Ship::Gold);
        const uint32 Count=FMath::Min(168u,M.RecentCount);
        for(double Ref:{0.,16.66667,33.33333})D.Box(X+18,Y+116-Ref,335,1,Ship::Line,.72f);
        float LastLevel=0.f;
        for(uint32 I=0;I<Count;I++)
        {
            const float T=M.Recent[(M.Tail-(Count-I))&2047u].Interval;
            const float Level=Y+116.-FMath::Clamp(T,0.f,44.f);
            const float At=X+353.-(Count-I-1)*2.;
            if(I)D.Line(At-2,LastLevel,At,Level,T>33.33f?Ship::Coral:T>25.f?Ship::Gold:Ship::Water,1.12);
            LastLevel=Level;
        }
        D.Print(FString::Printf(TEXT("%d×%d  →  %d×%d"),M.RenderWidth,M.RenderHeight,M.OutputWidth,M.OutputHeight),X+18,Y+139,15.5,Ship::Milk,0,false,false,211.);
        D.Print(P->Options.ResolveName(),X+353,Y+139,14.6,Ship::Water,2,true,false,115.);
        D.Print(FString::Printf(TEXT("GPU  %.1f ms       GT  %.1f ms"),M.GPU,M.Game),X+18,Y+166,15.3,Ship::Oat);
        D.Print(P->SkyTitle(),X+353,Y+166,14.4,Ship::Oat,2);
        D.Print(FString::Printf(TEXT("显存    %.0f  /  %.0f MiB"),M.Local,M.Budget),X+18,Y+191,15.,M.Local>M.Budget*.89?Ship::Coral:Ship::Oat);
        if(M.Budget>0){D.Box(X+228,Y+189,125,4,Ship::Line);D.Box(X+228,Y+189,125.*FMath::Clamp(double(M.Local)/M.Budget,0.,1.),4,M.Local>M.Budget*.89?Ship::Coral:Ship::Water);}
    }
    if(!P->bLegends&&!P->Ride96.Active())return;
    if(P->Cycling()&&(!P->Ride96.Active()||P->Ride96.InMotion()))
        ThamesDash99::Draw(D,P->Life.Rig.Bike,P->Ride96,P->bInAir);
    if(P->Ride96.Active()){DrawCourse96(*P,D,false);return;}
    if(P->Cycling()){
        const bool Prompt=P->HintTime>0.&&!P->Hint.IsEmpty();
        if(Prompt||(P->Life.Rig.Bike.Speed<7.&&P->UI.Idle100<3.2)){
            ThamesVelo102::Shade(D,D.X*.5,D.Y-53.,911.,154.,.72f);
            ThamesVelo102::Cap(D,Prompt?P->Hint:FString(TEXT("C   车库       N   比赛       Shift   冲刺       B   下车")),D.X*.5,D.Y-53.,17.,0xFFFDF8,1,true,786.);
        }
        return;
    }
    if(P->Watching96!=INDEX_NONE||P->Pocket100.RailGoal>=0)P->DrawCompass96(D);
    #include "ThamesMetroPanel.inl"
    const double Mid=D.X*.5,Low=D.Y-67.;
    if(P->WalkFocus98!=INDEX_NONE&&P->DrawWalkUp98(D))return;
    const FString Action=P->Interaction();
    constexpr uint32 Night=ThamesPress100::Deep,Cream=ThamesPress100::Parchment,Trim=ThamesPress100::Gold;
    auto Ribbon=[&](double Length,double Height)
    {
        ThamesVelo102::Shade(D,Mid,Low,Length*1.57+145.,Height+106.,.82f,0x070709);
    };
    if(P->Riding()&&!P->Life.bFrozen&&P->AboardMode!=AThamesWalker::EVisit::Lift)
    {
        const auto& Life=P->Life;
        const bool Eye=P->AboardMode==AThamesWalker::EVisit::Eye;
        const bool Moving=Eye||Life.bSailing;
        const double K=Eye?P->Revolved/FMath::Max(.1,double(Life.WheelPeriod)):Life.bArrived?1.:
                      Life.UnderWay/FMath::Max(.1,double(Life.CourseLength));
        const double L=Mid-337,R=Mid+337;
        Ribbon(674,83);
        D.Print(Eye?TEXT("伦敦眼"):TEXT("泰晤士河游船"),L+19,Low-13,18,Cream,0,true);
        const FString Detail=Eye?FString::Printf(TEXT("高出地面约 %.0f m"),FMath::Max(0.,(P->Feet.Z-122.)*.01)):
            !Moving?FString(Life.bArrived?TEXT("已靠岸"):TEXT("上层甲板")):Life.UnderWay<=0.?FString(TEXT("正在解缆")):
            Life.UnderWay>=Life.CourseLength?FString(TEXT("正在靠岸")):FString::Printf(TEXT("余程 %.0f m"),(Life.CourseLength-Life.UnderWay)*.01);
        D.Print(Detail,L+20,Low+13,14.8,ThamesPress100::Water);
        if(Eye){
            const double A=UE_TWO_PI*K;
            D.Dot(L+195,Low,18,ThamesPress100::Cold);D.Dot(L+195,Low,16,Night);
            D.Dot(L+195+FMath::Sin(A)*17,Low+FMath::Cos(A)*17,4.3,Trim);
        }else{
            D.Print(Life.bSevenSpans103?TEXT("七桥巡游"):TEXT("伦敦眼码头"),L+166,Low-11,16,ThamesPress100::Oat);
            D.Box(L+166,Low+13,143,2,ThamesPress100::Cold);
            D.Dot(L+166+143*FMath::Clamp(K,0.,1.),Low+14,4.5,Trim);
        }
        if(Moving){
            const FString Speed100=FString::Printf(TEXT("%d×  调速"),FMath::RoundToInt(double(Eye?Life.WheelRate:Life.SeaRate)));
            ThamesPress100::Foot(D,R-305,Low,TEXT("空格"),*Speed100);
            ThamesPress100::Foot(D,R-141,Low,Eye?TEXT("E"):TEXT("B"),Eye?TEXT("返回站台"):TEXT("返回码头"));
        }
        else if(!Life.bArrived){
            ThamesPress100::Foot(D,R-329,Low,TEXT("E"),TEXT("短线"));
            ThamesPress100::Foot(D,R-242,Low,TEXT("Shift+E"),TEXT("七桥巡游"));
            ThamesPress100::Foot(D,R-80,Low,TEXT("B"),TEXT("下船"));
        }else ThamesPress100::Foot(D,R-119,Low,TEXT("E"),TEXT("下船"));
        return;
    }
    if(!P->HintTime&&!P->Cycling()&&(P->bFlying||P->bInAir)&&!P->bCamera)
    {
        // Outside the viewfinder. Drop speed is measured directly on the hero.
        if(P->bFlying&&P->IntroTime>0.){
            Ribbon(642,42);
            ThamesVelo102::Cap(D,TEXT("Q / E    升降       T    调速       Tab    机位       V    视角       F    落下"),Mid,Low,17.,0xFFFDF9,1,true,646.);
        }
        if(P->bInAir&&P->bDeck100&&P->AirAge>.72&&P->Lift< -370.){
            Ribbon(360,41);
            D.Print(P->bSliding100?TEXT("滑落"):TEXT("下降"),Mid-153,Low,16,Trim,0,true);
            D.Print(FString::Printf(TEXT("%.1f m/s"),-P->Lift*.01),Mid-90,Low,17,Cream);
            ThamesPress100::Foot(D,Mid+24,Low,TEXT("F"),TEXT("恢复飞行"));
        }
        return;
    }
    if(!Action.IsEmpty()&&!P->Cycling()&&(!P->Resting()||P->UI.Idle100<4.2)&&P->HintTime<=0)
    {
        FString Message=Action;
        const bool IsE=Message.StartsWith(TEXT("E "));
        if(IsE){Message.RightChopInline(1);Message.TrimStartInline();}
        const double Length=FMath::Clamp(96.+Message.Len()*15.,218.,925.);
        Ribbon(Length,54);
        if(IsE)
        {
            D.Box(Mid-Length*.5+12,Low-16,34,32,Trim);
            D.Print(TEXT("E"),Mid-Length*.5+29,Low,18,Night,1,true);
        }
        ThamesVelo102::Cap(D,Message,Mid+(IsE?20:0),Low,18,Cream,1,true,Length-(IsE?73:30));
    }
    else if(P->IntroTime>0&&P->UI.Idle100<3.1&&!P->Cycling()&&!P->bCamera&&!P->bTour&&P->HintTime<=0)
    {
        Ribbon(610,52);
        ThamesPress100::Foot(D,Mid-281,Low,TEXT("WASD"),TEXT("移动"));
        ThamesPress100::Foot(D,Mid-143,Low,TEXT("E"),TEXT("互动"));
        ThamesPress100::Foot(D,Mid-39,Low,TEXT("B"),TEXT("骑车"));
        ThamesPress100::Foot(D,Mid+67,Low,TEXT("M"),TEXT("地图"));
        ThamesPress100::Foot(D,Mid+173,Low,TEXT("Esc"),TEXT("菜单"));
    }
    else if(P->HintTime>0)
    {
        const double Length=FMath::Clamp(68.+P->Hint.Len()*15.,230.,P->Cycling()?812.:922.);
        Ribbon(Length,48);
        ThamesVelo102::Cap(D,P->Hint,Mid,Low,17.5,0xFFFDF9,1,true,Length-12.);
    }
    else if(P->bTour)
    {
        const auto& Path=P->Survey.Routes[P->Route];
        float Length=Path.Length(),K=FMath::Clamp(float(P->RouteAt)/FMath::Max(1.f,Length),0.f,1.f);
        Ribbon(576,65);
        D.Print(Path.Name,Mid-263,Low-4,17,Cream,0,false,false,378);
        D.Print(P->bStop?TEXT("已暂停"):FString::Printf(TEXT("%.0f / %.0f m"),P->RouteAt/100.,Length/100.),Mid+263,Low-4,15.6f,Trim,2);
        D.Round(Mid-263,Low+17,526,2,1,0x49606A);
        D.Round(Mid-263,Low+17,526*K,2,1,Trim);
    }
}
