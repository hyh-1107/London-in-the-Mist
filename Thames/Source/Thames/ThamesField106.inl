                const int Model106=St106.Bike106;
                const auto& Kit106=ThamesCycles102::Item(Model106);
                const auto& Spec106=LondonRide::Drive::Table102(Model106);
                if(!P.Garage102.Plinth.IsValid()){
                    Stamp(D,Model106<4?44+Model106:77+Model106-4,L+.50*W,T+431.,431.,431.,Porcelain);
                }
                Rule(D,A,T+115.,459.,1.,.43f);
                for(int I=0;I<ThamesCycles102::Count;++I){
                    const double Row=T+158.+I*76.;
                    const int Code=Hit::WorkshopAt+I;
                    const bool Marked=Model106==I;
                    const bool Over=D.Hot(Code);
                    const uint32 Tone=Marked?Accent:Porcelain;
                    if(Marked||Over){
                        Shade(D,A+172.,Row,668.,119.,Marked?.26f:.12f,0xFA1825);
                        D.Box(A-13.,Row-21.,3.6,42.,Tone);
                    }
                    Type(D,FString::Printf(TEXT("%02d"),I+1),A,Row,17.5,Marked?Accent:Smoke);
                    Stamp(D,I<4?44+I:77+I-4,A+83,Row,71.,71.,Tone);
                    Cap(D,ThamesCycles102::Item(I).Name,A+144,Row,Marked?24.:20.,Porcelain,0,Marked||Over,171.);
                    Type(D,FString::Printf(TEXT("%.0f"),LondonRide::Drive::Table102(I).Speed*3.6),A+377,Row,18.,Tone,2);
                    Cap(D,TEXT("KM/H"),A+393.,Row+3.,12.8,Smoke,0,true);
                    Rule(D,A,Row+38.,459.,1.,.17f);
                    D.Hit(Code,A-18.,Row-36.,484.,72.);
                }
                Cap(D,Kit106.Class,L+8.,T+11.,14.9,Porcelain,0,true,346.);
                Cap(D,Kit106.Name,L+5.,T+65.+Lift,42.,Porcelain,0,true,383.);
                D.Hit(Hit::Spin102,L-6,T+110.,960.,545.);
                const double Base106=T+741.;
                Cap(D,C.Format?TEXT("同款竞速   /   全场五人使用同一车型"):TEXT("个人计时   /   独立车型纪录"),A,Base106,17.,Porcelain,0,true,449.);
                Cap(D,FString::Printf(TEXT("%s    ·    %s    ·    %s"),C.StyleLabel(),C.bAssist?TEXT("辅助转向"):TEXT("手动转向"),C.Items107()?Gift98(C.Opening):TEXT("无道具")),A,Base106+42.,16.,Smoke,0,false,442.);
                Cap(D,Kit106.Caption,L+6.,T+695.,19.,Porcelain,0,true,554.);
                if(!C.Format){
                    const FString Target106=Timer(Goal99(Pick,Model106,0)*.01);
                    const FString Best106=C.Best[Pick]>0.?Timer(C.Best[Pick]):FString(TEXT("—"));
                    Cap(D,FString::Printf(TEXT("金牌  %s     最佳  %s"),*Target106,*Best106),Edge,T+695.,16.7,Porcelain,2,true,405.);
                }
                const TCHAR* Metric106[]={TEXT("加速"),TEXT("转向"),TEXT("制动"),TEXT("续航")};
                const double Weight106[]={Spec106.Thrust/1.52,Spec106.Yaw/1.29,Spec106.Brake/14.6,Spec106.Range/1.37};
                for(int J=0;J<4;++J){
                    const double Left=L+6.+240.*J;
                    Cap(D,Metric106[J],Left,T+749.,16.,Porcelain,0,true);
                    D.Box(Left,T+780.,202.,4.,Porcelain,.27f);
                    D.Box(Left,T+780.,202.*Weight106[J]*(1.-Settle),4.,Accent);
                    Type(D,FString::FromInt(FMath::RoundToInt(Weight106[J]*100.)),Left+202.,T+749.,17.,Porcelain,2);
                }
