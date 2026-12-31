#include "ThamesPress100.h"
#include "ThamesMetro.h"
#include "ThamesStreetGlass104.h"
#include "Misc/DateTime.h"

namespace ThamesPocket
{
    static constexpr uint32 Dark=0xF4F5FA,Sea=0xE4E9F5,Stone=0x15253E,Cloud=0x596982,
        Rose=0xD94845,Lamp=0x225FCE,Blue=0x1486BF,Green=0x16785C,Rule=0xC3CCDD,
        BlackGlass=0x101727,RedInk=0xB12D45,SeaInk=0x2B539E,Milk104=0xFFFFFF;
    static FString Gap104(double m)
    {
        return m<1000.?FString::Printf(TEXT("%.0f m"),m):FString::Printf(TEXT("%.2f km"),m*.001);
    }
    static FString Year104(int n){return n>0?FString::FromInt(n):FString(TEXT("—"));}
    struct FGlass
    {
        FThamesInk& D;
        double X,Y;
        const FHandset& B;
        UTexture2D* Art;
        void T(const FString& Text,double x,double y,double h,uint32 c=Stone,int k=0,bool bold=false,double w=0.)const
        {D.Print(Text,X+x,Y+y,h,c,k,bold,false,w);}
        void Box(double x,double y,double w,double h,uint32 c,float alpha=1)const
        {D.Box(X+x,Y+y,w,h,c,alpha);}
        void Area(double x,double y,double w,double h,double r,uint32 c,float alpha=1)const
        {D.Round(X+x,Y+y,w,h,r,c,alpha);}
        void Spot(double x,double y,double r,uint32 c,float a=1)const
        {D.Dot(X+x,Y+y,r,c,a);}
        void Pen(double x,double y,double u,double v,uint32 c,double w=2.,float a=1.f)const
        {D.Line(X+x,Y+y,X+u,Y+v,c,w,a);}
        void Hit(int code,double x,double y,double w,double h)const
        {D.Hit(code,X+x,Y+y,w,h);}
        bool Over(int k)const{return D.U.Hover==k;}
        void Key(int code,const FString& text,double x,double y,double w,uint32 ink=Stone,uint32 paper=Sea)const
        {
            const bool Hot=Over(code);
            Area(x,y-21,w,42,19,Hot?0x1646A4:paper);
            T(text,x+w*.5,y,16,Hot?Milk104:ink,1,true,w-12.);
            Hit(code,x,y-22,w,44);
        }
        void Tex(double l,double t,double w,double h,double u,double v,double du,double dv,float alpha=1.f)const
        {
            if(Art)D.Sheet.DrawTexture(Art,(X+l)*D.S,(Y+t)*D.S,w*D.S,h*D.S,(u+.5)/1600.,(v+.5)/1600.,(du-1.)/1600.,(dv-1.)/1600.,FLinearColor(1,1,1,alpha),BLEND_Translucent);
        }
        void Icon(int id,double x,double y,double size)const
        {
            if(Art)Tex(x-.5*size,y-.5*size,size,size,800+192*(id%4),192*(id/4),192,192);
            else{
                Spot(x,y,size*.41,Milk104,.17f);
                T(FString::FromInt((id+1)%10),x,y,size*.38,Milk104,1,true);
            }
        }
        void Banner(int a,const FString& title,const FString& note)const
        {
            if(Art)Tex(18,132,360,80,804,604+a*164,720,160);
            else Area(18,132,360,80,18,Stone);
            T(title,38,159,21,Milk104,0,true,210);
            T(note,38,188,14.7,Milk104,0,false,210);
        }
        void Head(const TCHAR* Name,const TCHAR* Label)const
        {
            Pen(38,86,28,96,Lamp,2.9);Pen(28,96,38,106,Lamp,2.9);Hit(Back,11,69,43,49);
            T(Name,57,96,25,Stone,0,true,181.);
            T(Label,370,97,13.2,Cloud,2,true,127.);
        }
        void Leaf(int nr,int n,const FString& word,double y=606.)const
        {
            Key(Prev,TEXT("‹"),22,y,54);
            Key(Next,TEXT("›"),320,y,54);
            T(FString::Printf(TEXT("%02d   /   %02d"),nr,n),198,y-9,18.,Stone,1,true);
            T(word,198,y+14,14.2,Cloud,1,false,229.);
        }
        void Roller(UTexture2D* Pic,double l,double t,double w,double h,uint32 c,bool street=false)const
        {
            if(!Pic){
                const bool PendingRead=street?B.Local.Reading:B.Decode||B.Listing;
                T(PendingRead?TEXT("正在读取照片…"):TEXT("没有可用的照片"),l+w*.5,t+h*.5,17,c,1);
                return;
            }
            const double scale=FMath::Min(w/Pic->GetSizeX(),h/Pic->GetSizeY());
            const double a=Pic->GetSizeX()*scale,b=Pic->GetSizeY()*scale;
            D.Sheet.DrawTexture(Pic,(X+l+.5*(w-a))*D.S,(Y+t+.5*(h-b))*D.S,a*D.S,b*D.S,0,0,1,1,FLinearColor::White,BLEND_Opaque);
        }
        void Header(bool Desk,const FString& Clock,bool Riding,bool At,const FString& NextTitle)const
        {
            Area(-14,-8,427,827,58,0x040D25,.16);Area(-9,-6,417,814,53,0x030817,.36);
            for(int i=0;i<3;++i)Area(-12,140+i*77,7,i?61:35,3,0xB4BCC8);
            Area(400,200,6,88,3,0xADB9CB);
            Area(-9,-9,414,814,53,0x697481);Area(-8,-8,412,812,52,0xE5E9EF);
            Area(-6.5,-6.5,409,809,51,0x10141A);
            Area(0,0,396,796,44,Desk?0x263958:Dark);
            if(Desk)Tex(0,0,396,796,0,0,792,1592);
            const uint32 ink=Desk?Milk104:Stone;
            T(Clock,34,27,16.,ink,0,true,70.);
            Area(142,11,112,31,16,0x07090E);
            Spot(237,26,6.2,0x131926);Spot(237,26,3.6,0x1D2A45);Spot(236,25,1.,0x54739B);
            if(Riding){Spot(160,26,4,At?0xFFB865:0x62D2FF);T(NextTitle,196,26.,12,Milk104,1,true,63);}
            for(int j=0;j<4;++j)Area(277+j*5.8,29-3*j,4,4+3*j,1,ink);
            T(TEXT("5G"),315,27,12,ink,1,true);
            Area(334,20,26,14,4,ink,.45);Area(336,22,21,10,3,ink);Area(361,24,2,6,1,ink,.68);
        }
        void Footer(bool Desk)const
        {
            const uint32 Shade=Desk?Milk104:Cloud;
            T(Desk?TEXT("方向键选择"):TEXT("‹   返回"),30,748,15.3,Shade,0,true);
            T(Desk?TEXT("回车打开"):TEXT("主屏幕"),198,748,15.3,Shade,1,true);
            T(TEXT("O    收起"),365,748,15.3,Shade,2,true);
            if(!Desk){Hit(Back,14,720,107,53);Hit(Home,125,720,145,70);}
            Hit(Stow,280,720,105,53);
            Area(142,777,112,5,3,Shade,.92);
        }
        #include "ThamesSleeve107.inl"
        void Desktop(const FString& Place,const FString& Sky,const FString& Calendar,bool Tube,int Done)const
        {
            T(Calendar,198,79,18.,Milk104,1,true,319);
            T(Place,198,121,31.,0x172C4B,1,true,347.);
            Widget107();
            Area(23,251,350,42,21,0x112240,.64);
            Spot(45,272,5,Tube?0x69E2F1:0xFFC287);
            T(Sky,61,272,15.3,Milk104,0,true,139);
            T(Tube?TEXT("查看行程   ›"):FString::Printf(TEXT("已识景  %d / %d   ›"),B.Local.Seen.Num(),PlaceCount104),350,272,15.,Milk104,2,true,141);
            Hit(Apps+(Tube?2:9),23,251,350,42);
            static const TCHAR* Titles[]={TEXT("相机"),TEXT("相册"),TEXT("地铁"),TEXT("附近"),TEXT("寻景手记"),TEXT("换乘信差"),TEXT("识景"),TEXT("街头对对碰"),TEXT("叠叠方块"),TEXT("伦敦图集"),TEXT("地图"),TEXT("收藏")};
            const bool Hovered=D.U.Hover>=Apps&&D.U.Hover<Apps+12;
            for(int k=0;k<12;++k){
                const int app=Desk104[k];
                const bool On=Hovered?Over(Apps+app):B.HomeAt==app;
                const double cx=63.+(k%4)*90.,cy=k<4?352.:k<8?469.:628.;
                if(k==8){
                    Area(15,576,366,119,34,0xE0EAFF,.17);
                    Area(28,577,340,1.,.5,0xEFF8FF,.12);
                }
                const double scale=On?74.:68.;
                if(On)Area(cx-38.5,cy-38.5,77,77,22,Milk104,.95);
                Area(cx-31,cy-26,62,60,16,BlackGlass,.29);
                Icon(app,cx,cy,scale);
                if(app==4&&Done>0){
                    Spot(cx+26,cy-25,10.5,0xEB4741);
                    T(FString::FromInt(Done),cx+26,cy-25,13,Milk104,1,true);
                }
                T(Titles[app],cx,cy+51,app==7?14.5:15.4,Milk104,1,true,87);
                Hit(Apps+app,cx-42,cy-42,84,108);
            }
            T(TEXT("1  相机      7  识景      0  图集      M  地图"),198,715,13.5,0xCDDDF8,1,false,330.);
        }
    };
}
void AThamesWalker::PocketPaint100(FThamesInk& D)
{
    namespace PH=ThamesPocket;
    using EA=ThamesPocket::EApp;
    using namespace ThamesPocket;
    const auto& H=Pocket100;
    using TrainStep=FThamesMetro::EStep;
    using TrainRun=FThamesMetro::ERun;
    const bool InTube=RidingMetro();
    const bool Car=InTube&&Metro->Step==TrainStep::Car;
    const bool At=Car&&(Metro->Run==TrainRun::Opening||Metro->Run==TrainRun::At);
    const bool Moving=Car&&Metro->Run==TrainRun::Road;
    const int Current=InTube?StopID(Metro->Hub,Metro->Stop):-1;
    const int Soon=Moving?StopID(Metro->Hub,Metro->Stop+Metro->Direction):Current;
    const TCHAR* LineName=InTube?(Metro->Hub?TEXT("区域线"):TEXT("维多利亚线")):TEXT("LONDON");

    int SavedCount=0;
    for(const auto& Leaf:H.Cards)SavedCount+=Leaf.Ready?1:0;
    auto Counts=[](int n){int a=0;while(n){a+=n&1;n>>=1;}return a;};
    const auto& Local=H.Local;
    const FGlass All{D,0.,0.,H,PocketArt104.Get()};
    const uint32 Snow=0xFAFCFF,Sun=0xFFD571;
    const auto Now=FDateTime::Now();
    const FString ClockText=Now.ToString(TEXT("%H:%M"));
    const double Mid=D.X*.5,MidY=D.Y*.5;
    auto TravelBar=[&](const FGlass& G,double Left,double Top){
        if(!InTube)return;
        const uint32 Ink=At?BlackGlass:Snow;
        G.Area(Left,Top,360,39,19,At?Sun:BlackGlass,.957);
        G.Spot(Left+21,Top+19.5,5.7,At?Ink:Metro->Hub?0x62DEA2:0x59C4FF);
        G.T(FString(Moving?TEXT("下一站   "):At?TEXT("到站   "):TEXT(""))+StopName(Soon),Left+38,Top+19.5,16.7,Ink,0,true,173.);
        G.T(At?TEXT("E  下车   ›"):Metro->Timing(),Left+339,Top+19.5,15.7,Ink,2,true,126.);
        if(!H.Lens())G.Hit(At?PH::Stand:PH::Apps+2,Left,Top,360,39);
    };
    auto Notice=[&](double x,double y){
        if(H.Message<=0.||H.Suspend)return;
        All.Area(x-184,y-21,368,42,21,BlackGlass,.92);
        All.T(H.Caption,x,y,16.5,Snow,1,true,336.);
    };
    if(H.Lens()){
        const bool ScanNow=H.App==EA::Scan;
        const auto* Target=Scene104(Local.Aim.Guide);
        const uint32 Focus=Target?0x76EBDA:Sun;
        const double UIBase=D.Y-68.,w=D.X-124.,h=D.Y-182.;
        if(Local.Lines){
            for(int Sign:{-1,1}){
                All.Pen(Mid+w*Sign/6.,MidY-h*.5,Mid+w*Sign/6.,MidY+h*.5,Snow,1,.36);
                All.Pen(Mid-w*.5,MidY+h*Sign/6.,Mid+w*.5,MidY+h*Sign/6.,Snow,1,.36);
            }
        }
        for(int i:{-1,1})for(int j:{-1,1}){
            const double cx=Mid+i*w*.5,cy=MidY+j*h*.5;
            All.Pen(cx,cy,cx-20*i,cy,Snow,2,.56);All.Pen(cx,cy,cx,cy-20*j,Snow,2,.56);
            const double u=Mid+i*(ScanNow?183:34),v=MidY+j*(ScanNow?120:26);
            All.Pen(u,v,u-(ScanNow?37:14)*i,v,Focus,2.1,.95);
            All.Pen(u,v,u,v-(ScanNow?37:14)*j,Focus,2.1,.95);
        }
        All.Spot(Mid,MidY,2.2,Snow);
        if(ScanNow){
            if(!D.U.bReduced100){
                const double ScanY=MidY+107.*FMath::Sin(3.6*H.Time);
                All.Pen(Mid-171,ScanY,Mid+171,ScanY,Focus,1.25,.63f);
            }
            All.Area(Mid-187,MidY+147,374,55,19,BlackGlass,.81);
            All.T(Target?FString(Target->Name)+TEXT("    ·    ")+Gap104(Local.Aim.Distance):
                RidingMetro()?TEXT("出站后可识景"):TEXT("将地标放入取景框"),Mid,MidY+172,19,Snow,1,true,334.);
            if(Target)All.Area(Mid-155,MidY+195,310*Local.Auto,3,1.5,Focus);
        }
        All.Area(51,31,238,42,21,BlackGlass,.73);
        All.Icon(ScanNow?6:0,76,52,31);
        All.T(ScanNow?TEXT("识景   /   LONDON"):TEXT("相机   /   PHOTO"),101,52,16.5,Snow,0,true,174.);
        All.Area(D.X-346,31,293,42,21,BlackGlass,.73);
        All.T(ScanNow?TEXT("G    网格       Q    返回相机"):FString::Printf(TEXT("G    网格 %s       R    定时 %s"),Local.Lines?TEXT("开"):TEXT("关"),
            Local.Delay==0?TEXT("关"):Local.Delay==3?TEXT("3s"):TEXT("5s")),D.X-199,52,16.,Snow,1,true);
        if(InTube)TravelBar(All,Mid-180,32.);
        else{
            const int i=PocketLens100();
            if(H.Cards.IsValidIndex(i)){
                All.Area(Mid-170,32,340,39,20,BlackGlass,.82);
                All.T(FString(TEXT("寻景   ·   "))+H.Cards[i].ZH,Mid,52,17,Sun,1,true,312);
            }
        }
        All.Area(Mid-137,UIBase-112,274,44,22,BlackGlass,.74);
        static const double Values[]={.7,1.,2.,3.};
        static const TCHAR* Letter[]={TEXT("0.7"),TEXT("1×"),TEXT("2×"),TEXT("3×")};
        const double Magnify=LensPower104(GoalFov);
        for(int i=0;i<4;++i){
            const bool Here=FMath::Abs(Magnify-Values[i])<.064;
            const double t=Mid-109+i*51;
            if(Here)All.Spot(t,UIBase-90,18.5,Milk104,.22);
            All.T(Letter[i],t,UIBase-90,16.3,Here?Sun:Snow,1,true);
        }
        All.Pen(Mid+67,UIBase-101,Mid+67,UIBase-79,Snow,1,.53f);
        All.T(FString::Printf(TEXT("%.1f×"),Magnify),Mid+100,UIBase-90,17.,Sun,1,true);
        All.Area(Mid-322,UIBase-27,644,54,27,BlackGlass,.75);
        All.T(ScanNow?TEXT("Q   相机       滚轮   变焦"):TEXT("Q   识景       滚轮   变焦"),Mid-67,UIBase,17.3,Snow,2,true);
        All.T(ScanNow?TEXT("左键   实景       F7   拍照"):TEXT("左键   拍照       A   相册"),Mid+67,UIBase,17.3,Snow,0,true);
        All.Spot(Mid,UIBase,40,Snow);
        All.Spot(Mid,UIBase,37,BlackGlass);
        All.Spot(Mid,UIBase,H.Pulse>0.?28.:33.,ScanNow?Focus:Snow);
        if(ScanNow){All.Spot(Mid,UIBase,12,BlackGlass);All.Spot(Mid,UIBase,7,Focus);}
        All.Area(D.X-244,UIBase-20,191,40,20,BlackGlass,.71);
        All.T(TEXT("Esc   返回     O   收起"),D.X-148,UIBase,16.2,Snow,1,true);
        if(!ScanNow&&Target){
            All.Area(52,UIBase-20,301,40,20,BlackGlass,.75);
            All.T(FString(TEXT("实景   ·   "))+Target->Name,202.,UIBase,15.5,Snow,1,true,270.);
        }
        if(Local.DelayUntil>0.){
            All.Spot(Mid,MidY,52,BlackGlass,.67f);
            All.T(FString::FromInt(FMath::Max(1,FMath::CeilToInt(Local.DelayUntil-H.Time))),Mid,MidY,56.,Sun,1,true);
        }
        if(H.Pulse>0&&!UI.bReduced100)All.Box(0.,0.,D.X,D.Y,Snow,.17*H.Pulse/.19);
        Notice(Mid,UIBase-152.);
        return;
    }
    if(H.App==EA::Full||H.App==EA::Print){
        All.Box(0.,0.,D.X,D.Y,0x070B11,.988);
        const bool Street=H.App==EA::Print;
        const auto* R=Street?Scene104(Local.Selected):nullptr;
        All.Roller(Street?PocketStreetPhoto104.Get():PocketPhoto100.Get(),83,74,D.X-166,D.Y-179,Snow,Street);
        All.Key(PH::Prev,TEXT("‹"),16,MidY,51,Snow,0x24344A);
        All.Key(PH::Next,TEXT("›"),D.X-67,MidY,51,Snow,0x24344A);
        All.Key(PH::Back,TEXT("‹    返回"),31,D.Y-52,120,Snow,0x24344A);
        All.T(Street?TEXT("伦敦实景   /   ON LOCATION"):TEXT("我的相册   /   CAMERA ROLL"),38,40,17.6,Snow,0,true);
        if(R){
            All.T(FString(R->Name)+TEXT("     ·     ")+R->English,Mid,D.Y-70,20.,Snow,1,true,D.X-420.);
            All.T(FString::Printf(TEXT("%s    /    %s     ·     Wikimedia Commons     № %d"),R->Artist,R->Licence,R->Commons),Mid,D.Y-38,15.4,0xC8D3DE,1,false,D.X-430.);
            All.Key(PH::Go,TEXT("Q   识景"),D.X-157,D.Y-52,119,Snow,0x24344A);
        }else if(H.Reel.IsValidIndex(H.Item)){
            All.T(H.Notes.FindRef(H.Reel[H.Item]),Mid,D.Y-52,20,Snow,1,true,D.X-485.);
            All.T(FString::Printf(TEXT("%d   /   %d"),H.Item+1,H.Reel.Num()),D.X-55,D.Y-52,18,Snow,2,true);
        }
        TravelBar(All,Mid-180,19.);
        Notice(Mid,D.Y-134.);
        return;
    }
    const double Slide=UI.bReduced100?0.:1.-ThamesPress100::Curve(H.Time/.205);
    const double L=D.X-465.+Slide*38.,Y=D.Y-870.+Slide*855.;
    const FGlass P{D,L,Y,H,PocketArt104.Get()};
    const bool Desk=H.App==EA::Dial;
    P.Header(Desk,ClockText,InTube,At,StopName(Soon));
    if(Desk){
        const auto Here=ThamesPress100::Nearby(MapPosition());
        static const TCHAR* Days[]={TEXT("一"),TEXT("二"),TEXT("三"),TEXT("四"),TEXT("五"),TEXT("六"),TEXT("日")};
        const FString Day=FString::Printf(TEXT("%d 月 %d 日   星期%s"),Now.GetMonth(),Now.GetDay(),Days[int(Now.GetDayOfWeek())%7]);
        P.Desktop(InTube?FString(StopName(Soon)):Here.Name,InTube?FString(LineName):SkyTitle(),Day,InTube,SavedCount);
    }
    else if(H.App==EA::Music){
        P.Records107(Options.Audio==2||Options.RadioVolume107<=0,Cycling());
    }
    else if(H.App==EA::Album){
        P.Head(TEXT("相册"),TEXT("CAMERA  ROLL"));
        if(!H.Reel.IsValidIndex(H.Item)){
            P.Icon(1,198,297,91);
            P.T(H.Listing?TEXT("正在打开相册…"):TEXT("还没有照片"),198,387,24,Stone,1,true);
            P.T(TEXT("用手机快门或 F7 拍下第一张照片"),198,431,16.,Cloud,1);
            P.Key(PH::Shoot,TEXT("打开相机"),98,530,200,Snow,Lamp);
        }else{
            const auto& File=H.Reel[H.Item];
            int Page=-1;for(int k=0;k<H.Cards.Num();++k)if(H.Cards[k].Print==File)Page=k;
            const FString When=File.Len()>27?File.Mid(7,10)+TEXT("     ")+File.Mid(18,8).Replace(TEXT("-"),TEXT(":")):TEXT("LONDON");
            const auto Note=H.Notes.FindRef(File);
            P.T(Note.IsEmpty()?Page<0?TEXT("伦敦随拍"):H.Cards[Page].ZH:Note,23,155,21.,Stone,0,true,349.);
            P.T(When,24,191,15.,Cloud,0,true);
            P.Roller(PocketPhoto100,18,222,360,255,Cloud);
            P.Hit(PH::Select,18,222,360,255);
            if(const int* Id=Local.Exif.Find(File);Id&&Scene104(*Id)){
                P.Icon(9,41,527,42.);
                P.T(FString(TEXT("查看实景   ·   "))+Scene104(*Id)->Name,72,526,17.,Lamp,0,true,242.);
                P.T(TEXT("L    ›"),369,526,17,Lamp,2,true);
                P.Hit(PH::Link104,18,498,360,58);
            }else P.T(Page<0?TEXT("自由摄影"):FString(TEXT("已收入手记   ·   "))+H.Cards[Page].ZH,198,525,16.,Page<0?Cloud:Lamp,1,true);
            P.Leaf(H.Item+1,H.Reel.Num(),TEXT("滚轮翻页   ·   点按放大"));
            P.Key(Page<0?PH::Shoot:PH::Go,Page<0?TEXT("F7    相机"):TEXT("G    打开手记"),23,674,167);
            P.Key(PH::Select,TEXT("回车    放大"),206,674,167,Dark,Lamp);
        }
    }
    else if(H.App==EA::Archive){
        P.Head(Local.Stamps?TEXT("我的足迹"):Local.ReturnTo==1?TEXT("识景"):TEXT("伦敦图集"),TEXT(""));
        P.T(Local.Stamps?FString(TEXT("G    全部实景   ›")):FString::Printf(TEXT("G    足迹  %d / %d   ›"),Local.Seen.Num(),int(UE_ARRAY_COUNT(PH::StreetPhotos104))),371,97,15.2,Lamp,2,true,165.);
        P.Hit(PH::Collect104,201,76,177,42);
        if(const auto* Found=Scene104(Local.Selected)){
            const auto& V=*Found;
            const bool InList=UI.Stars.Contains(V.Id);
            const bool Collected=Local.Seen.Contains(V.Id);
            P.T(V.Name,22,151,25,Stone,0,true,279.);
            P.T(Gap104(V.From(MapPosition())),373,153,16,Lamp,2,true,67.);
            P.T(V.English,23,185,15.6,Cloud,0,true,346.);
            P.Roller(PocketStreetPhoto104,18,208,360,239,Cloud,true);
            P.Hit(PH::Select,18,208,360,239);
            P.T(FString::Printf(TEXT("实景摄影    %s    %s"),*Year104(V.Year),V.Artist),22,470,14.4,Cloud,0,false,248.);
            P.T(TEXT("I   署名   ›"),374,470,14.5,Lamp,2,true);
            P.Hit(PH::Author104,274,449,105,43);
            const FString HintText(V.Detail);
            // Keep a short annotation in one line, otherwise break at a clause.
            // No dangling full stop in the second line of the Chinese city guide.
            int Wrap104=HintText.Len();
            if(Wrap104>20){
                const int Full104=HintText.Len();
                Wrap104=FMath::Min(Full104-6,19);
                int BestCost104=MAX_int32;
                for(int At104=FMath::Max(6,Full104-20);At104<=FMath::Min(20,Full104-5);++At104){
                    if(FCString::Strchr(TEXT("。；，、）！：？》”"),HintText[At104]))continue;
                    const int Cost104=FMath::Abs(2*At104-Full104)+(FCString::Strchr(TEXT("，。、；：！？"),HintText[At104-1])?0:23);
                    if(Cost104<BestCost104){Wrap104=At104;BestCost104=Cost104;}
                }
            }
            P.T(HintText.Left(Wrap104),22,512,16.7,Stone,0,false,352.);
            if(Wrap104<HintText.Len())P.T(HintText.Mid(Wrap104),22,539,16.7,Stone,0,false,352.);
            P.Leaf(Local.Order.IndexOfByKey(V.Id)+1,Local.Order.Num(),Local.Stamps?TEXT("按发现顺序    ·    点按放大"):Collected?TEXT("已识景    ·    点按放大"):TEXT("按距离排列    ·    点按放大"),598.);
            P.Key(PH::Go,TEXT("Q   识景"),21,672,98);
            P.Key(PH::Map,TEXT("R   地图"),128,672,97);
            P.Key(PH::Pin,InList?TEXT("F   取消收藏"):TEXT("F   收藏"),233,672,142,Dark,InList?Rose:Lamp);
            if(Local.Credits){
                D.U.Hot.Reset();
                P.Area(5,58,386,663,28,Dark);
                P.Icon(9,57,116,70);
                P.T(TEXT("摄影署名"),110,109,25.,Stone,0,true);
                P.T(FString::Printf(TEXT("照片  %03d     ·     %s"),V.Id,*Year104(V.Year)),109,141,15,Cloud,0,true);
                P.T(V.Name,25,222,24.,Stone,0,true,347);
                P.T(V.Artist,25,269,20.,Stone,0,false,344);
                P.T(V.Licence,25,310,17.,Lamp,0,true,345);
                P.T(TEXT("Wikimedia Commons"),25,372,18.,Stone,0,true);
                P.T(FString::Printf(TEXT("commons.wikimedia.org/?curid=%d"),V.Commons),25,408,15.8,Cloud,0,false,346);
                P.T(TEXT("完整署名和许可见 Content / Atlas100"),25,499,16.,Cloud);
                P.T(TEXT("Photographs104.html"),25,534,18.,Stone,0,true);
                P.T(TEXT("实拍年份与游戏中的街景可能不同。"),25,579,15.6,Cloud);
                P.Key(PH::Author104,TEXT("返回照片"),23,665,350,Dark,Lamp);
            }
        }
    }
    else if(H.App==EA::Places){
        P.Head(H.StarOnly?TEXT("收藏"):TEXT("附近"),TEXT("CITY  GUIDE"));
        P.Banner(2,H.StarOnly?TEXT("喜欢的地方"):TEXT("步行探索"),FString::Printf(TEXT("%d 处    ·    直线距离"),H.Stops.Num()));
        if(H.Stops.IsValidIndex(H.Place)){
            const int Start=FMath::Clamp(H.Place-2,0,FMath::Max(H.Stops.Num()-5,0));
            for(int j=0;j<5&&Start+j<H.Stops.Num();++j){
                const int PointID=H.Stops[Start+j];
                const bool Star=UI.Stars.Contains(PointID),On=H.Place==Start+j,Hover=UI.Hover==PH::Rows+Start+j;
                const double Dm=FVector::Dist2D(Where(PointID),MapPosition())*.01,t=253+j*54;
                if(On||Hover)P.Area(17,t-25,362,50,14,On?0xDAE8FF:Sea);
                if(const auto* Entry=Scene104(PointID)){
                    P.Icon(9,42,t,30);
                    if(Local.Seen.Contains(Entry->Id))P.Spot(52,t+9,4,0x26A771);
                }else P.Icon(Star?11:3,42,t,29);
                P.T(PlaceTitle(PointID),66,t,17.1,On?Lamp:Stone,0,true,211.);
                if(Star)P.Spot(289,t,4,Rose);
                P.T(Gap104(Dm),364,t,14.6,On?Lamp:Cloud,2,true,67.);
                P.Hit(PH::Rows+Start+j,17,t-25,362,50);
            }
            const bool HasPhoto=Scene104(H.Stops[H.Place])!=nullptr;
            P.Key(PH::Reroll,H.StarOnly?TEXT("G   看附近"):FString::Printf(TEXT("G   收藏 %d"),UI.Stars.Num()),22,537,165);
            if(HasPhoto)P.Key(PH::Link104,TEXT("L    实景照"),205,537,168);
            else P.T(TEXT("暂无实景照"),286,537,15.5,Cloud,1);
            P.Leaf(H.Place+1,H.Stops.Num(),TEXT("按方向键或滚轮切换"),604.);
            P.Key(PH::Map,TEXT("R    地图定位"),22,674,167);
            P.Key(PH::Pin,UI.Stars.Contains(H.Stops[H.Place])?TEXT("F    取消收藏"):TEXT("F    加入收藏"),206,674,167,Dark,Lamp);
        }else{
            P.Icon(11,198,340,95);
            P.T(TEXT("还没有收藏"),198,425,24,Stone,1,true);
            P.Key(PH::Reroll,TEXT("查看附近的地点"),85,515,226,Dark,Lamp);
        }
    }
    else if(H.App==EA::Story){
        P.Head(TEXT("寻景手记"),TEXT("FIELD  NOTES"));
        if(H.Cards.IsValidIndex(H.Site)){
            const auto& Card=H.Cards[H.Site];
            P.Banner(1,Card.ZH,FString::Printf(TEXT("已拍   %d / %d"),SavedCount,H.Cards.Num()));
            P.T(Card.EN,24,242,17.6,Stone,0,true,348.);
            if(Card.Ready){
                P.Roller(PocketPhoto100,22,273,352,184,Cloud);
                P.Hit(PH::Go,22,273,352,184);
            }else{
                P.Area(22,273,352,183,16,0x122A4A);
                const auto Goal=ThamesPress100::Nearby(Card.P);
                ThamesPress100::Thames(D,L+49,Y+297,297,&Goal,1.f);
                P.T(Goal.Name,47,427,16.4,Snow,0,true,217.);
                P.T(Gap104(FVector::Dist2D(Card.P,MapPosition())*.01),352,427,16.4,Sun,2,true);
            }
            P.T(Card.Story.Left(18),23,502,17.2,Stone,0,false,352.);
            P.T(Card.Story.Mid(18),23,530,17.2,Stone,0,false,352.);
            const bool On=Watching96==H.Site;
            P.Leaf(H.Site+1,H.Cards.Num(),Card.Ready?TEXT("已收录"):On?TEXT("正在指引"):TEXT("待拍摄"));
            P.Key(Card.Ready?PH::Go:PH::Shoot,Card.Ready?TEXT("G    查看原图"):TEXT("打开相机"),23,674,167);
            P.Key(PH::Select,On?TEXT("F    取消指引"):TEXT("F    开始寻景"),206,674,167,Dark,Lamp);
        }
    }
    else if(H.App==EA::Train)
    {
        P.Head(TEXT("地铁行程"),TEXT("ON   THE   LINE"));
        const bool Reverse=InTube&&((Metro->Hub==1)!=(Metro->Direction<0));
        const TCHAR* Aim=Moving?TEXT("下一站"):At?TEXT("本站"):Car?TEXT("出发站"):InTube?TEXT("车站"):TEXT("沿线五站");
        P.Banner(0,InTube?FString(LineName):FString(TEXT("伦敦地铁")),Aim);
        P.T(InTube?StopName(Soon):TEXT("沿河换乘"),23,249,28,Stone,0,true,225.);
        P.T(InTube?Metro->Timing():TEXT("维多利亚站换乘"),372,247,17.5,Lamp,2,true,140.);
        P.Pen(62,317,62,441,Blue,8);
        P.Pen(62,441,62,565,Green,8);
        P.T(TEXT("维多利亚线"),369,349,16.,Blue,2,true);
        P.T(TEXT("区域线"),369,520,16.,Green,2,true);
        P.T(TEXT("换乘"),369,441,15.7,Cloud,2,true);
        for(int k=0;k<5;++k)
        {
            const double t=317+62*k;
            const bool On=k==Soon;
            P.Spot(62,t,k==2?14.:10.,k==2?Stone:k<2?Blue:Green);
            P.Spot(62,t,k==2?10.:5.5,Dark);
            if(On)P.Spot(62,t,5.,Lamp);
            P.T(StopName(k),98,t-10,19.,On?Lamp:Stone,0,true);
            P.T(StopEN(k),98,t+13.3,14.8,On?Lamp:Cloud,0,false,177.);
        }
        if(Car)
        {
            const double Q=Metro->Hub?4.-Metro->Progress():Metro->Progress();
            P.Spot(62,317+62*Q,9.,Dark);
            P.Spot(62,317+62*Q,6.,Lamp);
            P.T(Reverse?TEXT("↑"):TEXT("↓"),29,317+62*Q,21.,Lamp,1,true);
        }
        if(InTube)
        {
            P.T(Car?(Metro->Seated?TEXT("已就座"):TEXT("车厢内")):TEXT("地铁站内"),24,607,15.,Cloud);
            P.T(Car?TEXT("车门开启时可按 E 下车"):TEXT("O  收起手机后继续步行"),371,607,15.,Cloud,2);
            P.Key(PH::Branch,FString::Printf(TEXT("T    行车  ×%d"),Metro->RideSpeed),23,661,167);
            P.Key(At?PH::Stand:PH::Go,At?TEXT("E   下车"):TEXT("回车    线路图"),206,661,167,Dark,Lamp);
        }
        else if(Metro&&H.Gate>=0&&H.Gate<2)
        {
            const double Dist=FVector::Dist2D(Feet,Metro->Hubs[H.Gate].Gate.Place(0.,-2.15,0.));
            P.T(FString::Printf(TEXT("%s   ·   闸机直线距离 %.0f m"),StopName(4*H.Gate),Dist*.01),198,614,15.4,Cloud,1,false,350.);
            P.Key(PH::Prev,TEXT("‹"),23,661,52);
            P.Key(PH::Next,TEXT("›"),321,661,52);
            P.Key(PH::Go,H.RailGoal==H.Gate?TEXT("回车    取消指引"):TEXT("回车    指引到闸机"),85,661,226,Dark,Lamp);
        }
        else P.T(TEXT("暂时没有可用站口"),198,657,16.3,Cloud,1);
    }
    else if(H.App==EA::Post)
    {
        const auto& Run=H.Run;
        const auto& Card=Run.Card();
        const bool Good=Run.Won(),Stuck=!Good&&Run.Next(Run.Here(),1)==Run.Here();
        P.Head(TEXT("换乘信差"),TEXT("RIVER   POST"));
        P.T(FString::Printf(TEXT("沿河邮局    ·    已投递 %d 封"),Counts(Run.Completed)),23,148,16.,RedInk,0,true);
        if(H.Help)
        {
            P.T(TEXT("怎样投递一封信"),23,215,25.,Lamp,0,true);
            const TCHAR* BodyText[]={TEXT("每张车票决定这一程要坐几站。"),TEXT("在同一条线上，可以向前或向后。"),
                TEXT("蓝、绿两线只在维多利亚换乘。"),TEXT("换线之前，必须先在这里下车。"),
                TEXT("途经不算盖章，停靠小圆印才算。"),TEXT("用完最后一张票时要刚好到终点。"),
                TEXT("点站名或按 1 到 5 选站。"),TEXT("方向键切换，按回车乘车。"),TEXT("G 提示，退格撤销，R 重来。")};
            for(int k=0;k<9;++k)P.T(BodyText[k],24,273.+36.*k+(k/2)*9.,17.,k<6?Stone:Green,0,false,350.);
            P.Key(PH::Options,TEXT("回车    继续投递"),23,661,350,Dark,Lamp);
        }
        else
        {
            P.T(FString::Printf(TEXT("第 %02d 封     /     %02d"),Run.Number+1,ThamesPost100::Count),22,198,16.1,Cloud,0,true);
            P.T(TEXT("H    玩法   ?"),370,198,15.7,UI.Hover==PH::Options?Lamp:Green,2,true);
            P.Hit(PH::Options,255,175,122,45);
            P.Area(19,222,358,89,8,Stone);
            for(int k=0;k<8;++k)
            {
                P.Spot(19,227+k*11,2.6,Dark);P.Spot(377,227+k*11,2.6,Dark);
            }
            P.T(FString::Printf(TEXT("%s   →   %s"),StopName(Card.From),StopName(Card.To)),36,246,18.6,Dark,0,true,327.);
            FString Goal=TEXT("盖章");
            for(int k=0;k<5;++k)if(Card.Collect&(1<<k))Goal+=FString(TEXT("   "))+StopName(k)+((Run.Marks()&(1<<k))?TEXT(" ✓"):TEXT(""));
            P.T(Goal,36,282,15.8,0xFFC480,0,true,320.);
            P.Pen(66,349,66,436,Blue,6);
            P.Pen(66,436,66,523,Green,6);
            for(int k=0;k<5;++k)
            {
                const double t=349.+k*43.5;
                const bool NextStop=Run.Allowed(k),On=NextStop&&(H.To==k||UI.Hover==PH::Rows+k);
                const bool Collect=Card.Collect&(1<<k),Start=k==Run.Here();
                if(On)P.Area(84,t-19,288,38,8,Lamp);
                if(Start)P.Spot(66,t,12.,Lamp);
                P.Spot(66,t,8.,k==2?Stone:k<2?Blue:Green);P.Spot(66,t,4.5,Start?Lamp:Dark);
                P.T(FString::FromInt(k+1),25,t,15.4,NextStop?Lamp:Cloud,0,true);
                P.T(StopName(k),96,t,17.5,On?Dark:Start?Lamp:NextStop?Stone:Cloud,0,true,139.);
                const TCHAR* Action=Start?TEXT("在此"):Collect?((Run.Marks()&(1<<k))?TEXT("已盖章"):TEXT("取印")):
                    Card.To==k?TEXT("终点"):NextStop?TEXT("可到"):TEXT("");
                P.T(Action,331,t,15.1,On?Dark:Start||Collect?Lamp:Cloud,2,true);
                if(NextStop){P.T(TEXT("›"),352,t-1,22,On?Dark:Lamp,1,true);P.Hit(PH::Rows+k,11,t-20,365,40);}
            }
            P.T(TEXT("车票"),23,580,16.2,Stone,0,true);
            for(int k=0;k<Card.Legs;++k)
            {
                const double x=75.+k*43.;
                const auto Ground=k<Run.Used?Rule:k==Run.Used?Lamp:Sea;
                P.Area(x,560,37,39,5.,Ground);
                P.T(FString::Printf(TEXT("%d站"),Card.Fare(k)),x+18.5,580,13.7,k==Run.Used?Dark:Stone,1,true);
                if(k<Run.Used)P.Pen(x+4,592,x+32,568,Cloud,1.6,.89);
            }
            P.T(Good?TEXT("投递成功   ·   邮戳已收入邮册"):Stuck?TEXT("这条路走不通，退一站试试"):
                TEXT("选站 1 – 5    ·    回车乘车    ·    R 重来"),198,623,15.3,Good||Stuck?Lamp:Cloud,1,true,349.);
            P.Key(PH::Reroll,TEXT("退一站"),23,668,102);
            P.Key(PH::Hint,TEXT("G   提示"),135,668,101);
            P.Key(Good?PH::Select:Stuck?PH::Send:PH::Select,Good?TEXT("下一封"):Stuck?TEXT("重来"):TEXT("乘车"),246,668,127,Dark,Lamp);
        }
    }
    else if(H.App==EA::Pairs){
        const auto& J=Local.Pairs;
        P.Head(TEXT("街头对对碰"),TEXT("PAIRS"));
        P.Banner(3,FString::Printf(TEXT("配对  %d / 6"),Counts(J.Done)/2),J.Record>0?FString::Printf(TEXT("最佳   %d 轮"),J.Record):FString(TEXT("找到六对相同图案")));
        P.T(J.Won()?TEXT("全部配对成功"):FString::Printf(TEXT("第 %d 轮"),J.Turns+1),22,249,19.,Stone,0,true);
        P.T(FString::Printf(TEXT("已翻开   %d 张"),Counts(J.Done)+(J.One>=0)+(J.Two>=0)),374,249,15.,Cloud,2,true);
        for(int i=0;i<12;++i){
            const double x=22+(i%4)*90,y=279+(i/4)*108;
            const bool Show=J.Open(i),Done=(J.Done&(1<<i))!=0,On=J.Cursor==i||P.Over(PH::Pair104+i);
            if(On)P.Area(x-3,y-3,87,103,17,0x7453CF);
            P.Area(x,y,81,97,14,Done?0xDCEFE9:Show?Milk104:0x504588);
            if(Show)P.Icon(J.Cards[i],x+40.5,y+48.,62.);
            else{
                P.Area(x+7,y+7,67,83,10,0x7569BC);
                P.Icon(7,x+40.5,y+47.,48.);
            }
            if(Done)P.Spot(x+67,y+12,4,0x279678);
            P.Hit(PH::Pair104+i,x-2,y-2,85,101);
        }
        P.T(J.Won()?FString::Printf(TEXT("共 %d 轮    ·    回车再来"),J.Turns):TEXT("方向键选择    ·    回车或点按翻牌"),198,624,16,Cloud,1,true);
        P.Key(PH::Send,TEXT("R    重新发牌"),24,675,348,Dark,0x6554AF);
    }
    else if(H.App==EA::Tiles){
        const auto& J=Local.Tiles;
        P.Head(TEXT("叠叠方块"),TEXT("TILES"));
        P.Banner(5,FString::Printf(TEXT("%d 分"),J.Score),FString::Printf(TEXT("最佳   %d 分"),J.Record));
        const uint32 Tints[]={0xDCE3F0,0xFFFFFF,0xFFE7BB,0xF6B653,0xF98557,0xE65547,0xBE4054,0x8B528C,0x7554B8,0x435BC5,0x286AC9,0x1D9A99,0x12656B};
        P.T(J.Finished?TEXT("没有空位了，试试撤销"):TEXT("方向键移动，同数相遇就合并"),198,241,16.,Cloud,1,true);
        for(int i=0;i<16;++i){
            const double x=29+(i%4)*86,y=270+(i/4)*86;
            const int K=J.Board[i];
            const double Pop=J.Born==i&&!UI.bReduced100?FMath::Clamp(double(J.Pop)*54.,0.,8.):0.;
            P.Area(x+Pop,y+Pop,80-2*Pop,80-2*Pop,15,Tints[FMath::Min(12,K)]);
            if(K)P.T(FString::FromInt(1<<K),x+40,y+40,31.,K<=3?Stone:Milk104,1,true,67.);
        }
        const TCHAR* Arrow[]={TEXT("←"),TEXT("↑"),TEXT("↓"),TEXT("→")};
        const int Keys[]={0,2,3,1};
        for(int j=0;j<4;++j)P.Key(PH::Arrow104+Keys[j],Arrow[j],24+j*89,641,81,Stone,0xDEE3F1);
        P.Key(PH::Reroll,TEXT("退格    撤销"),24,693,168,J.Undo?Lamp:Cloud);
        P.Key(PH::Send,TEXT("R    新一局"),206,693,165,Dark,0xCA5738);
    }
    if(H.Suspend){
        D.U.Hot.Reset();
        P.Area(2,50,392,670,35,Dark,.963);
        P.Icon(2,198,188,93);
        P.T(TEXT("列车已到站"),198,276,20.,Cloud,1,true);
        P.T(StopName(Current),198,337,36.,Stone,1,true);
        P.T(TEXT("已为你保留这一局，稍后可以继续。"),198,405,16.,Cloud,1);
        P.Key(PH::Stand,TEXT("E    下车"),30,493,157,Snow,RedInk);
        P.Key(PH::Resume,TEXT("回车    继续"),203,493,162,Snow,Lamp);
        P.T(Metro->Timing(),198,564,15,Cloud,1,true);
    }
    if(H.App!=EA::Music||!Cycling())P.Footer(Desk);
    if(InTube)TravelBar(P,18,-62.);
    Notice(L+198,Y+67);
}
