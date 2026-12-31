                const int Count106=Route.Sprint?2:3;
                const int Slots106[]={1,Route.Sprint?0:2,0};
                const TCHAR* Labels106[]={TEXT("个人计时"),TEXT("五人竞速"),TEXT("双圈耐力赛")};
                const TCHAR* Types106[]={TEXT("TIME TRIAL"),TEXT("ROAD RACE"),TEXT("ENDURANCE")};
                const TCHAR* Notes106[]={TEXT("独自出发，挑战个人最佳用时。"),TEXT("五人同款车，最先冲线者获胜。"),TEXT("五人同场，第二圈结束时决胜。")};
                Rule(D,A,T+122.,472.,1.,.38f);
                for(int I=0;I<Count106;++I){
                    const int Format=Slots106[I],Action=Hit::LineAt+Format;
                    const bool Selected=Format==C.Format;
                    const double Top106=T+143.+I*174.+Lift*(1.+I*.3);
                    if(Selected||D.Hot(Action)){
                        Shade(D,A+111.,Top106+65.,604.,272.,Selected?.21f:.056f,Accent);
                        D.Box(A-14.,Top106+13.,4.,94.,Selected?Accent:Smoke);
                        Stamp(D,31,A+447.,Top106+48.,22.,22.,Selected?Accent:Smoke);
                    }
                    Type(D,FString::Printf(TEXT("%02d"),I+1),A+3.,Top106+21.,15.,Selected?Accent:Quiet);
                    Cap(D,Types106[Format],A+57,Top106+20.,14.3,Selected?Accent:Quiet,0,true);
                    Cap(D,Labels106[Format],A+55,Top106+59.,Selected?34.:28.,Porcelain,0,true);
                    Cap(D,Notes106[Format],A+56,Top106+105.,17.2,Selected?Porcelain:Smoke);
                    Rule(D,A,Top106+152.,472.,1.,.17f);
                    D.Hit(Action,A-15.,Top106-15.,492.,165.);
                }
                Cap(D,Route.Sprint?TEXT("点对点赛道    /    单程冲线"):TEXT("闭环赛道    /    支持双圈耐力赛"),A,T+765.,17.,Quiet);
                // Cyclists are original vector artwork rasterised into one alpha plate.
                // No full-screen video, post pass or additional scene capture.
                const double Roll106=Moving?FMath::Sin(Now*1.55):0.;
                const double FX=L+20.,FY=T+107.;
                Type(D,FString::Printf(TEXT("%02d"),C.Format?5:1),Edge-45,FY+161,293.,0xFAF9F7,2,.083f,false);
                for(int I=0;I<32;++I){
                    const double Wave=FMath::Fmod(.137*I+(Moving?.29*Now:0.),1.);
                    const double At=FX+109.+(1.-Wave)*630.;
                    const double Row=FY+41.+FMath::Fmod(I*83.,434.);
                    const double Len=51.+FMath::Fmod(I*79.,151.);
                    D.Line(At-Len,Row,At,Row-Len*.177,I%3?0xFF4931:0xFFF6EF,I%5?1.25:3.f,float(.34*FMath::Sin(PI*Wave)));
                }
                auto Athlete106=[&](double At,double Row,double Span,uint32 Color,float Alpha){
                    Sheet(At,Row,Span,Span*.8125,0.,0.,1280.,1040.,Color,Alpha);
                };
                if(C.Format){
                    Athlete106(FX-6.,FY+104.,465.,0xBFBDCC,.41f);
                    Athlete106(FX+105.,FY+54.,545.,0xFAC6C1,.72f);
                    if(C.Format==2)Flag(Edge-127,FY+16.,15.,7,4,.42f);
                }
                Athlete106(Edge-709.+Settle*108.+Roll106*4.,FY-14.+Lift,696.,0xFFFFFF,1.f);
                D.Box(L,T+670.,W,1.,Porcelain,.3f);
                for(int J=0;J<3;++J){
                    const double Left=L+J*309.;
                    const FString Text=J==0?FString::Printf(TEXT("%.2f"),Length106):FString::FromInt(J==1?Lap106:C.Format?5:1);
                    Type(D,Text,Left,T+750.,49.,J?Porcelain:Accent);
                    Cap(D,J==0?TEXT("比赛距离   /   KM"):J==1?TEXT("圈数   /   LAPS"):TEXT("车手   /   GRID"),Left,T+704.,15.,Smoke,0,true);
                }
