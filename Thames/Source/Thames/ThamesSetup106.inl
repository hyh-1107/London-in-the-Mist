                const bool Locked106=C.Style==LondonRide::Mode::Manual;
                const bool HasKit107=C.Items107();
                constexpr int Last107=4;
                const int Row106=FMath::Min(St106.Row106,HasKit107?Last107:3);
                const TCHAR* Keys106[]={TEXT("Z"),TEXT("T"),TEXT("H"),TEXT("Y"),TEXT("X")};
                const TCHAR* Names106[]={TEXT("操控风格"),TEXT("辅助转向"),TEXT("路线指引"),TEXT("比赛规则"),TEXT("起步道具")};
                const TCHAR* Hints106[]={
                    Locked106?TEXT("Q 降挡，E 升挡，自行控制方向。"):C.Style==LondonRide::Mode::Leisure?TEXT("自动换挡，冲刺时体力消耗更低。"):TEXT("自动换挡，也可用 Q 和 E 干预。"),
                    Locked106?TEXT("专业模式下由你控制转向。"):C.bAssist?TEXT("松开转向键，沿赛道修正方向。"):TEXT("自己选择切入点和出弯路线。"),
                    C.Guide102==2?TEXT("全程显示引导线和弯道指示。"):C.Guide102?TEXT("只在接近弯道时显示指引。"):TEXT("关闭地面辅助线。"),HasKit107?TEXT("开放拾取、加速带和起步道具。"):TEXT("关闭起步道具、拾取点和加速带。"),TEXT("出发后按 X 使用。")};
                const TCHAR* Values106[][3]={{TEXT("休闲"),TEXT("运动"),TEXT("专业")},{TEXT("开启"),TEXT("关闭"),TEXT("")},{TEXT("动态路线"),TEXT("仅弯道"),TEXT("关闭")},{TEXT("标准竞速"),TEXT("道具赛"),TEXT("")}};
                const int Current106[]={int(C.Style),C.bAssist?1:0,C.Guide102,int(C.bKit107)};
                Rule(D,A,T+120.,1472.,1.,.34f);
                for(int I=0;I<=Last107;++I){
                    if(I==Last107&&!HasKit107) break;
                    const double R=T+167.+I*96.+Lift*(1.+.13*I);
                    const bool Active=Row106==I;
                    const int Act=I==0?Hit::SwitchStyle:I==1?Hit::SwitchAssist:I==2?Hit::RoadPaint102:(I==Last107?Hit::PageNext:Hit::SwatchAt+15);
                    if(Active||D.Hot(Act))D.Box(A-14.,R-26.,3.5,51.,Accent);
                    Cap(D,Keys106[I],A+5.,R-13.,17.,Active?Accent:Quiet,0,true);
                    Cap(D,Names106[I],A+56.,R-13.,25.5,Porcelain,0,true);
                    Cap(D,Hints106[I],A+56.,R+21.,16.,Quiet);
                    D.Hit(Act,A-19.,R-45.,442.,90.);
                    if(I==Last107)break;
                    const int Size=I==1||I==3?2:3;
                    const double Segment=918./Size;
                    for(int J=0;J<Size;++J){
                        const int Val=(I==1||I==2)?Size-1-J:J;
                        const int Code=Hit::SwatchAt+I*4+Val;
                        const bool Fixed=I==1&&Locked106;
                        const bool Picked=Current106[I]==Val;
                        const double Center=L+13.+Segment*(J+.5);
                        if(Picked){
                            Shade(D,Center,R,Segment,105.,.13f,Accent);
                            D.Box(Center-25.,R+25.,50.,2.9,Fixed?Quiet:Accent);
                        }
                        Cap(D,Values106[I][J],Center,R-4.,Picked?23.:20.,Fixed?Quiet:Picked?Porcelain:D.Hot(Code)?Accent:Smoke,1,Picked);
                        if(!Fixed)D.Hit(Code,Center-Segment*.5+2.,R-48.,Segment-4.,96.);
                    }
                    Rule(D,A,R+49.,1472.,1.,.18f);
                }
                if(!HasKit107){
                    // A pair of wheels, wake streamlines and a rider moving out of the draft.
                    const double CX=A+126.,CY=T+659.;
                    Shade(D,CX,CY,323.,243.,.23f,0xE42632);
                    for(int I=0;I<5;I++){
                        const double V=(I-2)*13.;
                        for(int J=0;J<24;++J){
                            const double U=J/24.,Next=(J+1)/24.;
                            Stroke(D,CX+71.-177.*U,CY+V*(.49+U),CX+71.-177.*Next,CY+V*(.49+Next),I==2?Accent:Smoke,1.55f,.68f*(1.-U));
                        }
                    }
                    for(int K=0;K<2;++K){
                        const double Center=CX+(K?67.:-38.),Level=CY+(K?0.:26.),R=27.;
                        for(int I=0;I<40;++I){
                            const double Angle=2.*UE_DOUBLE_PI*I/40.,End=2.*UE_DOUBLE_PI*(I+1)/40.;
                            Stroke(D,Center+R*FMath::Cos(Angle),Level+R*FMath::Sin(Angle),Center+R*FMath::Cos(End),Level+R*FMath::Sin(End),K?Smoke:Porcelain,3.3f,1.f);
                        }
                        Stroke(D,Center-10.,Level+1.,Center+13.,Level+1.,K?Porcelain:Accent,3.3f,1.f);
                        Stroke(D,Center+4.,Level-8.,Center+13.,Level+1.,K?Porcelain:Accent,3.3f,1.f);
                        Stroke(D,Center+4.,Level+10.,Center+13.,Level+1.,K?Porcelain:Accent,3.3f,1.f);
                    }
                    Cap(D,FString::Printf(TEXT("ROAD RACE     /     %02d"),Pick+1),A+270.,T+604.,15.,Accent,0,true);
                    Cap(D,TEXT("标准竞速"),A+267.,T+655.,36.,Porcelain,0,true);
                    Cap(D,C.Format?TEXT("贴近前车，借尾流节省体力。"):TEXT("独自挑战整圈，刷新个人最佳成绩。"),A+634.,T+635.,24.,Porcelain);
                    Cap(D,C.Format?TEXT("出弯后移出尾流，按住 Shift 加速超越。"):TEXT("在弯前松开 Shift，给下一段冲刺留力。"),A+634.,T+682.,20.,Smoke);
                    Rule(D,A,T+762.,1472.,1.,.22f);
                    Cap(D,TEXT("道具赛与标准竞速分别记录个人成绩"),A+2.,T+793.,16.,Quiet);
                }else{
                auto Kind106=C.Opening;
                const uint32 Hot106=0xFF503F;
                for(int J=0;J<LootCount99;++J){
                    const double At=L+39+(W-78.)*J/(LootCount99-1);
                    const auto Kind=EGift98(J+1);
                    const bool Chosen=Kind==Kind106,Over=D.Hot(Hit::GiftAt+J);
                    if(Chosen||Over)Shade(D,At,T+546.,104.,99.,.27f,Hot106);
                    Badge(D,Kind,At,T+541.,Chosen?43.:35.,Chosen||Over?Hot106:Porcelain,Chosen||Over?1.f:.7f);
                    if(Chosen)D.Box(At-16.,T+581.,32.,3.,Hot106);
                    D.Hit(Hit::GiftAt+J,At-37.,T+505.,74.,90.);
                }
                Rule(D,A,T+613.,1472.,1.,.29f);
                const double BadgeX=A+119.,BadgeY=T+718.;
                Shade(D,BadgeX,BadgeY,290.,208.,.31f,0xF5222E);
                for(int K=0;K<54;++K){
                    const double U=(K/54.-.25)*2.*PI;
                    const double Inner=(K%3?75.:71.);
                    D.Line(BadgeX+FMath::Cos(U)*Inner,BadgeY+FMath::Sin(U)*Inner,BadgeX+FMath::Cos(U)*79.,BadgeY+FMath::Sin(U)*79.,K<4*int(Kind106)?Accent:Quiet,K%3?1.f:2.f,.81f);
                }
                Badge(D,Kind106,BadgeX,BadgeY,94.,Porcelain);
                Cap(D,FString::Printf(TEXT("START ITEM     /     %02d"),int(Kind106)),A+268.,T+680.,15.,Accent,0,true);
                Cap(D,Gift98(Kind106),A+265.,T+730.,36.,Porcelain,0,true,307.);
                Cap(D,GiftTip99(Kind106),A+630.,T+726.,22.,Porcelain,0,false,818.);
                }
                Cap(D,TEXT("比赛音乐     [  ]  切歌     P  暂停 / 继续"),A+1468.,T+793.,16.,Smoke,2);
