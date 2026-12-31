#include "ThamesPress100.h"
#include "ThamesQuay105.h"
#include "ThamesQuality105.inl"
#include "ThamesMetro.h"
#include "Engine/Texture2D.h"

void AThamesHUD::DrawBrand(AThamesWalker& P,FThamesInk& D,float X0,float Y0,float K)
{
    const float Wide=464*K;
    if(P.Logotype)
        DrawTexture(P.Logotype,X0*D.S,Y0*D.S,Wide*D.S,104.f*K*D.S,0,0,1,1,D.Hue(ThamesPress100::Parchment));
    else D.Print(TEXT("雾 岸 伦 敦"),X0,Y0+52*K,84*K,ThamesPress100::Parchment,0,true,false,Wide);
}

void AThamesHUD::DrawLaunch100(AThamesWalker& P,FThamesInk& D)
{
    using namespace ThamesQuay105;
    const auto& UI105=P.UI;
    const bool First=!P.bContent||(UI105.Restart100==0.&&UI105.bTitle);
    const float CX=D.X*.5f-800.f,CY=D.Y*.5f-500.f;
    const float Left=CX+L,BaseY=CY+Base;
    if(P.Quay105){
        const float Fill=FMath::Max(D.X/1600.f,D.Y/1000.f);
        DrawTexture(P.Quay105,D.S*(D.X-1600.f*Fill)*.5f,D.S*(D.Y-1000.f*Fill)*.5f,
            1600.f*Fill*D.S,1000.f*Fill*D.S,0,0,1,1,FLinearColor::White,BLEND_Opaque);
    }else D.Box(0,0,D.X,D.Y,0x1A1715);
    if(First){
        DrawBrand(P,D,Left,CY+TitleY,ThamesQuay105::Mark);
        D.Line(Left+6,CY+NoteY,Left+56,CY+NoteY,Brass,1.75f);
        D.Print(TEXT("L O N D O N    I N    T H E    M I S T"),Left+73,CY+NoteY,19,Brass);
    }else{
        const auto Place=ThamesPress100::Nearby(P.MapPosition());
        D.Print(P.bTour?TEXT("沿河导览"):P.Stay96.bTransfer?TEXT("电梯抵达"):TEXT("前往街区"),Left+4,CY+TitleY-35,20,Brass);
        D.Print(P.InRoom96()?FString(TEXT("沃克斯豪尔")):Place.Name,Left,CY+TitleY+41,66,Parch,0,true,false,584);
        D.Line(Left+6,CY+NoteY-24,Left+51,CY+NoteY-24,Brass,1.75f);
        D.Print(Place.Tag,Left+69,CY+NoteY-24,19,Rail,0,false,false,479);
    }
    Dial(Left+20,BaseY,UI105.bReduced100?1.4:FPlatformTime::Seconds(),
       [&](FVector2f A,FVector2f B,float Thick,uint32 Hue){D.Line(A.X,A.Y,B.X,B.Y,Hue,Thick);});
    const int32 State=!P.bContent?0:P.WaitTicks<3?1:P.bStreaming?2:!P.Life.Ready()?3:P.bStand?4:5;
    const TCHAR* Status[]={TEXT("读取城市档案"),TEXT("定位附近街道"),TEXT("载入街区建筑"),TEXT("准备街景与交通"),TEXT("检查落脚位置"),TEXT("准备视角")};
    D.Print(P.bBooted&&!P.bContent?P.Hint:FString(Status[State]),Left+58,BaseY,21,Parch,0,false,false,612);
    D.Print(TEXT("W E S T M I N S T E R    /    L O N D O N"),CX+1492,BaseY,15,Brass,2);
    D.Print(TEXT("© OpenStreetMap contributors"),CX+1492,BaseY+26,12.25f,Rail,2);
}

void AThamesHUD::DrawWelcome(AThamesWalker& P,FThamesInk& D)
{
    using namespace ThamesPress100;
    using namespace ThamesUI;
    auto& V=P.UI;
    const double T=D.Y*.5-402,L=FMath::Max(83.,(D.X-1500.)*.5);
    const double Intro=V.bReduced100?1.:Curve((V.Restart100+.02)/.35);
    const double Left=L-17*(1.-Intro);
    D.Veil(Deep,.98f,D.X*.635f);
    D.Veil(Deep,.49f,D.X*.408f);
    D.Veil(Deep,.84f,D.Y*.26f,true,true);
    D.Veil(Deep,.25f,D.Y*.32f,true);
    D.Box(Left+2,T+30,38,3,Gold);
    D.Print(TEXT("泰 晤 士 河"),Left+56,T+31,16,Parchment);
    DrawBrand(P,D,Left-4,T+91,1.034f);
    D.Print(TEXT("L O N D O N    I N    T H E    M I S T"),Left,T+235,18.5f,Gold,0,true);
    const TCHAR* Labels[]={TEXT("自由漫游"),TEXT("从地图出发"),TEXT("沿河导览"),TEXT("环境与设置"),TEXT("退出游戏")};
    const int Chosen=FMath::Clamp(V.Focus-int(Play),0,4);
    const double Top=T+376;
    Echo(D,Chosen,Left+3,Top,63);
    for(int J=0;J<5;++J)
    {
        const double Y=Top+J*63.;
        const bool Focus=J==Chosen;
        const auto X=Left+36+(Focus?6.:0.);
        D.Print(Labels[J],X,Y,Focus?27.5f:22.2f,Focus?Parchment:Oat,0,Focus);
        if(Focus)ThamesPress100::Mark(D,Left+284,Y,6.6,Gold);
        D.Hit(Play+J,Left-9,Y-29,309,58);
    }
    Foot(D,Left,D.Y-55,TEXT("Enter"),TEXT("确认"));
    Foot(D,Left+153,D.Y-55,TEXT("M"),TEXT("地图"));
    D.Print(TEXT("金禧桥望向南岸"),D.X-62,D.Y-92,18,Parchment,2,true);
    D.Print(TEXT("Golden Jubilee Bridges"),D.X-62,D.Y-61,15,Oat,2);
    D.Box(D.X-44,D.Y-103,2,52,Gold);
    if(Intro<1)D.Box(0,0,D.X,D.Y,Deep,(1.f-Intro)*.75f);
}

void AThamesHUD::DrawDialogue(AThamesWalker& P,FThamesInk& D)
{
    using namespace ThamesPress100;
    using namespace ThamesUI;
    const double X=D.X*.5-248,Y=D.Y*.5-112;
    D.Box(0,0,D.X,D.Y,Deep,.62f);D.Box(X,Y,496,224,Parchment);
    D.Box(X,Y,496,5,Gold);
    D.Print(TEXT("离开伦敦？"),X+36,Y+55,30,Deep,0,true);
    D.Print(TEXT("设置与已收集的手记会保留在本机。"),X+37,Y+102,18,Harbour);
    D.Line(X,Y+142,X+496,Y+142,Cold);
    for(int I=0;I<2;I++)
    {
        const int Code=I?Confirm:Cancel;
        const double A=X+I*248;
        const bool Focus=P.UI.Confirm100==Code;
        if(Focus)D.Box(A,Y+143,248,81,Harbour);
        D.Print(I?TEXT("退出游戏"):TEXT("留下"),A+124,Y+182,21,Focus?Parchment:Navy,1,Focus);
        if(Focus)D.Box(A+90,Y+211,68,2,Gold);
        D.Hit(Code,A,Y+143,248,81);
    }
}

void AThamesHUD::DrawSettings(AThamesWalker& P,FThamesInk& D)
{
    using namespace ThamesPress100;
    using namespace ThamesUI;
    auto& V=P.UI;auto& Q=P.Options;
    const double Blend=V.bReduced100?1.:Curve(V.Menu100);
    const bool Detailed=V.bPage100||V.bKeys;
    const bool Fine105=V.bPage100&&!V.bKeys&&V.Phase100==2;
    const double Plane=V.bKeys?789.:Fine105?674.:Detailed?565.:494.;
    const double Edge=Plane*Blend;const double X=64.+Edge-Plane;
    const double W=Plane-119.,R=X+W;
    const double T=(D.Y-1000)*.5;
    if(Edge<.1)return;
    D.Box(0,0,Edge,D.Y,Fine105?0x10171D:Navy,.966f);D.Box(Edge-1,0,1,D.Y,Cold,.55f);
    D.Box(X,61+T,38,3,Gold);
    if(!Detailed)
    {
        const auto Place=Nearby(P.MapPosition());
        const bool Rail=P.RidingMetro();
        D.Print(Rail?TEXT("地铁行程"):P.Cycling()?TEXT("自由骑行"):P.bFlying?TEXT("飞行中"):P.bTour?TEXT("沿河导览"):TEXT("自由漫游"),X+54,T+63,16,Water);
        D.Print(Place.Name,X-2,T+131,40,Parchment,0,true,false,W);
        D.Print(Place.Tag,X,T+173,19,Oat,0,false,false,W);
        Pictogram(D,R-103,T+214,Q.Weather,.88,Gold);
        D.Print(P.SkyTitle(),R,T+214,17,Parchment,2,false,false,83);
        Thread(D,X,T+247,W,Line);
        static const TCHAR* Names[]={TEXT("继续漫游"),TEXT("伦敦地图"),TEXT("环境与设置"),TEXT("操作指南"),TEXT("保存照片"),TEXT("返回首页"),TEXT("退出游戏")};
        static const TCHAR* Keys[]={TEXT("Esc"),TEXT("M"),TEXT(""),TEXT("Tab"),TEXT("F7"),TEXT(""),TEXT("X")};
        int Active=0;for(int I=0;I<7;I++)if(V.PauseChoice100==PauseOrder[I])Active=I;
        Echo(D,Active,X+3,T+301.,55.);
        for(int I=0;I<7;++I){
            const bool Chosen=Active==I;
            const double Y=T+301+I*55;
            D.Print(Names[I],X+(Chosen?38:30),Y,Chosen?24.f:20.4f,Chosen?Gold:I>=5?Oat:Milk,0,Chosen);
            if(*Keys[I])D.Print(Keys[I],R,Y,15,Chosen?Gold:Cold,2,true);
            else if(I!=5)ThamesPress100::Mark(D,R-4,Y,5,Chosen?Gold:Cold);
            D.Hit(PauseOrder[I],X-8,Y-26,W+19,52);
        }
        Thames(D,X-4,T+704,W+8,&Place,.96f);
        D.Print(TEXT("© OpenStreetMap contributors"),X,T+862,11.5f,Cold);
        Thread(D,X,T+900,W,Line);
        Foot(D,X,T+941,TEXT("Enter"),TEXT("确认"));Foot(D,R-112,T+941,TEXT("Esc"),TEXT("返回"));
        if(V.PhotoMessage100>0)D.Print(P.Hint,X,T+671,15.3f,Water,0,false,false,W);
        return;
    }
    const double Dy=V.bReduced100?0.:12.*(1.-Curve(V.Seconds()/.184));
    D.Print(V.bKeys?TEXT("漫游指南"):TEXT("环境与设置"),X-1,T+119+Dy,34,Parchment,0,true);
    D.Print(TEXT("返回"),R,T+63,17,D.Hot(MenuBack100)?Gold:Oat,2,true);
    D.Icon(12,R-57,T+63,10,D.Hot(MenuBack100)?Gold:Oat);
    D.Hit(MenuBack100,R-90,T+37,107,50);
    const double G=T+Dy;
    if(V.bKeys)
    {
        struct FAct{const TCHAR* Key;const TCHAR* Description;};
        const FAct Act[]={
            {TEXT("WASD"),TEXT("跟随镜头移动")},{TEXT("Shift / Ctrl"),TEXT("奔跑或慢行")},{TEXT("空格"),TEXT("跳跃 · 导览中暂停")},
            {TEXT("V"),TEXT("第一、第三人称")},{TEXT("E"),TEXT("进店、落座、乘降")},{TEXT("J / K"),TEXT("码头或伦敦眼")},
            {TEXT("F"),TEXT("自由飞行或落地")},{TEXT("Q / E"),TEXT("飞行下降或上升")},{TEXT("G"),TEXT("沿河导览")},
            {TEXT("R / [  ]"),TEXT("选择或切换导览")},{TEXT("C / PgUp"),TEXT("选择或切换机位")},{TEXT("滚轮"),TEXT("调整视角")},
            {TEXT("1 – 6"),TEXT("切换天气")},{TEXT("F7"),TEXT("无界面拍照")},{TEXT("P"),TEXT("伦敦手记")},
            {TEXT("M / I"),TEXT("地图与小地图")},{TEXT("Tab"),TEXT("地铁路线图")},{TEXT("H / F6"),TEXT("提示与性能显示")},
            {TEXT("B / N"),TEXT("上下车 · 车库与赛事")},{TEXT("Shift / S"),TEXT("加速 · 刹停倒车")},{TEXT("Q / E"),TEXT("骑行降低或升高挡位")},
            {TEXT("R / X"),TEXT("选线或使用道具")},{TEXT("Home"),TEXT("回到出发点")},{TEXT("O"),TEXT("拿出或收起手机")}
        };
        for(int I=0;I<int(UE_ARRAY_COUNT(Act));++I)
        {
            const double L=X+(I/12)*347,Y=G+208+(I%12)*54.3;
            if(I%3==0)D.Box(L,Y-27,307,1,Line);
            D.Print(Act[I].Key,L,Y,17,Gold,0,true,false,97);
            D.Print(Act[I].Description,L+105,Y,17.4f,Parchment,0,false,false,210);
        }
        Thread(D,X,G+893,W,Line);
        D.Print(TEXT("第三人称步行时，按住左 Alt 可自由观察"),X+W*.5,G+936,15,Parchment,1);
        D.Print(TEXT("© OpenStreetMap contributors"),R,G+936,13,Cold,2);
        Foot(D,X,G+936,TEXT("Esc"),TEXT("返回"));
        return;
    }
    static const TCHAR* Tabs[]={TEXT("自然环境"),TEXT("显示"),TEXT("画质"),TEXT("声音与操作")};
    constexpr int TabIds105[]={WeatherTab100,GraphicsTab100,DetailTab105,StreetTab100};
    D.Box(X,G+222,W,1,Line);
    for(int I=0;I<4;++I){
        const double A=X+I*W/4;
        const bool Chosen=V.Phase100==I;
        D.Print(Tabs[I],A+2,G+193,18.3f,Chosen?Parchment:D.Hot(TabIds105[I])?Gold:Cold,0,Chosen);
        D.Hit(TabIds105[I],A,G+162,W/4-3,58);
        if(Chosen)D.Box(A,G+220,I==3?92:I==0?80:41,3,Gold);
    }
    const double DY=G+261;
    auto Field=[&](int I,double Height,const TCHAR* Title,FString Value,const TCHAR* Key,int Id,bool Enabled=true)
    {
        const double Y=DY+I*Height+.5*Height;
        const bool Sel=Enabled&&V.Row100==Id;
        if(Sel){D.Box(X-9,Y-Height*.45,W+19,Height*.9,Harbour);D.Box(X-9,Y-Height*.45,3,Height*.9,Gold);}
        D.Print(Title,X+5,Y,18.2f,Sel?Gold:Enabled?Parchment:Cold,0,Sel,false,134);
        D.Print(Key,X+145,Y,14,Cold,0,true);
        D.Print(Value,R-26,Y,17.6f,Sel?Gold:Enabled?Water:Cold,2,true,false,224);
        if(Enabled){ThamesPress100::Mark(D,R-6,Y,4.6,Sel?Gold:Cold);D.Hit(Id,X-9,Y-Height*.47,W+19,Height*.94);}
        D.Box(X,Y+Height*.5,W,1,Line,.47f);
    };
    if(V.Phase100==0)
    {
        static const TCHAR* Seasons[]={TEXT("雨后阴天"),TEXT("晨雾"),TEXT("落日"),TEXT("蓝调时刻"),TEXT("夜雨"),TEXT("晴日")};
        for(int I=0;I<6;++I)
        {
            const double Y=DY+44+I*86.;
            const bool Current=I+1==Q.Weather,Focus=V.Row100==MenuSky+I;
            if(Focus)D.Box(X-9,Y-39,W+18,78,Harbour);
            Pictogram(D,X+26,Y,I+1,1.19,Current?Gold:Water);
            D.Print(Seasons[I],X+77,Y,23,Focus?Gold:Parchment,0,Current||Focus);
            if(Current)D.Icon(21,R-84,Y,12,Gold);
            else if(P.QueuedWeather==I+1)D.Print(TEXT("载入中"),R-92,Y,14,Cold,1);
            D.Print(FString::FromInt(I+1),R-16,Y,17,Focus?Gold:Oat,1,true);
            D.Box(X,Y+42,W,1,Line,.59f);
            D.Hit(MenuSky+I,X-9,Y-39,W+18,78);
        }
        D.Print(TEXT("按数字键 1 – 6，直接看街景变化"),X,G+838,16.2f,Cold);
    }
    if(V.Phase100==1)
    {
        const FIntPoint Out=Q.DisplayPhase?Q.Pixels():Q.Output;
        Field(0,63,TEXT("渲染模式"),Q.Quality?TEXT("高保真摄影"):TEXT("实时漫游"),TEXT("F2"),Setup);
        Field(1,63,TEXT("超分辨率"),Q.ResolveName(),TEXT("F3"),Setup+1);
        Field(2,63,TEXT("帧生成"),!Q.bFGCapable?TEXT("当前不可用"):(Q.DisplayPhase&&Q.bFrameGen)?TEXT("切换中"):Q.bUsingFG?TEXT("开启  2×"):TEXT("关闭"),TEXT("F4"),Setup+2,Q.bFGCapable);
        Field(3,63,TEXT("输出分辨率"),FString::Printf(TEXT("%d × %d"),Out.X,Out.Y),TEXT("F5"),Setup+3);
        Field(4,63,TEXT("帧率上限"),Q.CapName(),TEXT("F8"),Setup+6);
        Field(5,63,TEXT("基础光影"),Q.Quality?TEXT("摄影"):Q.WalkName(),TEXT("U"),Setup+10,!Q.Quality);
        Field(6,63,TEXT("全局光照"),Q.LightName(),TEXT("L"),Setup+9);
        Field(7,63,TEXT("性能显示"),P.bStats?TEXT("开启"):TEXT("关闭"),TEXT("F6"),Setup+4);
        D.Print(V.Row100==Setup+2?TEXT("帧生成插入额外显示帧，实际渲染帧率见 F6"):TEXT("DLSS 在较低分辨率渲染后重建输出画面"),X,G+814,16.5,Water,0,false,false,W);
        D.Print(P.Meter.RenderWidth>0?FString::Printf(TEXT("内部   %d × %d      输出   %d × %d"),P.Meter.RenderWidth,P.Meter.RenderHeight,P.Meter.OutputWidth,P.Meter.OutputHeight):FString(TEXT("等待当前画面数据")),X,G+849,15.8,Cold,0,true);
    }
    if(V.Phase100==3)
    {
        Field(0,49,TEXT("声音"),Q.Audio==2?TEXT("静音"):Q.Audio?TEXT("环境与配乐"):TEXT("城市环境"),TEXT("F10"),Setup+8);
        Field(1,49,TEXT("城市时间"),P.Life.bFrozen?TEXT("已暂停"):TEXT("流动"),TEXT("F9"),Setup+7);
        Field(2,49,TEXT("人物视角"),Q.bThird?TEXT("第三人称"):TEXT("第一人称"),TEXT("V"),ThamesUI::Camera);
        Field(3,49,TEXT("小地图"),V.bMini?TEXT("开启"):TEXT("关闭"),TEXT("I"),ToggleMini);
        Field(4,49,TEXT("交互提示"),P.bLegends?TEXT("开启"):TEXT("关闭"),TEXT("H"),Legends);
        Field(5,49,TEXT("减少动效"),Q.bStill100?TEXT("开启"):TEXT("关闭"),TEXT(""),Motion100);
        auto Adjust=[&](double Y,const TCHAR* Name,const TCHAR* Keys,const FString& Value,int A,int B)
        {
            D.Print(Name,X+5,Y,18,Parchment);D.Print(Keys,X+145,Y,14,Cold,0,true);
            D.Print(Value,R-96,Y,17.5,Water,1,true);
            for(int I=0;I<2;++I){const double L=R-174+I*158;const int Code=I?B:A;
                D.Box(L-17,Y-17,34,34,V.Row100==Code?Gold:Harbour);
                D.Icon(I?9:10,L,Y,10,V.Row100==Code?Navy:Milk);D.Hit(Code,L-20,Y-19,40,38);}
        };
        Adjust(G+580,TEXT("第一人称视野"),TEXT(",   ."),FString::Printf(TEXT("%.0f°"),Q.WalkFov),NarrowLens,WidenLens);
        Adjust(G+624,TEXT("鼠标灵敏度"),TEXT("−  +"),FString::Printf(TEXT("%.0f%%"),Q.Sensitivity/.00107f),Slower,Faster);
        Adjust(G+668,TEXT("骑行音量"),TEXT(""),FString::Printf(TEXT("%d%%"),Q.CycleVolume105),Quieter105,Louder105);
        Adjust(G+712,TEXT("音乐音量"),TEXT("P   [   ]"),FString::Printf(TEXT("%d%%"),Q.RadioVolume107),DiscDown107,DiscUp107);
        D.Box(X,G+736,W,1,Line);
        const TCHAR* Names[]={TEXT("行人"),TEXT("车流"),TEXT("动物"),TEXT("河船")};
        for(int I=0;I<4;++I){
            const double L=X+(I%2)*229,Y=G+774+(I/2)*66;
            const bool On=Q.Shows95(I),Here=V.Row100==Street95+I;
            D.Box(L,Y-26,213,52,Here?Gold:Harbour);
            D.Print(Names[I],L+15,Y,17.5f,Here?Navy:Milk);
            D.Print(On?TEXT("开"):TEXT("关"),L+165,Y,16,Here?Deep:On?Water:Cold,2,true);
            D.Dot(L+188,Y,5,Here?Navy:On?Water:Line);D.Hit(Street95+I,L,Y-26,213,52);
        }
    }
    Thread(D,X,G+896,W,Line);
    if(Fine105){ThamesLens105::Detail(D,Q,V,X,G,W);return;}
    Foot(D,X,G+937,TEXT("Tab"),TEXT("换页"));Foot(D,X+151,G+937,TEXT("Enter"),TEXT("调整"));Foot(D,X+327,G+937,TEXT("Esc"),TEXT("返回"));
}
