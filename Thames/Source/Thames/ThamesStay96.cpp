#include "ThamesStay96.h"
#include "ThamesEvents96.h"
#include "ThamesWalker.h"
#include "ThamesPress100.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Canvas.h"

namespace ThamesStay96
{
    static const TCHAR* const Palettes[]={TEXT("街区日常"),TEXT("深蓝礼帽"),TEXT("松林猎装"),TEXT("学院棒球衫"),TEXT("雨港信使"),TEXT("河岸竞速"),TEXT("午夜夜骑")};
    static constexpr uint32 Swatch[]={0x8C8983,0x1D3450,0x375D46,0x8F2637,0xEC8925,0xE7EFEE,0x222937};
    static const TCHAR* const Fabrics[]={TEXT("原版长风衣 · 红围巾 · 斜挎包"),TEXT("海军呢大衣 · 黄铜排扣 · 软呢帽"),TEXT("绗缝夹克 · 灯芯绒领 · 针织帽"),TEXT("酒红拼袖 · 牛仔裤 · 鸭舌帽"),TEXT("琥珀色雨衣 · 折叠帽兜 · 卷口包"),TEXT("白青骑行衫 · 流线头盔 · 护腿裤"),TEXT("炭黑机能服 · 荧光分割 · 腰包")};
    static const TCHAR* const Times[]={TEXT("晨雾"),TEXT("晴日"),TEXT("雨后阴天"),TEXT("落日"),TEXT("蓝调时刻"),TEXT("夜雨")};
    static const TCHAR* const TimesEN[]={TEXT("MORNING MIST"),TEXT("CLEAR DAY"),TEXT("AFTER RAIN"),TEXT("GOLDEN HOUR"),TEXT("BLUE HOUR"),TEXT("RAIN AT NIGHT")};
    static constexpr uint32 Glint[]={0xBAD4D7,0xE8C17B,0xA2B6BD,0xED9562,0x7C9FD8,0x66759B};
    static void Cut(APlayerController* PC)
    {
        if(PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
}
ThamesStay96::EPlace AThamesWalker::FindPlace96() const
{
    using namespace ThamesStay96;
    if(bWaiting||bFlying||bCamera||bTour||Cycling()||bInAir||Stay96.Open()||RidingMetro()||Resting())return EPlace::None;
    if(FMath::Abs(Feet.X-Street.P.X)>4850.||FMath::Abs(Feet.Y-Street.P.Y)>1680.)return EPlace::None;
    const FVector Aim=FRotator(0.,Look.Yaw,0.).Vector();
    double Best=-1000.;
    EPlace Place=EPlace::None;
    auto Test=[&](EPlace Action,const FSpot& Spot,double Radius,double ThresholdCos,double Weight=.0)
    {
        if(FMath::Abs(Feet.Z-Spot.P.Z)>41.)return;
        const double L=FVector::DistSquared2D(Feet,Spot.P);
        if(L>Radius*Radius)return;
        const double Dot=Aim|Forward(Spot);
        if(Dot<ThresholdCos)return;
        const double Score=Dot*1.17-L/(Radius*Radius)+Weight;
        if(Score>Best){Best=Score;Place=Action;}
    };
    if(Upstairs(Feet))
    {
        Test(EPlace::Down,Return,146.,.06,.12);
        Test(EPlace::Change,Wardrobe,148.,-.075);
        Test(EPlace::Rest,Bed,148.,-.09);
        Test(EPlace::Record,Desk,149.,.026);
        Test(EPlace::Lookout,Window,96.,.17);
        Test(EPlace::Tea,Kitchen,147.,-.06);
    }
    else if(Lobby(Feet))
    {
        Test(EPlace::Leave,Threshold,191.,.025);
        Test(EPlace::Up,ThamesStay96::Lift,229.,-.01,.16);
        Test(EPlace::Welcome,Counter,183.,-.041);
    }
    else Test(EPlace::Enter,Street,271.,-.07);
    return Place;
}
FString AThamesWalker::HomeHint96() const
{
    using namespace ThamesStay96;
    switch(FindPlace96())
    {
        case EPlace::Enter:return TEXT("E    进入 iQ Vega    ·    公寓大堂");
        case EPlace::Leave:return TEXT("E    走出大堂    ·    Miles Street");
        case EPlace::Up:return TEXT("E    乘电梯回家    ·    26 层");
        case EPlace::Down:return TEXT("E    乘电梯下楼    ·    大堂");
        case EPlace::Welcome:return TEXT("E    查看接待处留言");
        case EPlace::Change:return TEXT("E    穿衣镜    ·    外观与衣柜");
        case EPlace::Rest:return TEXT("E    床边小憩    ·    选择醒来时的天色");
        case EPlace::Record:return TEXT("E    翻开摄影手记");
        case EPlace::Lookout:return TEXT("E    凭窗远眺");
        case EPlace::Tea:return TEXT("E    坐下喝茶");
        default:return FString();
    }
}
void AThamesWalker::HomeTransfer96(const ThamesStay96::FSpot& To,const TCHAR* Caption,double Pitch)
{
    Stay96.Fallback={Feet,Look.Yaw};
    bFlying=bCamera=bTour=false;
    Look=FRotator(Pitch,To.Yaw,0.);
    Preload(To.P,true);
    Stay96.bTransfer=true;
    Notify(Caption,2.5f);
}
bool AThamesWalker::HomeUse96()
{
    using namespace ThamesStay96;
    const EPlace Place=FindPlace96();
    if(Place==EPlace::None)return false;
    THAMES_EVENT96(Display,TEXT("THAMES_STAY96 use=%d where=%s yaw=%.2f"),int32(Place),*Feet.ToString(),Look.Yaw);
    switch(Place)
    {
        case EPlace::Enter:HomeTransfer96(Hall,TEXT("iQ Vega    ·    穿过大堂，在电梯前按 E"));break;
        case EPlace::Leave:HomeTransfer96({Street.P,Threshold.Yaw},TEXT("Miles Street    /    Vauxhall"));break;
        case EPlace::Up:HomeTransfer96(Studio,TEXT("26 层    ·    靠近家具按 E 互动"),-8.);break;
        case EPlace::Down:HomeTransfer96({ThamesStay96::Lift.P,Threshold.Yaw},TEXT("大堂    ·    面向玻璃门按 E 出门"));break;
        case EPlace::Welcome:Notify(TEXT("前台留言    /    26 层的钥匙已放好，房间里的书桌上有一册摄影手记。"),5.f);break;
        case EPlace::Change:BeginStay96(EPanel::Coats);break;
        case EPlace::Rest:BeginStay96(EPanel::Clock);break;
        case EPlace::Record:OpenBook96();break;
        case EPlace::Lookout:BeginStay96(EPanel::Window);break;
        case EPlace::Tea:BeginStay96(EPanel::Tea);break;
        default:break;
    }
    return true;
}
void AThamesWalker::BeginStay96(ThamesStay96::EPanel Page)
{
    using namespace ThamesStay96;
    auto& St=Stay96;
    if(St.Open())return;
    if(Page==EPanel::Coats&&!Options.bClassic103){BeginFitting102(Cast<APlayerController>(Controller),false,true);return;}
    St.Before=Look;St.BeforeFov=Fov;St.Shift=LensShift;
    St.Time=St.Orbit=St.Pitch=0.f;
    St.Sheet106=St.Row106=0;St.Back106=false;St.Choice=0;St.Panel=Page;St.Original=Options.Coat96;
    if(St.Paper100()){UI.Begin();UI.Deferred=0;PointerMode(Cast<APlayerController>(Controller),true);}
    if(Page==EPanel::Coats)St.Choice=St.Original;
    else if(Page==EPanel::Clock)
    {
        for(int32 i=0;i<6;++i)if(Skies[i]==Options.Weather)St.Choice=(i+1)%6;
    }
    Speed=TravelDirection=FVector::ZeroVector;LatchedSpeed=0;LensShift=FVector2D::ZeroVector;
    HintTime=IntroTime=0;
    Cut(Cast<APlayerController>(Controller));
}
void AThamesWalker::EndStay96(bool Save)
{
    using namespace ThamesStay96;
    auto& St=Stay96;
    if(!St.Open())return;
    if(St.BikeSheet106())Garage102.Release();
    if(St.Panel==EPanel::Garage)LeaveGarage102(Save);
    if(Loaded106!=INDEX_NONE){Chart106=nullptr;Loaded106=INDEX_NONE;}
    Look=St.Before;Fov=St.BeforeFov;LensShift=St.Shift;
    if(St.Mirror())
    {
        Options.Coat96=Save?St.Choice:St.Original;
        if(Save&&Options.Coat96>0&&!Life.Looks99[Options.Coat96-1].IsValid()){
            Save=false;Options.Coat96=St.Original;Notify(TEXT("服装尚未就绪，保留原先装束"));
        }
        if(Save){Options.Write();Notify(FString::Printf(TEXT("已穿上    /    %s"),Palettes[Options.Coat96]));}
        THAMES_EVENT96(Display,TEXT("THAMES_STAY96 coat=%d save=%d material=%d applied=%d"),Options.Coat96,int32(Save),int32(Life.Worn96==Options.Coat96),Life.Worn96);
    }
    if(St.Panel==EPanel::Clock&&Save)
    {
        SetWeather(Skies[St.Choice]);FadeTime=.43f;
        THAMES_EVENT96(Display,TEXT("THAMES_STAY96 rest sky=%d"),Skies[St.Choice]);
    }
    if(St.Paper100()){PointerMode(Cast<APlayerController>(Controller),false);UI.Begin();UI.Deferred=0;}
    St.Panel=EPanel::None;
    bFirst=true;FollowArm=325;
    Cut(Cast<APlayerController>(Controller));
}
void AThamesWalker::StayKeys96(APlayerController* PC,float Delta)
{
    using namespace ThamesStay96;
    auto& St=Stay96;
    // Pointer actions follow the keyboard state machine, including race confirmations.
    FKey Intent;
    if(St.Paper100()){
        using namespace ThamesUI;
        SampleInterface(PC);
        int Code=UI.Deferred;UI.Deferred=0;
        if(PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))Code=UI.Hover;
        if(PC->WasInputKeyJustPressed(EKeys::RightMouseButton))Code=ClosePage;
        if(Code==ClosePage)Intent=EKeys::Escape;
        if(Code==ConfirmPage)Intent=EKeys::Enter;
        if(St.Panel==EPanel::Garage){GarageKeys102(PC,Delta,Code);return;}
        if(St.Panel==EPanel::Ride){
            if(Ride96.Active()){
                if(Code==RetryGate)Intent=EKeys::R;
                if(Code==RestartRide)Intent=EKeys::Z;
                if(Code==LeaveRide){
                    EndStay96(false);Speed=Ride96.PauseSpeed99;
                    StopCircuit96(true);return;
                }
            }else{
                if(!St.Sheet106&&Code>=CourseAt&&Code<CourseAt+ThamesCircuit96::RaceCount98()){
                    St.Choice=Code-CourseAt;
                    if(ThamesCircuit96::Tour98(St.Choice).Sprint&&Ride96.Format>1)Ride96.Format=1;
                    return;
                }
                if(St.Sheet106==1&&Code>=LineAt&&Code<LineAt+3){
                    const int Pick=Code-LineAt;
                    if(Pick<2||!ThamesCircuit96::Tour98(St.Choice).Sprint)Ride96.Format=Pick;
                    return;
                }
                if(St.Sheet106==2){
                    if(Code>=GiftAt&&Code<GiftAt+ThamesCircuit96::LootCount99){
                        if(!Ride96.Items107())return;
                        St.Row106=4;
                        Ride96.Opening=ThamesCircuit96::EGift98(Code-GiftAt+1);return;
                    }
                    if(Code==SwatchAt+12||Code==SwatchAt+13||Code==SwatchAt+15){
                        St.Row106=3;
                        Ride96.bKit107=Code==SwatchAt+15?!Ride96.bKit107:Code==SwatchAt+13;
                        return;
                    }
                    if(Code>=SwatchAt&&Code<SwatchAt+12){
                        const int Value=(Code-SwatchAt)%4;
                        St.Row106=(Code-SwatchAt)/4;
                        if(!St.Row106&&Value<=2&&int(Ride96.Style)!=Value){
                            Ride96.Style=LondonRide::Mode(Value);Ride96.bAssist=Value!=int(LondonRide::Mode::Manual);
                        }
                        if(St.Row106==1)Ride96.bAssist=Value&&Ride96.Style!=LondonRide::Mode::Manual;
                        if(St.Row106==2&&Value<=2)Ride96.Guide102=Value;
                        return;
                    }
                }
                if(St.BikeSheet106()){
                    auto& G=Garage102;
                    if(Code>=WorkshopAt&&Code<WorkshopAt+ThamesCycles102::Count){
                        St.Bike106=Code-WorkshopAt;
                        Ride96.Chassis99=St.Bike106;Ride96.Ratio102=G.Slots[St.Bike106].Ratio;
                        Ride96.Refresh(Ephemeral96());return;
                    }
                    if(Code==Spin102&&UI.bCursor){G.Drag=UI.Pointer;G.bDrag=true;}
                    if(!PC->IsInputKeyDown(EKeys::LeftMouseButton)||!UI.bCursor)G.bDrag=false;
                    if(G.bDrag){
                        const auto Diff=UI.Pointer-G.Drag;G.Drag=UI.Pointer;
                        G.Aim-=Diff.X*.43;G.Tilt=FMath::Clamp(G.Tilt-Diff.Y*.12,-3.,24.);
                    }
                    G.Aim+=Delta*104.*(int(PC->IsInputKeyDown(EKeys::Period))-int(PC->IsInputKeyDown(EKeys::Comma)));
                }
                if(Code==SwitchStyle)Intent=EKeys::Z;
                if(Code==SwitchAssist)Intent=EKeys::T;
                if(Code==SwitchFormat)Intent=EKeys::G;
                if(Code==RoadPaint102)Intent=EKeys::H;
                if(Code==PageNext)Intent=St.Sheet106==2?EKeys::X:EKeys::D;
                if(Code==PageLast)Intent=EKeys::A;
            }
            if(!Ride96.Active()&&PC->WasInputKeyJustPressed(EKeys::M)){EndStay96(false);ShowPlan(PC,true);return;}
            RideKeys96(PC,Intent);return;
        }else if(St.Panel==EPanel::Book){
            if(Code==ClosePage&&bEnlarged96){bEnlarged96=false;return;}
            if(Code>=SheetAt&&Code<SheetAt+Album96.Num()){St.Choice=Code-SheetAt;bEnlarged96=false;BookPreview96();return;}
            if(Code==GuidePage)Intent=EKeys::E;
            if(Code==GoPage)Intent=EKeys::G;
            if(Code==EnlargePage)Intent=EKeys::R;
            if(Code==PageNext)Intent=St.Sheet106==2?EKeys::X:EKeys::D;
            if(Code==PageLast)Intent=EKeys::A;
        }else if(Code>=DayAt&&Code<DayAt+6){St.Choice=Code-DayAt;return;}
    }
    auto Press=[PC,Intent](FKey K){return K==Intent||PC->WasInputKeyJustPressed(K);};
    if(St.Panel==EPanel::Book&&bEnlarged96&&(Press(EKeys::Escape)||Press(EKeys::BackSpace))){bEnlarged96=false;return;}
    if(Press(EKeys::Escape)||Press(EKeys::BackSpace)||Press(EKeys::M))
    {
        EndStay96(false);if(Press(EKeys::M))ShowPlan(PC,true);return;
    }
    if(St.Panel==EPanel::Book){BookKeys96(PC,Intent);return;}
    if(Press(EKeys::F7)){TakePhoto96();return;}
    if(Press(EKeys::E)||Press(EKeys::Enter)||Press(EKeys::SpaceBar))
    {EndStay96(true);return;}
    if(St.Panel==EPanel::Clock||St.Mirror())
    {
        const int Step=(Press(EKeys::D)||Press(EKeys::Right)||Press(EKeys::MouseScrollDown))-
                       (Press(EKeys::A)||Press(EKeys::Left)||Press(EKeys::MouseScrollUp));
        if(Step!=0)
        {
            const int Count=St.Mirror()?int(UE_ARRAY_COUNT(Palettes)):6;
            St.Choice=(St.Choice+Step+Count)%Count;
            if(St.Mirror())Options.Coat96=St.Choice;
        }
        if(St.Mirror())
        {
            float X=0.f,Y=0.f;PC->GetInputMouseDelta(X,Y);
            St.Orbit=FMath::UnwindDegrees(St.Orbit+.31f*X+Delta*93.f*(PC->IsInputKeyDown(EKeys::W)-PC->IsInputKeyDown(EKeys::S)));
        }
        return;
    }
    float X=0.f,Y=0.f;PC->GetInputMouseDelta(X,Y);
    const bool bSeat=St.Panel==EPanel::Tea;
    const float Range=bSeat?92.f:54.f;
    St.Orbit=FMath::Clamp(St.Orbit+X*.092f+Delta*45.f*(PC->IsInputKeyDown(EKeys::D)-PC->IsInputKeyDown(EKeys::A)),-Range,Range);
    St.Pitch=FMath::Clamp(St.Pitch+Y*.092f+Delta*38.f*(PC->IsInputKeyDown(EKeys::W)-PC->IsInputKeyDown(EKeys::S)),-56.f,44.f);
    if(Press(EKeys::MouseScrollUp)||Press(EKeys::Up))St.Choice=FMath::Min(4,St.Choice+1);
    if(Press(EKeys::MouseScrollDown)||Press(EKeys::Down))St.Choice=FMath::Max(0,St.Choice-1);
}
void AThamesWalker::StayView96(float Delta)
{
    using namespace ThamesStay96;
    auto& St=Stay96;St.Time+=Delta;
    switch(St.Panel)
    {
        case EPanel::Garage:ShowGarage102(Delta);break;
        case EPanel::Ride:
            if(St.BikeSheet106()){
                auto& G=Garage102;
                if(!UI.bReduced100&&!G.bDrag)G.Aim+=Delta*5.8;
                ShowGarage102(Delta);
            }
            break;
        case EPanel::Coats:
        {
            CameraPosition=Room(-.869,3.391,1.189);
            Look=(Room(1.734,3.501,.962)-CameraPosition).Rotation();Fov=74.f;
            break;
        }
        case EPanel::Window:
            CameraPosition=Room(1.173,.695,1.64);
            Look=FRotator(-9.+St.Pitch,Studio.Yaw+St.Orbit,0.);
            Fov=75.f-St.Choice*13.f;break;
        case EPanel::Tea:
            CameraPosition=Room(-2.068,3.111,1.276+.004*FMath::Sin(St.Time*1.68f));
            Look=FRotator(-22.+St.Pitch,Studio.Yaw+9.5+St.Orbit,0.);
            Fov=88.f-St.Choice*13.f;break;
        case EPanel::Clock:
            CameraPosition=Room(-.336,2.803,1.369);
            Look=(Room(1.836,1.926,.878)-CameraPosition).Rotation();Fov=71.f;
            break;
        default:break;
    }
}
void AThamesHUD::DrawStay96(AThamesWalker& P,FThamesInk& D)
{
    using namespace ThamesStay96;
    const auto& St=P.Stay96;
    if(St.Panel==EPanel::Garage){P.PaintGarage102(D);return;}
    if(St.Panel==EPanel::Book){P.DrawBook96(D);return;}
    if(St.Panel==EPanel::Ride){DrawCourse96(P,D,true);return;}
    namespace Ship=ThamesPress100;
    const double Mid=D.X*.5;
    if(St.Mirror())
    {
        const double L=58.,G=D.Y*.5-328.;
        const int C=St.Choice;
        const bool Ready=C==0||P.Life.Looks99[C-1].IsValid();
        D.Veil(Ship::Deep,.81f,750.);
        D.Box(L-24,G-26,372,724,Ship::Deep,.896f);
        D.Box(L-24,G-26,372,5,Swatch[C]);
        D.Print(TEXT("沃克斯豪尔    /    26 层"),L,G+16,15.7,Ship::Water);
        D.Print(TEXT("衣橱"),L,G+70,36,Ship::Parchment,0,true);
        Ship::Figures(D,FString::Printf(TEXT("%02d"),C+1),L+255,G+70,27,Ship::Gold);
        D.Print(TEXT("/ 07"),L+319,G+75,16,Ship::Cold,2);
        Ship::Thread(D,L,G+111,320,Ship::Line);
        // Tailor's fabric cards with woven selvedges; the original outfit remains marked while previewing.
        for(int J=0;J<int(UE_ARRAY_COUNT(Palettes));++J)
        {
            const bool Current=C==J;
            const double A=G+149+J*50.;
            if(Current){
                D.Box(L-10,A-23,342,46,Ship::Parchment);
                D.Box(L-10,A-23,4,46,Ship::Gold);
            }
            D.Box(L+3,A-14,47,28,Swatch[J]);
            for(int I=0;I<8;I++)D.Line(L+5+5.8*I,A+10,L+8+5.8*I,A+10,Ship::Milk,1.15,.72);
            D.Line(L+8,A-14,L+8,A+14,Ship::Deep,2,.23);
            D.Print(Palettes[J],L+70,A,19,Current?Ship::Deep:Ship::Milk,0,Current);
            if(J==St.Original)D.Print(TEXT("原装束"),L+315,A,14,Current?Ship::Teal:Ship::Water,2);
            else if(Current)Ship::Mark(D,L+306,A,6,Ship::DarkText);
        }
        D.Print(Ready?Fabrics[C]:TEXT("衣物尚未就绪，保留原装束"),L,G+507,16.6,Ready?Ship::Gold:Ship::Coral,0,false,false,321);
        Ship::Thread(D,L,G+546,320,Ship::Line);
        Ship::Foot(D,L,G+581,TEXT("A D"),TEXT("试穿"));Ship::Foot(D,L+154,G+581,TEXT("W S"),TEXT("转身"));
        Ship::Foot(D,L,G+625,TEXT("E"),TEXT("穿上"));Ship::Foot(D,L+154,G+625,TEXT("Esc"),TEXT("取消"));
        D.Print(TEXT("也可以移动鼠标转身"),L,G+667,14.2,Ship::Cold);
    }
    else if(St.Panel==EPanel::Clock)
    {
        const double G=D.Y-227.,L=Mid-459.;
        D.Box(L-23,G-27,964,224,Ship::Deep,.966f);
        D.Print(TEXT("想在什么天气醒来？"),L,G+12,22,Ship::Parchment,0,true);
        Ship::Foot(D,L+540,G+12,TEXT("A D"),TEXT("选择"));Ship::Foot(D,L+686,G+12,TEXT("E"),TEXT("确认"));
        Ship::Foot(D,L+806,G+12,TEXT("Esc"),TEXT("取消"));
        D.Hit(ThamesUI::ConfirmPage,L+677,G-7,104,39);
        D.Hit(ThamesUI::ClosePage,L+801,G-7,112,39);
        for(int J=0;J<6;++J)
        {
            const double A=L+153*J+76.5;
            const bool On=J==St.Choice;
            D.Hit(ThamesUI::DayAt+J,A-76,G+50,152,124);
            if(D.Hot(ThamesUI::DayAt+J))D.Box(A-76,G+174,152,3,Ship::Gold);
            D.Box(A-76,G+50,152,3,Glint[J]);
            if(On)D.Box(A-76,G+53,152,121,Ship::Parchment);
            Ship::Pictogram(D,A,G+82,Skies[J],1.07,On?Ship::Teal:Glint[J]);
            D.Print(Times[J],A,G+120,18.2,On?Ship::Navy:Ship::Parchment,1,On);
            D.Print(TimesEN[J],A,G+147,12.8,On?Ship::DarkText:Ship::Cold,1,false,false,137);
        }
    }
    else
    {
        const double Y=D.Y-64.;
        D.Box(Mid-338,Y-25,676,50,Ship::Deep,.90f);
        D.Box(Mid-338,Y-25,5,50,Ship::Water);
        D.Print(St.Panel==EPanel::Window?TEXT("26 楼    窗边景致"):TEXT("26 楼    茶歇"),Mid-310,Y,17.6,Ship::Gold,0,true);
        D.Print(P.HintTime>0?P.Hint:TEXT("鼠标环顾     滚轮变焦     F7  拍照     E  离开"),Mid+310,Y,16,Ship::Parchment,2,false,false,431.f);
    }
}
