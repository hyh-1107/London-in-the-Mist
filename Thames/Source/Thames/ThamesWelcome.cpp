#include "ThamesInk.h"

namespace ThamesPalette
{
    constexpr uint32 Shell=0x101E25,Ink=0x0B181F,Paper=0xFAF5E9,
        Silver=0xBBC4C3,Gold=0xE9C289,Quiet=0x889C9E,Blue=0x97C9CA;
}

// A line drawing of the riverbank as a single typographic ornament.
void AThamesHUD::DrawSkyline(FThamesInk& D,float X0,float Y0,float K)
{
    const uint32 C=ThamesPalette::Gold;
    auto Pen=[&](float X1,float Y1,float X2,float Y2,float W=1.f){
        D.Line(X0+K*X1,Y0+K*Y1,X0+K*X2,Y0+K*Y2,C,W*K);};
    Pen(0,0,192,0,1.28f);Pen(8,4,95,4);Pen(107,4,172,4);Pen(61,8,114,8);
    for(int J=0;J<2;J++)
    {
        float A=J?23.f:0.f;
        Pen(A+5,0,A+5,-13);Pen(A+5,-13,A+8,-21);Pen(A+8,-21,A+11,-13);Pen(A+11,-13,A+11,0);
        Pen(A+11,-10,A+28,-10);Pen(A+11,-7,A+28,-7);
        for(int U=0;U<4;U++)Pen(A+14+U*3.6,-2,A+14+U*3.6,-6,.8f);
    }
    Pen(51,0,51,-34);Pen(63,0,63,-34);Pen(49,-20,65,-20);Pen(49,-33,65,-33);
    Pen(51,-33,57,-47);Pen(57,-47,63,-33);Pen(57,-47,57,-52);
    Pen(52,-41,52,-33);Pen(62,-41,62,-33);Pen(55,-18,55,-2);Pen(59,-18,59,-2);
    for(int J=0;J<24;J++)
    {
        double A=J*UE_DOUBLE_TWO_PI/24,B=(J+1)*UE_DOUBLE_TWO_PI/24;
        Pen(57+4*cos(A),-26+4*sin(A),57+4*cos(B),-26+4*sin(B));
    }
    Pen(57,-29,57,-26);Pen(57,-26,59,-25);
    Pen(63,-9,121,-9);Pen(63,-12,121,-12);
    for(int J=0;J<3;J++)for(int T=0;T<12;T++)
    {
        double A=PI*T/12.,B=PI*(T+1)/12.;
        Pen(73+J*19-8*cos(A),-7*sin(A),73+J*19-8*cos(B),-7*sin(B));
    }
    for(int J=0;J<64;J++)
    {
        double A=J*UE_DOUBLE_TWO_PI/64,B=(J+1)*UE_DOUBLE_TWO_PI/64;
        Pen(149+27*cos(A),-29+27*sin(A),149+27*cos(B),-29+27*sin(B));
        if(!(J%4))
        {
            D.Dot(X0+K*(149+27*cos(A)),Y0+K*(-29+27*sin(A)),1.64*K,C);
            Pen(149,-29,149+27*cos(A),-29+27*sin(A),.6f);
        }
    }
    Pen(139,0,149,-29,1.7f);Pen(159,0,149,-29,1.7f);
}
void AThamesHUD::DrawBrand(AThamesWalker& P,FThamesInk& D,float X0,float Y0,float K)
{
    using namespace ThamesPalette;
    if(P.Logotype)
        DrawTexture(P.Logotype,X0*D.S,Y0*D.S,507.f*K*D.S,103.f*K*D.S,0,0,1,1,D.Hue(Paper));
    else D.Print(TEXT("雾 岸 伦 敦"),X0,Y0+53*K,83*K,Paper,0,false,false,514*K);
}
void AThamesHUD::DrawWelcome(AThamesWalker& P,FThamesInk& D)
{
    using namespace ThamesPalette;
    using namespace ThamesUI;
    auto& V=P.UI;
    const float W=D.X,H=D.Y;
    const float Left=FMath::Max(W*.072f,(W-1510.f)*.5f);
    const float Top=H*.5f-412;
    D.Veil(0x08151A,.963f,W*.631f);
    D.Veil(0x091419,.67f,H*.268f,true,true);
    D.Veil(0x07171C,.19f,H*.204f,true);
    D.Print(TEXT("伦 敦 河 岸"),Left+2,Top+11,21,Paper);
    D.Line(Left+142,Top+11,Left+202,Top+11,Gold,1.3f);
    D.Print(TEXT("W E S T M I N S T E R     /     S O U T H   B A N K"),Left+224,Top+11,14,Gold,0,true);
    DrawSkyline(D,Left+2,Top+164,.774f);
    DrawBrand(P,D,Left-3,Top+183,1.);
    D.Print(TEXT("L O N D O N    I N    T H E    M I S T"),Left+2,Top+310,15,Gold);
    const TCHAR* Labels[]={TEXT("自由漫游"),TEXT("地图选点"),TEXT("沿河导览"),TEXT("游戏设置"),TEXT("退出游戏")};
    const int Glyphs[]={20,14,23,16,19};
    for(int J=0;J<5;J++)
    {
        const int32 A=Play+J;const bool On=V.Focus==A||D.Hot(A);
        const float Row=Top+425+J*65.f;
        const uint32 Tone=On?Ink:Paper;
        if(On)
        {
            D.Round(Left,Row-26,340,54,7,Gold);
            D.Icon(11,Left+307,Row+1,12,Ink);
        }
        else if(J==4)D.Line(Left+5,Row-33,Left+341,Row-33,Silver,1.f,.24f);
        D.Icon(Glyphs[J],Left+31,Row+1,12.5f,On?Ink:Gold);
        D.Print(Labels[J],Left+67,Row+1,21,Tone,0,On);
        D.Hit(A,Left,Row-28,340,57);
    }
    D.Print(TEXT("↑  ↓    选择          Enter    确认          M    打开地图"),Left+3,H-57,15.3f,Silver);
    D.Print(TEXT("金禧步行桥   ·   伦敦眼"),W-64,H-84,19,Paper,2);
    D.Print(TEXT("G O L D E N   J U B I L E E   B R I D G E"),W-64,H-55,12.5,Gold,2,true);
    const float Cover=FMath::Max(P.FadeTime/.43f,FMath::Clamp(1.f-V.Time/.91f,0.f,1.f));
    if(Cover>0)D.Box(0,0,W,H,Ink,Cover);
}
void AThamesHUD::DrawDialogue(AThamesWalker& P,FThamesInk& D)
{
    using namespace ThamesPalette;
    using namespace ThamesUI;
    auto& V=P.UI;V.Hot.Reset();
    D.Box(0,0,D.X,D.Y,0x030A0D,.66f);
    const float L=D.X*.5-249,T=D.Y*.5-121;
    D.Round(L,T,498,242,18,Shell);
    D.Print(TEXT("退出《雾岸伦敦》？"),L+39,T+55,27,Paper,0,true);
    D.Print(TEXT("当前画面与操作设置会自动保存。"),L+40,T+100,18,Silver);
    for(int I=0;I<2;++I)
    {
        int A=I?Confirm:Cancel;
        float X0=L+39+I*215;
        D.Round(X0,T+153,204,52,8,D.Hot(A)?Paper:I?Gold:0x30414A);
        D.Print(I?TEXT("确认退出"):TEXT("留下来"),X0+102,T+179,20,D.Hot(A)||I?Ink:Paper,1,true);
        D.Hit(A,X0,T+153,204,52);
    }
}
void AThamesHUD::DrawSettings(AThamesWalker& P,FThamesInk& D)
{
    using namespace ThamesPalette;
    using namespace ThamesUI;
    auto& V=P.UI;
    const auto& Q=P.Options;
    const float L=(D.X-1410)*.5,T=(D.Y-884)*.5;
    D.Box(0,0,D.X,D.Y,0x020A0E,.50f);
    D.Veil(0x060E17,.54f,D.X*.8);
    D.Round(L-4,T+8,1418,888,21,0x030A0E,.32f);
    D.Round(L-1,T-1,1412,886,17,0x596363,.71f);
    D.Round(L,T,1410,884,16,0x0E1B23,.988f);
    D.Round(L+321,T+9,1080,866,12,0x182932);
    DrawBrand(P,D,L+43,T+37,.475f);
    D.Print(TEXT("L O N D O N   I N   T H E   M I S T"),L+46,T+112,13.5f,Gold,0,true,false,232.f);
    D.Line(L+44,T+154,L+297,T+154,Quiet,1,.50f);
    struct FN {int A;int Pic;const TCHAR* Text;const TCHAR* Key;};
    const FN Items[]={
        {Resume,12,V.bTitle?TEXT("返回首页"):TEXT("继续漫游"),TEXT("Esc")},
        {Controls,16,TEXT("环境与设置"),TEXT("")},
        {Controls,20,TEXT("操作指南"),TEXT("Tab")},
        {City,14,TEXT("伦敦地图"),TEXT("M")},
        {ThamesUI::Home,18,TEXT("返回首页"),TEXT("")},
        {ThamesUI::Exit,19,TEXT("退出游戏"),TEXT("X")}
    };
    for(int I=0;I<6;I++)
    {
        const auto& R=Items[I];
        if(I==4&&V.bTitle)continue;
        float B=T+221+I*66+(I>3?33:0);
        const bool Select=(I==1&&!V.bKeys)||(I==2&&V.bKeys);
        int Code=(I==1||I==2)?(Select?0:Controls):R.A;
        if(Select||Code&&D.Hot(Code))D.Round(L+23,B-27,278,53,8,Select?Gold:0x2B3C45);
        D.Icon(R.Pic,L+54,B,12,Select?Ink:Gold);
        D.Print(R.Text,L+85,B,20,Select?Ink:Paper);
        D.Print(R.Key,L+281,B,15.5,Select?Ink:Silver,2,true);
        D.Hit(Code,L+23,B-27,278,54);
    }
    if(!V.bTitle&&!V.bKeys)
    {
        const bool Over=D.Hot(Setup+5);
        D.Round(L+33,T+646,253,49,7,Over?0x40535B:0x1C2C35);
        D.Print(TEXT("保存照片"),L+57,T+670,18,Over?Gold:Paper);
        D.Print(TEXT("F7"),L+264,T+670,16,Gold,2,true);
        D.Hit(Setup+5,L+33,T+646,253,49);
    }
    DrawSkyline(D,L+48,T+793,1.1f);
    D.Print(TEXT("设置自动保存"),L+157,T+839,15,Silver,1);
    const float A=L+358;
    if(V.bKeys)
    {
        D.Print(TEXT("操作指南"),A,T+72,30,Paper,0,true);
        D.Print(TEXT("C O N T R O L S"),A+1006,T+74,13,Gold,2,true);
        D.Line(A,T+114,A+1008,T+114,Quiet,1,.36f);
        struct FGuideLine{const TCHAR* Key;const TCHAR* Name;};
        FGuideLine ControlsList[]={
            {TEXT("W A S D"),TEXT("行走与转向")},{TEXT("Shift / Ctrl"),TEXT("奔跑 / 滑铲")},
            {TEXT("Space"),TEXT("跳跃或暂停导览")},{TEXT("Tab / V"),TEXT("第一、第三人称")},
            {TEXT("E"),TEXT("开关门 / 互动")},{TEXT("J / K"),TEXT("前往游船 / 伦敦眼")},
            {TEXT("B"),TEXT("离开乘坐位置")},{TEXT("M / I"),TEXT("地图 / 角落小地图")},
            {TEXT("G"),TEXT("开始或结束导览")},{TEXT("R / [  ]"),TEXT("选择 / 切换导览")},
            {TEXT("F"),TEXT("自由摄影")},{TEXT("Q / E"),TEXT("摄影时下降 / 上升")},
            {TEXT("C / PgUp"),TEXT("选择 / 切换机位")},{TEXT("滚轮"),TEXT("调整视角")},
            {TEXT("1 – 6"),TEXT("切换天气与光线")},{TEXT("F7"),TEXT("保存无界面照片")},
            {TEXT("H / F6"),TEXT("隐藏提示 / 性能数据")},{TEXT("Home"),TEXT("回到起点")}
        };
        for(int I=0;I<18;I++)
        {
            float Left=A+521*(I/9),B=T+174+(I%9)*65;
            D.Round(Left,B-18,123,36,7,0x2B4049);
            D.Print(ControlsList[I].Key,Left+61,B,17,Gold,1,true);
            D.Print(ControlsList[I].Name,Left+146,B,18.4f,Paper);
        }
        D.Line(A,T+753,A+1008,T+753,Quiet,1,.4f);
        D.Print(TEXT("靠近入口、舷梯或座舱时，照着画面下方的提示操作。"),A,T+790,17,Silver);
        D.Print(TEXT("Unreal Engine     /     NVIDIA RTX™     /     NVIDIA DLSS     /     NVIDIA Reflex"),A,T+835,14,Gold,0,true);
        D.Print(TEXT("© OpenStreetMap contributors"),A+1008,T+835,14,Silver,2);
        return;
    }
    // Six views share the same camera. Hover previews a sky without changing the world.
    static const TCHAR* Names[]={TEXT("雨后阴天"),TEXT("晨雾"),TEXT("落日"),TEXT("蓝调时刻"),TEXT("夜雨"),TEXT("晴日")};
    static const TCHAR* English[]={TEXT("AFTER THE RAIN"),TEXT("MORNING MIST"),TEXT("SUNSET"),TEXT("BLUE HOUR"),TEXT("NIGHT RAIN"),TEXT("CLEAR DAY")};
    static const TCHAR* Detail[]={TEXT("云层渐薄，石板路还留着水光。"),TEXT("薄雾沿河升起，远处的桥影若隐若现。"),TEXT("最后一抹暖光落在西岸的屋顶上。"),TEXT("暮色染蓝河面，沿岸的灯刚刚亮起。"),TEXT("细雨落在河面，两岸灯火随水摇曳。"),TEXT("日光透过树冠，远处的钟楼清晰可见。")};
    static constexpr uint32 SkyTone[]={0xBDCFD1,0xDDDBD1,0xFFD49C,0xA6C9F3,0xBBC3E6,0xEEDFB8};
    const int32 ActiveSky=FMath::Clamp(int32(V.bTitle&&Q.BeforeTitle?Q.BeforeTitle:Q.Weather)-1,0,5);
    const int32 Peek=V.Hover>=MenuSky&&V.Hover<MenuSky+6?int32(V.Hover)-int32(MenuSky):ActiveSky;
    const float Right=A+1008.f;
    auto Frame=[&](int32 Id,float X,float Y,float W,float H,bool Wide)
    {
        if(!P.SkyPlates){D.Box(X,Y,W,H,SkyTone[Id],.58f);return;}
        DrawTexture(P.SkyPlates,X*D.S,Y*D.S,W*D.S,H*D.S,
            (Wide?2.5f:1554.5f)/2048.f,(512*Id+2.5f)/3072.f,(Wide?1535.f:479.f)/2048.f,(Wide?479.f:299.f)/3072.f,FLinearColor::White);
    };
    D.Print(TEXT("自然环境"),A,T+40,26,Paper,0,true);
    D.Print(TEXT("A T M O S P H E R E"),A+134,T+42,13,Gold,0,true);
    D.Print(TEXT("1  –  6     切换天气"),Right,T+41,16,Silver,2);
    D.Box(A,T+76,1008,200,0x122129);
    Frame(Peek,A,T+76,640,200,true);
    const float Caption=A+636;
    D.Line(Caption,T+119,Caption+35,T+119,SkyTone[Peek],1.65f);
    D.Print(English[Peek],Caption+49,T+119,14.5f,SkyTone[Peek],0,true);
    D.Print(Names[Peek],Caption-2,T+171,39,Paper,0,true);
    D.Print(Detail[Peek],Caption,T+229,16.6f,Silver,0,false,false,352.f);
    for(int I=0;I<6;I++)
    {
        const int Code=MenuSky+I;
        const bool On=I==ActiveSky,Over=D.Hot(Code);
        const float X=A+170.f*I,Y=T+291.f;
        D.Round(X,Y,158,124,7,On?Gold:Over?0x9CB6BD:0x324650);
        D.Round(X+1.7f,Y+1.7f,154.6f,120.6f,6,On?0x3D3932:Over?0x324650:0x1B2D36);
        Frame(I,X+5,Y+5,148,78,false);
        if(!On&&!Over)D.Box(X+5,Y+5,148,78,0x071723,.22f);
        if(On)
        {
            D.Dot(X+136,Y+21,10.6f,Gold);
            D.Line(X+131,Y+21,X+135,Y+25,Ink,1.9f);D.Line(X+135,Y+25,X+141,Y+17,Ink,1.9f);
        }
        D.Print(FString::Printf(TEXT("0%d"),I+1),X+14,Y+102,13.6f,On?Gold:Silver,0,true);
        D.Print(Names[I],X+91,Y+102,17.6f,On?Gold:Paper,1,On);
        D.Hit(Code,X,Y,158,124);
    }
    D.Print(TEXT("显示与画质"),A,T+460,20.8f,Paper,0,true);
    D.Print(TEXT("声音与漫游"),A+525,T+460,20.8f,Paper,0,true);
    D.Line(A,T+482,A+482,T+482,Gold,1.2f,.6f);
    D.Line(A+525,T+482,Right,T+482,Gold,1.2f,.6f);
    D.Line(A+504,T+449,A+504,T+840,Quiet,1.f,.2f);
    auto Item=[&](int I,const TCHAR* Name,FString Value,const TCHAR* Key,int Code,bool Enabled=true)
    {
        const float Left=A+(I/6)*525,B=T+513+(I%6)*59;
        const bool Active=Enabled&&D.Hot(Code);
        const uint32 Tone=Enabled?(Active?Gold:Paper):Quiet;
        if(Active)D.Round(Left-6,B-25,492,50,6,0x30434B);
        D.Print(Name,Left+4,B,18.1f,Tone);
        D.Round(Left+136,B-12,47,24,5,Active?0x4B5757:0x293A43);
        D.Print(Key,Left+159.5f,B,13.8f,Enabled?Silver:Quiet,1,true);
        D.Print(Value,Left+445,B,17.5f,Active?Gold:Enabled?Blue:Quiet,2,true,false,245.f);
        if(Enabled){D.Icon(11,Left+469,B,9,Active?Gold:Quiet);D.Hit(Code,Left-5,B-27,491,54);}
        if(I%6!=5)D.Line(Left,B+29,Left+482,B+29,Quiet,1,.17f);
    };
    Item(0,TEXT("画质模式"),Q.Quality?TEXT("高保真摄影"):TEXT("实时漫游"),TEXT("F2"),Setup);
    Item(1,TEXT("超分辨率"),Q.ResolveName(),TEXT("F3"),Setup+1);
    Item(2,TEXT("帧生成"),!Q.bFGCapable?TEXT("设备不可用"):Q.bUsingFG?TEXT("开启  2×"):TEXT("关闭"),TEXT("F4"),Setup+2,Q.bFGCapable);
    FIntPoint Out=Q.Pixels();
    Item(3,TEXT("输出分辨率"),FString::Printf(TEXT("%d × %d"),Out.X,Out.Y),TEXT("F5"),Setup+3);
    Item(4,TEXT("帧率上限"),Q.Cap?FString::Printf(TEXT("%d FPS"),Q.Cap):TEXT("不限制"),TEXT("F8"),Setup+6);
    Item(5,TEXT("性能显示"),P.bStats?TEXT("开启"):TEXT("关闭"),TEXT("F6"),Setup+4);
    Item(6,TEXT("声音"),Q.Audio==2?TEXT("静音"):Q.Audio?TEXT("环境与配乐"):TEXT("城市环境"),TEXT("F10"),Setup+8);
    Item(7,TEXT("城市时间"),P.Life.bFrozen?TEXT("已暂停"):TEXT("流动"),TEXT("F9"),Setup+7);
    Item(8,TEXT("人物视角"),Q.bThird?TEXT("第三人称"):TEXT("第一人称"),TEXT("V"),ThamesUI::Camera);
    Item(9,TEXT("街景小地图"),V.bMini?TEXT("开启"):TEXT("关闭"),TEXT("I"),ToggleMini);
    Item(10,TEXT("交互提示"),P.bLegends?TEXT("开启"):TEXT("关闭"),TEXT("H"),Legends);
    D.Print(TEXT("鼠标灵敏度"),A+529,T+808,18.1f,Paper);
    D.Print(FString::Printf(TEXT("%.0f%%"),Q.Sensitivity/.00107f),A+899,T+808,18,Blue,1,true);
    for(int I=0;I<2;I++)
    {
        int Code=I?Faster:Slower;
        const float X=A+812+I*134;
        D.Round(X,T+790,37,36,7,D.Hot(Code)?Gold:0x304753);
        D.Icon(I?9:10,X+18.5f,T+808,10,D.Hot(Code)?Shell:Paper);
        D.Hit(Code,X,T+790,37,36);
    }
}
