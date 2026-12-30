    // The ride pause, road book and finish sheet share the scenery and
    // typography. All underlying input targets use these exact design units.
    if(Select&&C.Active())
    {
        const double A=89.,T=Y-305.;
        D.Veil(0x08080A,.96f,982.f);
        Cap(D,TEXT("R I D E    /    P A U S E"),A,T,15,Sun,0,true);
        Cap(D,C.Meta().Title,A,T+66,47,Porcelain,0,true,472);
        Type(D,Timer(C.Time),A,T+143,31);
        Cap(D,C.Model99(),A+239,T+145,19,Smoke);
        Rule(D,A,T+204,503.);
        if(C.PauseAction99){
            const auto N=C.PauseAction99;
            Cap(D,N==1?TEXT("回到上一个计时点？"):N==2?TEXT("重新发车？"):TEXT("退出本场比赛？"),A,T+258,30,Porcelain,0,true);
            Cap(D,N==1?TEXT("加时 3 秒。转为练习，不计个人纪录。"):TEXT("本场成绩不会保存。"),A,T+310,18,Smoke);
            Ribbon(D,A,T+404,TEXT("Esc"),TEXT("取消"),false,D.Hot(Hit::ClosePage));
            Ribbon(D,A+228,T+404,TEXT("Enter"),TEXT("确认"),true);
            D.Hit(Hit::ClosePage,A-10,T+371,202,66);
            D.Hit(Hit::ConfirmPage,A+210,T+371,242,66);
        }else{
            auto Option=[&](int I,int Id,const TCHAR* Key,const TCHAR* Text,bool Able=true){
                const double Row=T+249.+63.*I;
                const bool Over=Able&&(D.Hot(Id)||(!D.U.Hover&&!I));
                if(Over)D.Box(A-21,Row-11,3,22,Sun);
                Cap(D,Text,A,Row,23,Over?Sun:Porcelain,0,Over,368,Able?1.f:.48f);
                Cap(D,Key,A+500,Row,19,Over?Sun:Smoke,2,true,0,Able?1.f:.48f);
                if(Able)D.Hit(Id,A-26,Row-30,544,60);
            };
            Option(0,Hit::ClosePage,TEXT("Esc"),TEXT("继续骑行"));
            Option(1,Hit::RetryGate,TEXT("R"),TEXT("返回计时点"),C.Phase==EPhase::Run);
            Option(2,Hit::RestartRide,TEXT("Z"),TEXT("重开本场"));
            Option(3,Hit::LeaveRide,TEXT("X"),TEXT("退出比赛"));
            Rule(D,A,T+493,503.);
            Cap(D,TEXT("R    切换路线       X    使用道具       S    制动"),A,T+540,17);
            Cap(D,TEXT("空格    起跳       Z    抬轮       Q / E    换挡"),A,T+582,17,Smoke);
        }
        return;
    }
    if(Select)
    {
        const int Pick=P.Stay96.Choice;
        const auto& Guide=Tour98(Pick);
        const int Total=RaceCount98();
        const double A=X-710.,L=X-168.,Edge=X+710.,T=Y-425.;
        const double Width=Edge-L;
        // Neutral optical gradients leave the actual London view continuous.
        D.Box(0,0,D.X,D.Y,0x121216,.483f);
        D.Veil(0x0C0B0F,.824f,D.X*.78f);
        D.Veil(0x111015,.638f,D.X*.65f,false,true);
        D.Veil(0x0A0A0D,.802f,468.f,true,true);
        Cap(D,TEXT("L O N D O N     /     R O A D   S E R I E S"),A,T,15,Sun,0,true);
        Cap(D,TEXT("选择赛事"),A,T+67,53,Porcelain,0,true);
        Type(D,FString::Printf(TEXT("%02d"),Pick+1),A+383,T+70,23,Sun);
        Type(D,FString::Printf(TEXT("/%02d"),Total),A+426,T+72,16,Smoke);
        Rule(D,A,T+132,462);
        const double Pitch=576./FMath::Max(1,Total);
        for(int I=0;I<Total;++I){
            const bool Selected=I==Pick,Hot=D.Hot(Hit::CourseAt+I);
            const auto& Event=Tour98(I);
            const double Row=T+171.+I*Pitch;
            const auto Hue=Selected||Hot?Sun:Porcelain;
            if(Selected)D.Box(A-20,Row-13.,3.,26.,Sun);
            Type(D,FString::Printf(TEXT("%02d"),I+1),A,Row,14.6,Hue,0,Selected||Hot?1.f:.58f);
            Cap(D,Event.Title,A+66,Row,Selected?23.4:20,Hue,0,Selected||Hot,280.);
            const bool Jump=Event.Roof>0.;
            Cap(D,Jump?TEXT("屋顶"):Event.Sprint?TEXT("单程"):Event.Road.Length>140000.?TEXT("长距"):TEXT("环线"),A+460,Row,15.8,Selected?Sun:Smoke,2,false);
            D.Hit(Hit::CourseAt+I,A-26,Row-Pitch*.5,500,Pitch);
        }
        Rule(D,A,T+737,462);
        Ribbon(D,A,T+788,TEXT("A / D"),TEXT("选择赛道"));
        Cap(D,C.Model99(),A+458,T+788,17,Smoke,2);
        D.Box(A+512,T+1,1,803,Porcelain,.17f);
        Cap(D,Guide.Area,L,T,17,Smoke,0,true,579.);
        Cap(D,Guide.Style,Edge,T,16,Sun,2,false,297.);
        Cap(D,Guide.Title,L,T+67,44,Porcelain,0,true,503.);
        const FString Format=C.Format==2?TEXT("耐力赛"):C.Format?TEXT("街区竞速"):TEXT("个人计时赛");
        Cap(D,Format,Edge,T+72,25,Porcelain,2,true);
        FCircuit Layout;
        if(!Layout.Choose(P.Life,Pick)){
            Cap(D,TEXT("暂时无法读取这条路线"),L,T+250,22);
            return;
        }
        Chart(D,P.Life,Layout,L,T+121,Width,309.);
        Cap(D,Guide.Tip,L,T+453,17,Porcelain,0,false,Width);
        Rule(D,L,T+495,Width);
        auto Data=[&](int K,const TCHAR* Name,const FString& Num){
            const double X0=L+K*(Width*.262);
            Cap(D,Name,X0,T+532,15,Smoke,0);
            Cap(D,Num,X0,T+568,23,Porcelain,0,true,185.);
        };
        Data(0,TEXT("全长"),FString::Printf(TEXT("%.2f km"),Layout.Length*.00001));
        Data(1,TEXT("岔路   /   计时点"),FString::Printf(TEXT("%d   /   %d"),Inside99(Pick).Num()+int(Guide.Split()),Layout.Count));
        Data(2,C.Format?TEXT("参赛人数"):TEXT("金牌目标"),C.Format?FString(TEXT("5 人")):Timer(Goal99(Pick,C.Chassis99,0)*.01));
        Data(3,C.Format?TEXT("圈数"):TEXT("个人纪录"),C.Format?FString::FromInt(C.Rounds(Pick)):C.Best[Pick]>0.?Timer(C.Best[Pick]):FString(TEXT("—")));
        Rule(D,L,T+607,Width);
        for(int I=0;I<LootCount99;++I){
            const double N=L+21+(Width-42)*I/(LootCount99-1);
            const auto Kind=EGift98(I+1);
            const bool Chosen=Kind==C.Opening,Point=D.Hot(Hit::GiftAt+I);
            const uint32 Tint=GiftHue99(Kind);
            if(Chosen||Point)Shade(D,N,T+660,107,82,.24f,Tint);
            Badge(D,Kind,N,T+658,Chosen?39:31,Chosen||Point?Tint:Porcelain,Chosen||Point?1.f:.69f);
            if(Chosen)D.Box(N-13,T+689,26,2.6,Tint);
            D.Hit(Hit::GiftAt+I,N-33,T+623,66,73);
        }
        Ribbon(D,L,T+727,TEXT("X"),Gift98(C.Opening),true);
        Cap(D,GiftTip99(C.Opening),Edge,T+727,17,Porcelain,2,false,572.);
        auto Set=[&](double At,double W,int Id,const TCHAR* Key,FString Value){
            const bool Focused=D.Hot(Id);
            Ribbon(D,At,T+789,Key,Value,false,Focused);
            if(Focused)D.Box(At,T+813,W*.71,1.5,Sun);
            D.Hit(Id,At-9,T+761,W,56);
        };
        Set(L,199,Hit::SwitchFormat,TEXT("G"),TEXT("切换赛制"));
        Set(L+211,161,Hit::SwitchStyle,TEXT("Z"),C.StyleLabel());
        if(C.Style!=LondonRide::Mode::Manual)Set(L+384,210,Hit::SwitchAssist,TEXT("T"),C.bAssist?TEXT("辅助转向  开"):TEXT("辅助转向  关"));
        else Cap(D,TEXT("手动转向"),L+384,T+789,17,Smoke);
        Set(Edge-181,185,Hit::RoadPaint102,TEXT("H"),C.GuideName102());
        Rule(D,A,T+836,Edge-A);
        Ribbon(D,A,T+878,TEXT("Esc"),TEXT("返回街区"),false,D.Hot(Hit::ClosePage));
        D.Hit(Hit::ClosePage,A-17,T+845,216,63);
        Cap(D,TEXT("E    前往起点"),Edge-62,T+878,24,D.Hot(Hit::ConfirmPage)?Porcelain:Sun,2,true);
        Stamp(D,31,Edge-17,T+878,26,26,Sun);
        D.Hit(Hit::ConfirmPage,Edge-236,T+844,249,65);
        return;
    }
    if(C.Phase==EPhase::Arrive)return;
    if(C.Phase==EPhase::Finish){
        const double A=94.,T=Y-230.;
        D.Veil(0x08080C,.94f,1035.f);
        Stamp(D,23,A+23,T,56,54,Sun);
        Cap(D,C.Meta().Title,A+78,T,23,Porcelain,0,true);
        const bool New=C.Eligible&&!C.Format&&C.bNewBest;
        Cap(D,C.Format?FString::Printf(TEXT("第 %d 名"),C.Place):!C.Eligible?FString(TEXT("练习完成")):New?FString(TEXT("新的个人纪录")):FString(Medal(C.Course,C.Chassis99,C.Time)),A,T+97,48,Sun,0,true);
        Type(D,Timer(C.Time),A,T+200,68);
        Rule(D,A,T+274,614);
        Cap(D,FString::Printf(TEXT("均速    %.1f km/h         极速    %.1f km/h"),.036*C.Distance/FMath::Max(C.Time,.01),C.Peak*.036),A,T+318,22,Porcelain,0,true);
        Cap(D,FString::Printf(TEXT("拾取    %d       使用    %d       跳台    %d       特技    %d"),C.Fx.Gifts,C.Fx.Spent,C.Fx.Pads99+int(C.Fx.TookOff),C.Fx.Tricks99),A,T+373,18,Smoke);
        Ribbon(D,A,T+468,TEXT("N"),TEXT("返回赛事"),true);
        return;
    }
