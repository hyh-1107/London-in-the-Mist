    const auto& Kit=C.Fx;
    const auto& R=C.Meta();
    const bool Ready=C.Phase==EPhase::Line;
    const auto& Rider=P.Life.Rig.Bike;
#include "ThamesWake102.inl"
    const double ToGo=FMath::Max(0.,C.Miles98(C.Length,Kit.WantCut,Kit.Ways)-C.Miles98(C.Arc,Kit.WantCut,Kit.Ways))*.01;
    const double Gate=C.Gate(C.Passed+1);
    const bool Off=C.Error>(Deck106(C.Course,C.Arc,Kit.Ways)?570.:1200.)||C.Arc>Gate+198.;
    // Contact is felt at the outside edge only. Nothing blocks the line of sight.
    if(C.WallCooldown106>0.&&C.Edge106!=0.)
    {
        const float K=float(FMath::SmoothStep(0.,.29,C.WallCooldown106));
        if(FMath::Abs(C.Edge106)<1.5)
        {
            const double Edge=C.Edge106>0.?D.X:0.;
            Shade(D,Edge,Y,185.,D.Y*.8,.44f*K,Sun);
            for(int J=-1;J<=1;++J)
            {
                const double Centre=Y+J*43.;
                const double Inner=Edge-C.Edge106*25.;
                for(int Side:{-1,1})
                    D.Line(Inner,Centre,Edge-C.Edge106*12.,Centre+Side*13.,Sun,3.f,K);
            }
        }
        else Cap(D,TEXT("请沿赛道前进"),X,D.Y-160.,18.,Sun,1,true,300.,K);
    }
    const double L=54.,T=64.;
    Shade(D,106,49,756,366,.72f);
    if(C.Format){
        Type(D,FString::FromInt(C.Place),L,T+11.,55,Porcelain);
        Type(D,TEXT("/5"),L+53,T+24.,21,Smoke);
    }else{
        Stamp(D,23,L+27,T+9.,51,51,Porcelain);
    }
    const double ClockX=C.Format?L+120.:L+82.;
    D.Box(ClockX-18.,T-16.,1.1,57.,Porcelain,.57f);
    Cap(D,C.Format?FString::Printf(TEXT("第 %d / %d 圈"),C.Lap+1,C.Laps):FString(TEXT("个人计时")),ClockX,T-8.,15.,Sun,0,true,140.);
    Type(D,Timer(C.Time),ClockX,T+26.,22.);
    const double Rail=ClockX-L+127.;
    D.Box(L,T+60.,Rail,2.,Porcelain,.29f);
    D.Box(L,T+60.,Rail*FMath::Clamp(C.High/C.Length,0.,1.),2.,Sun);
    for(int I=1;I<C.Count&&C.Count<35;++I)
        D.Box(L+Rail*I/C.Count,T+59.,1.,4.,Porcelain,.62f);
    Cap(D,FString::Printf(TEXT("%02d / %02d"),C.Passed,C.Count),L,T+83.,15.,Porcelain,0,true);
    Cap(D,ToGo>=1000.?FString::Printf(TEXT("%.2f km"),ToGo*.001):FString::Printf(TEXT("%.0f m"),ToGo),L+Rail,T+83.,15.,Porcelain,2,true);
    if(!C.Format&&C.GateTimer>0.&&C.Passed>0&&C.Best[C.Course]>0.){
        const float A=FMath::Min(1.,C.GateTimer*4.);
        Cap(D,FString::Printf(TEXT("个人纪录    %+.2f s"),C.DeltaPB),L,T+117.,17.,C.DeltaPB>0.?Sun:Acid,0,true,210.,A);
    }

    // Short radio ident next to timing. Never obscure a turn or the vanishing point.
        if(!Ready&&C.Caption107>0.){
            const float Visible107=float(FMath::SmoothStep(0.,.63,C.Caption107));
            const double YSong=T+((!C.Format&&C.GateTimer>0.&&C.Passed>0&&C.Best[C.Course]>0.)?164.:133.);
            Shade(D,L+84.,YSong,473.,124.,.62f*Visible107);
            const bool SoundOn107=C.bMusic107&&C.Heard107>=0;
            for(int J=0;J<5;++J){
                const double Wav=SoundOn107?3.5+8.*FMath::Square(FMath::Sin(6.3*C.Time+J*1.21)):(J==1||J==3?8.:0.);
                if(Wav>0.)D.Box(L+5.*J,YSong-Wav,2.55,2.*Wav,Sun,Visible107);
            }
            Cap(D,ThamesRadio107::Title(C.Track107),L+33.,YSong,17.,Porcelain,0,true,204.,Visible107);
            Cap(D,C.bMusic107?TEXT("[  ]  切歌     P  暂停音乐"):TEXT("[  ]  切歌     P  继续播放"),L,YSong+26.,14.,Smoke,0,true,250.,Visible107);
        }
        // One lead arrow, never a floating sign or a second copy of the route.
    // A chicane gets a small, optically subordinate exit glyph.
    const auto& Info=C.Cue102;
    const bool Finish=C.Lap+1==C.Laps&&ToGo<90.&&ToGo*100.<Info.Turn;
    if(Off){
        const auto Back=C.At(P.Life,FMath::Min(C.Arc+386.,Gate))-P.Feet;
        const double Rejoin=FRotator::NormalizeAxis(Back.Rotation().Yaw-Rider.Heading);
        Shade(D,X,T,611,201,.79f);
        Arrow(D,X-111,T+7.,44,Rejoin,Sun);
        Cap(D,FMath::Abs(Rejoin)>111.?TEXT("掉头，回到计时点"):TEXT("返回赛道"),X+14,T+7.,23.,Porcelain,1,true);
        Cap(D,TEXT("N  →  R    返回上一个计时点    +3 秒"),X,T+50.,15,Smoke,1);
    }else if(Info.bTurn||Finish){
        const double M=Finish?ToGo:FMath::Max(0.,Info.Turn*.01);
        const auto Color=Finish?Sun:M<8.?Sun:Porcelain;
        const bool Double=!Finish&&Info.Next-Info.Turn<2750.&&Info.NextAngle*Info.Angle<0.;
        const double Centre=X-(Double?19.:0.);
        Shade(D,X,T,370.,186.,.70f);
        if(Finish)Stamp(D,23,Centre-60,T,49,49,Sun);
        else Arrow(D,Centre-60,T,53.,Info.Angle,Color);
        if(M<1.25)Cap(D,Finish?TEXT("终点"):Info.Angle<0.?TEXT("左弯"):TEXT("右弯"),Centre-9,T,21.,Color,0,true);
        else{
            const double W=Type(D,FString::FromInt(FMath::RoundToInt(M)),Centre-14,T,27.,Color);
            Cap(D,TEXT("m"),Centre-8+W,T+5.,17.5,Porcelain,0,true);
        }
        if(Double){
            D.Box(Centre+80.,T-12.,1.1,24.,Porcelain,.64f);
            Arrow(D,Centre+111.,T,26.,Info.NextAngle,Porcelain,.72f);
        }
    }

    // Route options stay by the rider map. Only the nearest available split
    // is presented; no labels on the physical centreline.
    const auto* Current=C.InsideAt99(C.Arc,true);
    const auto* Fork=C.NextInside99();
    const bool Jump=R.Split()&&C.Arc<=R.Fork+125.&&(!Fork||R.Fork<Fork->Start);
    const double Ahead=(Jump||Fork)?C.Miles98(Jump?R.Fork:Fork->Start,Kit.WantCut,Kit.Ways)
            -C.Miles98(C.Arc,Kit.WantCut,Kit.Ways):1.e8;
    const bool OnJump=Kit.WantCut&&R.InFork(C.Arc);
    if((Current||OnJump||Ahead<11500.)&&!Off){
        const double TY=D.Y-328.;
        const bool Chosen=Current||OnJump||(Jump?Kit.WantCut:Fork&&(Kit.Ways&Fork->Bit));
        const FString ForkName=OnJump?FString(TEXT("飞坡路线")):Current?FString(Current->Name):Jump?FString(TEXT("飞坡捷径")):Fork?FString(Fork->Name):FString();
        const FString Action=Current||OnJump?TEXT("已驶入支路"):Chosen?TEXT("R    改走主路"):TEXT("R    选择支路");
        Shade(D,139.,TY,451.,162.,.64f);
        Stamp(D,OnJump||Jump?22:21,68.,TY,36,36,Chosen?Sun:Porcelain);
        Cap(D,ForkName,106.,TY-12.,18.,Chosen?Sun:Porcelain,0,true,177.);
        if(!OnJump&&!Current)Cap(D,FString::Printf(TEXT("%.0f m"),FMath::Max(0.,Ahead*.01)),302.,TY-12.,15.5,Smoke,2,true);
        Cap(D,Action,106.,TY+15.,15.,Smoke);
    }
    if(Ready){
        Shade(D,X,D.Y-86.,787.,208.,.71f);
        Cap(D,R.Title,X,D.Y-114.,22.,Sun,1,true);
        Cap(D,TEXT("W  起步     Shift  冲刺     N  暂停     Esc  退出比赛"),X,D.Y-72.,18.,Porcelain,1,true);
    }
    // Equipment, cooldowns and the reserve pocket share the cycling readout.
    if(!Ready){
        FString Tip;
        if(P.HintTime>0.&&!P.Hint.IsEmpty()&&(!P.bInAir||Kit.Soaring))Tip=P.Hint;
        else if(P.bInAir&&!Kit.Soaring)Tip=TEXT("A / D   调整落点        Z   侧摆        Ctrl   展翼");
        else if(C.Kick107>0.)Tip=TEXT("借势超车");
        else if(Kit.ReleaseTime>0.)Tip=TEXT("尾流就绪    变线后按 Shift 冲刺");
        else if(Kit.ExitTime>0.)Tip=TEXT("松开刹车    Shift  出弯");
        else if(C.Shelter>.13&&Kit.ExitWait<=0.)Tip=TEXT("保持跟车    节省体力");
        if(!Tip.IsEmpty()){
            Shade(D,X,D.Y-57.,722.,101.,.64f);
            Cap(D,Tip,X,D.Y-57.,17.,Porcelain,1,true,587.);
        }
    }
