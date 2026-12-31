        const auto& Grid=Brief106(C.Course);
        const auto& Race=C.Meta();
        const double Roll=C.Presentation106-FCircuit::OrbitSeconds106;
        constexpr uint32 Stripe=0xFF453D;
        if(C.Presentation106<.38&&!D.U.bReduced100){
            const double Age106=C.Presentation106;
            const bool Undo106=false;
#include "ThamesRibbonCut106.inl"
        }
        if(Roll<0.)
        {
            const double Wipe=D.U.bReduced100?0.:FMath::SmoothStep(-.5,0.,Roll);
            const double Mat=FMath::Max(0.,(D.Y-D.X/2.17)*.5)*(1.-Wipe);
            const float Show=1.f-float(Wipe);
            D.Box(0.,0.,D.X,Mat,0x040405);
            D.Box(0.,D.Y-Mat,D.X,Mat,0x040405);
            D.Veil(0x050506,.885f*Show,382.f,true,true);
            const double Left=75.-Wipe*74.;
            const double Top=D.Y-Mat-162.;
            Type(D,FString::Printf(TEXT("%02d"),C.Course+1),Left,Top+49.,72.,Stripe,0,Show);
            D.Line(Left+136.,Top+86.,Left+160.,Top+12.,Porcelain,1.35f,.52f*Show);
            Cap(D,FString::Printf(TEXT("LONDON   /   %s"),Grid.Code),Left+186.,Top+12.,15.,Stripe,0,true,433.,Show);
            Cap(D,Race.Title,Left+183.,Top+66.,44.,Porcelain,0,true,530.,Show);
            Cap(D,FString::Printf(TEXT("%s      /      %.2f km      /      %s"),Race.Area,
                Race.Road.Length*.00001*C.Laps,C.Format==2?TEXT("双圈耐力赛"):C.Format?TEXT("五人竞速"):TEXT("个人计时")),
                Left+187.,Top+116.,17.,Porcelain,0,false,D.X-690.,Show);
            Cap(D,TEXT("空格    跳过开场"),D.X-73.,Top+114.,16.,Porcelain,2,false,260.,Show);
            for(int J=0;J<3;++J)
            {
                constexpr double Cut[]={0.,1.80,3.36,FCircuit::OrbitSeconds106};
                const double F=FMath::Clamp((C.Presentation106-Cut[J])/(Cut[J+1]-Cut[J]),0.,1.);
                D.Box(D.X-214.+J*49.,Top+139.,42.,2.,Porcelain,.3f*Show);
                D.Box(D.X-214.+J*49.,Top+139.,42.*F,2.,Stripe,Show);
            }
        }
        else
        {
            // The three gates fill from left to right. Green burns for the last
            // 320 ms only. The race clock starts on the same edge as lights-out.
            const int Beats=FMath::Clamp(int(Roll),0,3);
            const bool Green=Beats==3;
            FVector AtLamp[3];
            bool Mounted=true;
            for(int J=0;J<3;++J)
            {
                AtLamp[J]=D.Canvas.Project(Signal106(Race.Road,J),false)/D.S;
                const auto& Q=AtLamp[J];
                Mounted&=Q.Z>0.&&Q.Y>32.&&Q.Y<D.Y*.35&&FMath::Abs(Q.X-X)<D.X*.24;
            }
            // A rider looking away from the line, or using a very close camera,
            // still gets a readable set of lights without camera movement.
            const double Pitch=Mounted?(AtLamp[2].X-AtLamp[0].X)*.5:0.;
            Mounted&=Pitch>24.&&Pitch<172.;
            const double Zoom=Mounted?Pitch/55.:1.;
            const double Row=Mounted?AtLamp[1].Y:D.Y*.165;
            const double Middle=Mounted?AtLamp[1].X:X;
            const double TextRow=Row+FMath::Max(75.,Zoom*24.+52.);
            const double Fraction=Roll-Beats;
            const double Impact=D.U.bReduced100?0.:FMath::Exp(-10.*Fraction);
            Shade(D,Middle,Row+51.,473.,306.,Mounted?.52f:.8f,0x050508);
            for(int J=0;J<3;++J)
            {
                const bool Lit=Green||J<=Beats;
                const uint32 Colour=Green?0x7DFF99:0xFF4028;
                const double LX=Mounted?AtLamp[J].X:X+double(J-1)*52.;
                const double LY=Mounted?AtLamp[J].Y:Row;
                D.Dot(LX,LY,Zoom*21.9,0x090A0D,.89f);
                D.Dot(LX,LY,Zoom*17.7,0x414248);
                D.Dot(LX,LY,Zoom*15.9,0x131417);
                if(Lit)
                {
                    Shade(D,LX,LY,Zoom*(88.+Impact*11),Zoom*(88.+Impact*11),.5f,Colour);
                    D.Dot(LX,LY,Zoom*15.7,Colour);
                    D.Dot(LX,LY,Zoom*11.3,Green?0xB3FFD5:0xFF784F,.9f);
                    D.Dot(LX-2.*Zoom,LY-2.*Zoom,Zoom*6.4,0xFFFFFF,.62f);
                }
            }
            if(!Green)
            {
                const double Size=79.+11.*Impact;
                Type(D,FString::FromInt(3-Beats),Middle,TextRow,Size,Porcelain,1,1.f,true);
                Cap(D,TEXT("灯灭起跑      W 踩踏    Shift 冲刺"),Middle,TextRow+71.,16.6,Porcelain,1,true);
            }
            else
                for(int Side:{-1,1})D.Line(Middle+Side*12,TextRow,Middle+Side*67,TextRow,0x76FF8E,3.3);
        }
