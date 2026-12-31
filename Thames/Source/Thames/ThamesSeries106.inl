        const auto& St106=P.Stay96;
        const int Stage=St106.Sheet106;
        const int Pick=FMath::Clamp(St106.Choice,0,RaceCount98()-1);
        if(Stage!=3)P.SelectChart106(Stage==1?8:Pick);
        const auto& Route=Tour98(Pick);
        const auto& Brief=Brief106(Pick);
        constexpr uint32 Accent=0xFF453D,Quiet=0xA4A6AE;
        const double A=X-736.,L=X-208.,Edge=X+736.,T=Y-449.,W=944.;
        const bool Moving=!D.U.bReduced100;
        const double Now=D.U.Time;
        const double Travel=Moving?FMath::Fmod(Now*.047,1.):0.;
        const double Settle=Moving?1.-FMath::SmoothStep(.04,.44,double(St106.Time)):0.;
        const double Lift=Settle*20.;
        auto Sheet=[&](double At,double Row,double Width,double Height,double U,double V,double UW,double VH,uint32 AtlasTone,float Alpha=1.f){
            if(!P.Chart106)return;
            D.Sheet.DrawTexture(P.Chart106.Get(),At*D.S,Row*D.S,Width*D.S,Height*D.S,
                U/1888.,V/1072.,UW/1888.,VH/1072.,D.Hue(AtlasTone,Alpha));
        };
        auto Flag=[&](double At,double Row,double Size,int Cols,int Rows,float Alpha){
            for(int J=0;J<Rows;++J)for(int K=J%2;K<Cols;K+=2)
                D.Box(At+Size*(K+.31*(Rows-1-J)),Row+J*Size,Size+.28,Size+.32,Porcelain,Alpha);
        };
        const TCHAR* Format106=C.Format==2?TEXT("双圈耐力赛"):C.Format?TEXT("五人竞速"):TEXT("个人计时");
        const int Lap106=C.Rounds(Pick);
        const double Length106=Route.Road.Length*.00001*Lap106;
        auto StageMark=[&](double At,double Row,int Done){
            for(int J=0;J<4;++J){
                D.Box(At+J*26.,Row-1.,22.,3.,J<=Done?Accent:0x55565B);
                if(J==Done)D.Box(At+J*26.,Row-1.,22.*Settle,3.,Porcelain);
            }
        };
        if(Stage!=3||!P.Garage102.Plinth.IsValid()){
            D.Box(0.,0.,D.X,D.Y,0x090A0D,.992f);
            Shade(D,Edge-240,T+105,1480.,870.,Stage==1?.175f:.081f,0xCE1726);
            D.Veil(0x07080A,.72f,545.f,true,true);
        }else{
            D.Veil(0x08090D,.99f,A+716.);D.Veil(0x08090D,.94f,A+654.);
            D.Veil(0x08090D,.85f,T+206.,true);
            D.Veil(0x08090D,.99f,T+282.,true,true);D.Veil(0x08090D,.93f,T+184.,true,true);
        }
        for(int J=0;J<3;++J)D.Line(A+J*10,T+15,A+J*10+10,T-3,Accent,6,1.f-.19f*J);
        Cap(D,TEXT("L O N D O N    /    S K Y L I N E"),A+53,T+6,14,Porcelain,0,true);
        Type(D,FString::Printf(TEXT("%02d"),Stage+1),A+267,T+6,17,Porcelain);
        StageMark(A+309,T+6,Stage);
        const TCHAR* Headings[]={TEXT("选择赛道"),TEXT("比赛模式"),TEXT("骑行设置"),TEXT("选择赛车")};
        Cap(D,Headings[Stage],A-2,T+62+Lift,47,Porcelain,0,true);
        if(!Stage){
        Type(D,FString::Printf(TEXT("%02d"),Pick+1),A+362,T+67,27,Accent);
        Type(D,FString::Printf(TEXT("/ %02d"),RaceCount98()),A+416,T+71,16,Quiet);
        Rule(D,A,T+115.,463.,1.,.4f);
        for(int J=0;J<RaceCount98();++J)
        {
            const double Row=T+159.+J*86.;
            const bool Chosen=J==Pick,Over=D.Hot(Hit::CourseAt+J);
            const auto& Race=Tour98(J);
            const auto& Entry=Brief106(J);
            const uint32 Color=Chosen?Accent:Over?Porcelain:Quiet;
            if(Chosen||Over)
            {
                Shade(D,A+166,Row,666,144,Chosen?.142f:.052f,Color);
                D.Box(A-14,Row-23,3.,46.,Color);
                D.Line(A+451,Row-7,A+458,Row,Color,2);
                D.Line(A+451,Row+7,A+458,Row,Color,2);
            }
            Type(D,FString::Printf(TEXT("%02d"),J+1),A,Row,Chosen?21:17,Color);
            Sheet(A+41,Row-25.,111.,50.,J*236+.5,852.5,235.,105.,Color,Chosen||Over?1.f:.77f);
            Cap(D,Race.Title,A+171,Row-11,Chosen?23:20,Chosen?Accent:Porcelain,0,true,166.);
            Cap(D,Entry.Code,A+172,Row+16,13.4,Color,0,false,161.);
            Cap(D,FString::Printf(TEXT("%.2f km"),Race.Road.Length*.00001),A+418,Row-10,16,Porcelain,2,true,91.);
            for(int K=0;K<5;++K)
                D.Line(A+371+10*K,Row+20,A+375+10*K,Row+11,K<Entry.Grade?Color:0x35373F,5.1f,.94f);
            Rule(D,A,Row+43.,463.,1.,.12f);
            D.Hit(Hit::CourseAt+J,A-22.,Row-43.,502.,86.);
        }
        D.Box(A+492.,T-1.,1.,803.,Porcelain,.135f);
        Cap(D,FString::Printf(TEXT("第 %02d 站    /    %s"),Pick+1,Brief.Code),L,T+6,16.,Accent,0,true);
        Cap(D,Route.Title,L-1,T+62,43.,Porcelain,0,true,365.);
        Cap(D,Route.Area,L+W*.5,T+62,19.,Smoke,1,false,331.);
        Cap(D,Route.Sprint?TEXT("点对点   /   SPRINT"):TEXT("闭环   /   CIRCUIT"),Edge,T+6,15.,Smoke,2,true);
        Cap(D,FString::Printf(TEXT("难度  %d"),Brief.Grade),Edge-119,T+63,18.,Porcelain,2,true);
        for(int K=0;K<5;++K)
            D.Line(Edge-95+K*19.,T+73,Edge-84+K*19.,T+50,K<Brief.Grade?Accent:0x35373F,11.f);
        const double MapY=T+112.;
        if(P.Chart106)
        {
            Sheet(L,MapY,W,426.,0.,0.,1888.,851.7,0xFFFFFF);
            const float* M=P.Projection106;
            const auto Pos=Route.Road.Sample(Travel*Route.Road.Length)*.01;
            const double PX=L+Pos.Y*M[0]+Pos.X*M[1]+Pos.Z*M[2]+M[3];
            const double PY=MapY+Pos.Y*M[4]+Pos.X*M[5]+Pos.Z*M[6]+M[7];
            if(Moving)
            {
                Shade(D,PX,PY,49.,49.,.77f,Accent);
                D.Dot(PX,PY,8.1,0x070809);
                D.Dot(PX,PY,6.2,Porcelain);
                D.Dot(PX,PY,3.9,Accent);
            }
            const double Angle=FMath::Atan2(double(M[1]),-double(M[5]));
            const double NX=FMath::Sin(Angle),NY=-FMath::Cos(Angle);
            const double MX=Edge-28.,MY=MapY+37.;
            for(int Side:{-1,1})
                D.Line(MX+NX*10.,MY+NY*10.,MX-NX*7.+Side*NY*5.,MY-NY*7.-Side*NX*5.,Porcelain,2.f,Side>0?.63f:1.f);
            Cap(D,TEXT("N"),MX+NX*24.,MY+NY*24.,12.4,Porcelain,1,true);
            Sheet(L,T+602.,W,57.,0.,958.5,1888.,113.,0xFFFFFF);
            for(int J=0;J*100000.<Route.Road.Length;++J)
            {
                const double LX=L+W*(J*100000.)/Route.Road.Length;
                D.Box(LX,T+647,1.,18.,Smoke,.29f);
                if(LX<Edge-102.)Cap(D,FString::Printf(TEXT("%d"),J),LX+5,T+663.,11.6,Quiet);
            }
            if(Moving)D.Box(L+W*Travel-1.,T+607.,2.,54.,Porcelain,.9f);
        }
        else
        {
            FCircuit Plan;
            if(Plan.Choose(P.Life,Pick))Chart(D,P.Life,Plan,L,MapY,W,421.);
        }
        auto Legend=[&](double At,const TCHAR* Name,uint32 K,bool Dashed){
            if(!Dashed)D.Box(At,T+552.,24.,3.,K);
            else for(int J=0;J<3;++J)D.Box(At+10.*J,T+552.,6.,3.,K);
            Cap(D,Name,At+35.,T+553.5,14.6,Smoke);
        };
        Legend(L,TEXT("街道"),Porcelain,false);
        Legend(L+106.,TEXT("屋顶与高架"),Brief.Hue,false);
        Legend(L+247.,TEXT("近道"),Sun,true);
        Cap(D,Route.Tip,Edge,T+552.,15.9,Porcelain,2,false,568.);
        Cap(D,FString::Printf(TEXT("最高 %d m"),Brief.Top),Edge,T+664.,12.7,Quiet,2);
        Rule(D,L,T+703.,W,1.,.31f);
        auto Fact106=[&](double At,const TCHAR* Label,FString Value){
            Cap(D,Label,L+At,T+737.,15.,Quiet,0,true);
            Type(D,Value,L+At,T+778.,26.8,Porcelain);
        };
        Fact106(0.,Route.Sprint?TEXT("全程  /  KM"):TEXT("单圈  /  KM"),FString::Printf(TEXT("%.2f"),Route.Road.Length*.00001));
        Fact106(234.,TEXT("弯道"),FString::FromInt(Brief.Turns));
        Fact106(405.,TEXT("近道"),FString::FromInt(Inside99(Pick).Num()));
        Fact106(590.,TEXT("立体路段  /  KM"),FString::Printf(TEXT("%.2f"),Brief.Over*.001));
        Flag(Edge-76.,T+746.,10.,7,4,.46f);
        }else{
            // The selected event becomes the persistent broadcast slug.
            Cap(D,FString::Printf(TEXT("ROUND  %02d     /     %s"),Pick+1,Brief.Code),Edge,T+6,15.,Porcelain,2,true);
            Cap(D,Route.Title,Edge,T+58,28.,Porcelain,2,true,302.);
            if(Stage>1){
                Cap(D,Format106,Edge-175.,T+58,18.,Porcelain,2,true,187.);
                D.Box(Edge-156.,T+47,2.,23.,Accent);
            }
            if(Stage==1){
#include "ThamesFormat106.inl"
            }else if(Stage==2){
#include "ThamesSetup106.inl"
            }else{
#include "ThamesField106.inl"
            }
        }
        Rule(D,A,T+827.,Edge-A,1.5,.38f);
        const bool BackLit=D.Hot(Hit::ClosePage),GoLit=D.Hot(Hit::ConfirmPage);
        Cap(D,TEXT("ESC"),A,T+878.,15.6,BackLit?Accent:Smoke,0,true);
        Cap(D,Stage?TEXT("上一步"):TEXT("返回街区"),A+52,T+878.,18.9,Porcelain,0,BackLit);
        D.Hit(Hit::ClosePage,A-13,T+844.,179.,64.);
        const TCHAR* Help106[]={TEXT("方向键或滚轮选择赛道"),TEXT("方向键选择模式"),C.bKit107?TEXT("↑ ↓ 选择     ← → 调整     Y 关闭道具     X 切换"):TEXT("↑ ↓ 选择     ← → 调整     Y 开启道具赛"),TEXT("方向键选择赛车      拖动旋转车身")};
        Cap(D,Help106[Stage],A+223.,T+878.,16.,Quiet,0,false,500.);
        const TCHAR* Next106[]={TEXT("确认赛道"),TEXT("确认模式"),TEXT("确认设置"),TEXT("进入比赛")};
        const double ActionX=Edge-280.;
        if(GoLit)Shade(D,Edge-152,T+877.,520.,146.,.49f,Accent);
        D.Box(ActionX,T+848.,280.,57.,GoLit?0xFA3027:0xD51828);
        for(int I=0;I<3;++I)Stroke(D,ActionX-31.-I*10,T+905.,ActionX-11.-I*10,T+848.,0xFF3529,5.f,1.f-I*.26f);
        Cap(D,TEXT("ENTER"),ActionX+19,T+877.,14.5,Porcelain,0,true);
        D.Box(ActionX+88.,T+865.,1.,23.,Porcelain,.54f);
        Cap(D,Next106[Stage],ActionX+110.,T+877.,22.,Porcelain,0,true);
        Stamp(D,31,Edge-(GoLit?20.:27.),T+877.,22.,22.,Porcelain);
        D.Hit(Hit::ConfirmPage,ActionX-30.,T+842.,320.,70.);
        if(Moving&&St106.Time<.38f){
            const double Age106=St106.Time;
            const bool Undo106=St106.Back106;
#include "ThamesRibbonCut106.inl"
        }
