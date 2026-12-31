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
            Ribbon(D,A,T+404,TEXT("N"),TEXT("取消"),false,D.Hot(Hit::ClosePage));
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
            Option(0,Hit::ClosePage,TEXT("N"),TEXT("继续骑行"));
            Option(1,Hit::RetryGate,TEXT("R"),TEXT("返回计时点"),C.Phase==EPhase::Run);
            Option(2,Hit::RestartRide,TEXT("Z"),TEXT("重开本场"));
            Option(3,Hit::LeaveRide,TEXT("Esc"),TEXT("退出比赛"));
            Rule(D,A,T+493,503.);
            Cap(D,TEXT("R    切换路线       X    使用道具       S    制动"),A,T+540,17);
            Cap(D,TEXT("空格    起跳       Z    抬轮       Q / E    换挡"),A,T+582,17,Smoke);
        }
        return;
    }
    if(Select)
    {
#include "ThamesSeries106.inl"
        return;
    }
    if(C.Holding106())
    {
#include "ThamesStart106.inl"
        return;
    }
    if(C.Pulse106>0.)
    {
        const float Glow=FMath::SmoothStep(0.,.42,C.Pulse106);
        const double Raise=P.UI.bReduced100?0.:(.94-C.Pulse106)*44.;
        Shade(D,X,184-Raise,438,152,.56f*Glow);
        Cap(D,TEXT("出发"),X,184-Raise,53,0xBAFF95,1,true,300,Glow);
        for(int Side:{-1,1})D.Line(X+Side*85,184-Raise,X+Side*144,184-Raise,0xBAFF95,3,Glow);
    }
    if(C.Phase==EPhase::Arrive)return;
    if(C.Phase==EPhase::Finish){
        const double A=94.,T=Y-280.;
        const auto& Programme=Brief106(C.Course);
        const uint32 Tint=Programme.Hue;
        D.Veil(0x08080C,.955f,1110.f);
        Stamp(D,23,A+23,T,51,51,Tint);
        Cap(D,C.Meta().Title,A+76,T,23,Porcelain,0,true);
        Cap(D,Programme.Code,A+584.,T+2,15.,Smoke,2,true);
        const bool New=C.Eligible&&!C.Format&&C.bNewBest;
        const FString Result=!C.Eligible?FString(TEXT("练习完成")):C.Format?FString::Printf(TEXT("第 %d 名"),C.Place):
            New?FString(TEXT("新的个人纪录")):FString(Medal(C.Course,C.Chassis99,C.Time));
        Cap(D,Result,A,T+90,48,Tint,0,true,460.);
        Type(D,Timer(C.Time),A,T+186,65);
        double First=C.Time;
        for(const auto& Rival:C.Pack)if(Rival.Ended>0.)First=FMath::Min(First,Rival.Ended);
        const FString Detail=C.Format?(C.Place==1?FString(TEXT("率先冲线")):FString::Printf(TEXT("距第一名   +%.2f 秒"),FMath::Max(0.,C.Time-First))):
            FString::Printf(TEXT("金牌目标    %s"),*Timer(Goal99(C.Course,C.Chassis99,0)*.01));
        Cap(D,Detail,A,T+256.,19.,Porcelain,0,true);
        Cap(D,C.Model99(),A+584.,T+256.,17.,Smoke,2,false,300.);
        Rule(D,A,T+296,584);
        auto Data=[&](int I,const TCHAR* Name,const FString& Value)
        {
            const double LX=A+(I%3)*205.;
            const double LY=T+333.+(I/3)*88.;
            Cap(D,Name,LX,LY,15.,Smoke);
            Cap(D,Value,LX,LY+33.,23.,Porcelain,0,true,168.);
        };
        Data(0,TEXT("骑行距离"),FString::Printf(TEXT("%.2f km"),C.Distance*.00001));
        Data(1,TEXT("均速"),FString::Printf(TEXT("%.1f km/h"),.036*C.Distance/FMath::Max(C.Time,.01)));
        Data(2,TEXT("极速"),FString::Printf(TEXT("%.1f km/h"),C.Peak*.036));
        Data(3,TEXT("计时门"),FString::FromInt(C.Count*C.Laps));
        Data(4,TEXT("飞越路段"),FString::FromInt(C.Fx.Roofs));
        Data(5,TEXT("跳台"),FString::FromInt(C.Fx.Pads99));
        Rule(D,A,T+499.,584);
        Ribbon(D,A,T+546.,TEXT("N"),TEXT("返回赛事"),true);
        Ribbon(D,A+336.,T+546.,TEXT("Esc"),TEXT("返回街区"));
        D.Box(A,T+599.,584.*FMath::Clamp(C.Feedback/7.5,0.,1.),1.9,Tint,.79f);
        return;
    }
