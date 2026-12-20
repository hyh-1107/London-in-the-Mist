#include "ThamesWalker.h"
#include "ThamesInk.h"
#include "ThamesKensington.h"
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
    if(!P)return;
    if(P->bTubeTransfer)
    {
        DrawRect(FLinearColor::Black,0,0,Canvas->SizeX,Canvas->SizeY);
        return;
    }
    if(P->bNoHud||P->bPendingShot)return;
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    const float S=FMath::Min(W/1650.f,H/985.f);
    if(S<=0)return;
    const float U=W/S,V=H/S;
    UFont* Font=GEngine->GetLargeFont();
    UFont* SmallFont=GEngine->GetMediumFont();
    const FLinearColor Milk(.914f,.909f,.846f,1),Muted(.504f,.58f,.59f,1),Tin(.242f,.314f,.326f,1);
    const FLinearColor Brass(.89f,.575f,.237f,1),Aqua(.37f,.757f,.709f,1),Base(.009f,.018f,.025f,.954f);
    auto Box=[&](float X,float Y,float A,float B,FLinearColor C){DrawRect(C,X*S,Y*S,A*S,B*S);};
    auto Rule=[&](float X,float Y,float X1,float Y1,FLinearColor C,float Width=1.f){DrawLine(X*S,Y*S,X1*S,Y1*S,C,FMath::Max(.84f,Width*S));};
    auto Type=[&](FString Text,float X,float Y,float Size,FLinearColor Colour,bool Right=false)
    {
        UFont* F=Size<18?SmallFont:Font;
        float T=0,A=0;GetTextSize(TEXT("Westminster 1972"),T,A,F);
        const float Mult=Size*S/FMath::Max(A,.1f);
        if(Right)GetTextSize(Text,T,A,F,Mult);
        DrawText(Text,Colour,X*S-(Right?T:0.f),Y*S,F,Mult,false);
    };
    auto Mark=[&](float X,float Y,float radius)
    {
        FVector2D Q(0,0);
        for(int i=0;i<=48;i++)
        {
            const double A=i*UE_DOUBLE_TWO_PI/48.;
            FVector2D T(X+radius*FMath::Cos(A),Y+radius*FMath::Sin(A));
            if(i>0)Rule(Q.X,Q.Y,T.X,T.Y,Brass,1.45f);
            if(i%3==0)Box(T.X-1.2f,T.Y-1.2f,2.4f,2.4f,Milk);
            if(i%6==0)Rule(X,Y,T.X,T.Y,Tin);
            Q=T;
        }
        Rule(X-radius*.46,Y+radius,X,Y,Brass,1.75);
        Rule(X+radius*.46,Y+radius,X,Y,Brass,1.75);
        Rule(X-radius*1.4,Y+radius+2,X+radius*1.4,Y+radius+2,Brass,1.25);
    };
    if(!P->bContent&&P->bBooted)
    {
        Box(0,0,U,V,Base);Type(P->Hint,94,84,31,Milk);return;
    }
    if(!P->bContent||P->bWaiting)
    {
        if(P->bContent&&P->InkMasks)
        {
            FThamesInk D(*this,*Canvas,P->UI,P->InkMasks);
            const float CX=D.X*.5f,CY=D.Y*.5f;
            D.Box(0,0,D.X,D.Y,0x0D1B23);
            D.Veil(0x1B333C,.72f,D.Y,true);
            DrawSkyline(D,CX-104,CY-88,1.08f);
            DrawBrand(*P,D,CX-218,CY-44,.86f);
            const bool West=P->Kensington&&FThamesKensington::West(P->Feet);
            D.Print(West?TEXT("K E N S I N G T O N     /     B A Y S W A T E R"):TEXT("W E S T M I N S T E R      /      S O U T H   B A N K"),CX,CY+69,14,0xC9B08B,1);
            D.Round(CX-188,CY+127,376,2,1,0x38505B);
            double Drift=FMath::Sin(P->UI.Time*2.)*.5+.5;
            D.Round(CX-188+Drift*300,CY+127,76,2,1,0xF1CB91);
            D.Print(TEXT("Unreal Engine     /     NVIDIA RTX™     /     NVIDIA DLSS     /     NVIDIA Reflex"),CX,D.Y-48,13,0x9BAEB4,1,true);
            D.Print(West?TEXT("正在载入肯辛顿街区"):P->bTour?TEXT("正在准备导览"):TEXT("正在载入河岸街区"),CX,CY+172,17,0xCAD4D6,1);
            return;
        }
        Box(0,0,U,V,FLinearColor(.0085f,.0165f,.024f,1));
        float X=U*.5f-232,Y=V*.5f;
        Mark(X+39,Y-6,32);
        Type(TEXT("雾 岸 伦 敦"),X+110,Y-57,45,Milk);
        Type(TEXT("L O N D O N    I N    T H E    M I S T"),X+112,Y+9,18,Brass);
        Type(TEXT("NVIDIA RTX™    /    NVIDIA DLSS    /    NVIDIA Reflex"),X+49,Y+154,14,Muted);
        Rule(X,Y+75,X+464,Y+75,Tin);
        float T=FMath::Fmod(float(FPlatformTime::Seconds())*.46f,1.f);
        Box(X+T*372,Y+74,92,2,Aqua);
        Type(P->bTour?TEXT("载入步道和沿线街区"):TEXT("正在载入附近街区"),X,Y+101,18,Muted);
        Type(TEXT("51°30' N      00°07' W"),X+464,Y+101,16,Muted,true);
        return;
    }
    if(P->FadeTime>0)Box(0,0,U,V,FLinearColor(.0085f,.0165f,.024f,FMath::Clamp(P->FadeTime/.43f,0.f,1.f)));
    if(P->bAtlas||P->bHelp||P->UI.bTitle||P->UI.bConfirm)
    {
        FThamesInk D(*this,*Canvas,P->UI,P->InkMasks);
        if(P->bAtlas)DrawLondon(*P,D,false);
        else if(P->bHelp)DrawSettings(*P,D);
        else if(P->UI.bTitle)DrawWelcome(*P,D);
        if(P->UI.bConfirm)DrawDialogue(*P,D);
        return;
    }
    if(P->UI.bMini&&P->bLegends&&!P->bFlying&&P->LensDial<0&&P->HighStreet)
    {
        FThamesInk D(*this,*Canvas,P->UI,P->InkMasks);
        DrawLondon(*P,D,true);
    }
    if(P->LensDial>=0)
    {
        float X=U*.5f-336,Y=V*.5f-111;
        Box(X,Y,672,222,Base);Box(X,Y,4,222,Brass);
        Type(P->LensDial?TEXT("选择机位    /    001–346"):FString::Printf(TEXT("选择路线    /    01–%02d"),P->Survey.Routes.Num()),X+36,Y+29,21,Aqua);
        Type(P->Dial.IsEmpty()?FString(TEXT("—")):P->Dial,X+36,Y+74,44,Milk);
        int N=FCString::Atoi(*P->Dial)-1;
        if(P->LensDial&&P->Survey.Lenses.IsValidIndex(N))Type(P->Survey.Lenses[N].Name.Left(39),X+175,Y+90,21,Milk);
        if(!P->LensDial&&P->Survey.Routes.IsValidIndex(N))Type(P->Survey.Routes[N].Name.Left(40),X+175,Y+90,21,Milk);
        Type(TEXT("Enter    前往       Esc    取消"),X+36,Y+168,17,Muted);return;
    }
    if(P->bStats)
    {
        const auto& M=P->Meter;
        const float A=U-438;
        Box(A,32,401,270,Base);Box(A,32,401,2,Aqua);
        Type(TEXT("渲染 FPS"),A+20,49,16,Muted);
        Type(M.HUDReal>0?FString::Printf(TEXT("%.1f"),M.HUDReal):TEXT("—"),A+20,69,25,Milk);
        Type(TEXT("1% Low   5s"),A+140,49,16,Muted);
        Type(M.HUDLow>0?FString::Printf(TEXT("%.1f"),M.HUDLow):TEXT("—"),A+140,69,25,Milk);
        Type(TEXT("帧生成后"),A+280,49,16,Muted);
        Type(M.HasOutputRate?FString::Printf(TEXT("%.1f"),M.HUDDisplay):P->Options.bUsingFG?TEXT("待测"):TEXT("关闭"),A+280,69,23,Brass);
        Rule(A+21,135,A+378,135,Tin);
        Rule(A+21,155,A+378,155,Tin);
        float LastLevel=0;
        const auto N=FMath::Min(181u,M.RecentCount);
        for(uint32 i=0;i<N;i++)
        {
            float T=M.Recent[(M.Tail-(N-i))&2047u].Interval;
            float Y=155.f-FMath::Clamp(T*1.2f,0.f,50.f);
            float X=A+378-(N-1-i)*1.98f;
            if(i)Rule(X-1.98f,LastLevel,X,Y,T>33.33f?Brass:Aqua,1.1f);
            LastLevel=Y;
        }
        Type(FString::Printf(TEXT("%d×%d   →   %d×%d"),M.RenderWidth,M.RenderHeight,M.OutputWidth,M.OutputHeight),A+20,168,17,Milk);
        Type(FString::Printf(TEXT("GPU   %.1f ms     GT   %.1f ms"),M.GPU,M.Game),A+20,198,17,Milk);
        Type(FString::Printf(TEXT("显存   %.0f  /  %.0f MiB"),M.Local,M.Budget),A+20,228,17,M.Local>M.Budget*.89?Brass:Milk);
        Type(FString::Printf(TEXT("%s    ·    %s"),*P->Options.ResolveName(),*P->SkyTitle()),A+20,261,16,Muted);
    }
    if(!P->bLegends)return;
    FThamesInk D(*this,*Canvas,P->UI,P->InkMasks);
    const double Mid=D.X*.5,Low=D.Y-67.;
    const FString Action=P->Interaction();
    constexpr uint32 Night=0x102027,Cream=0xF7F4EC,Trim=0xEBC487;
    auto Ribbon=[&](double Length,double Height)
    {
        D.Round(Mid-Length/2.-1,Low-Height/2.+1,Length+2,Height+3,14,0x09121B,.23f);
        D.Round(Mid-Length/2.,Low-Height/2.,Length,Height,13,Night,.927f);
    };
    if(!Action.IsEmpty())
    {
        FString Message=Action;
        const bool IsE=Message.StartsWith(TEXT("E "));
        if(IsE){Message.RightChopInline(1);Message.TrimStartInline();}
        const double Length=FMath::Clamp(96.+Message.Len()*15.,218.,925.);
        Ribbon(Length,54);
        if(IsE)
        {
            D.Round(Mid-Length*.5+12,Low-16,34,32,6,Trim);
            D.Print(TEXT("E"),Mid-Length*.5+29,Low,18,Night,1,true);
        }
        D.Print(Message,Mid+(IsE?20:0),Low,18,Cream,1,false,false,Length-(IsE?73:30));
    }
    else if(P->IntroTime>0)
    {
        Ribbon(643,62);
        const TCHAR* Keys[]={TEXT("WASD"),TEXT("空格"),TEXT("E"),TEXT("M"),TEXT("Esc")};
        const TCHAR* Verbs[]={TEXT("移动"),TEXT("跳跃"),TEXT("互动"),TEXT("地图"),TEXT("设置")};
        double L=Mid-299;
        for(int32 I=0;I<5;I++)
        {
            double Span=I==0?68:I==1||I==4?48:32;
            D.Round(L,Low-15,Span,30,6,0x344A53);
            D.Print(Keys[I],L+Span*.5,Low,15.5,Trim,1,true);
            D.Print(Verbs[I],L+Span+10,Low,16.4f,Cream);
            L+=Span+77;
        }
    }
    else if(P->HintTime>0)
    {
        const double Length=FMath::Clamp(68.+P->Hint.Len()*15.,230.,922.);
        Ribbon(Length,48);
        D.Print(P->Hint,Mid,Low,17.5,Cream,1,false,false,Length-34);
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
