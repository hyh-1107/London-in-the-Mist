    // Visible to both handlebar and chase cameras. Transient light lives
    // outside the sight triangle. No motion blur / camera shake is introduced.
    if(!D.U.bReduced100){
        const bool Echo=Kit.Echo99>0.||(C.Time-Kit.EchoAt102<1.8&&Kit.Ignite102==EGift98::Echo);
        const double Shuttle=Kit.Nitro>0.?Kit.Nitro:Kit.Push>0.?Kit.Push:Kit.Soaring?.91:Kit.Tunnel99;
        const double Flash=FMath::Clamp(1.-(C.Time-FMath::Max(Kit.CueAt102,Kit.EchoAt102))*2.85,0.,1.);
        const double Flow=FMath::Clamp(Rider.Speed/2610.,0.,1.);
        const uint32 Effect=Echo?0xFFA368:Kit.Nitro>0.?0xFF7146:Kit.Soaring?0xA0FAF3:0x93D8FF;
        if(Flash>0.){
            const uint32 Colour=GiftHue99(Kit.Ignite102);
            for(double S:{-1.,1.})Shade(D,D.X*(.5+.51*S),D.Y*.68,541.,D.Y*1.35,Flash*.173,Colour);
        }
        if(Shuttle>.001){
            const double V=FMath::Clamp(Shuttle*3.,0.,1.)*(.34+.66*Flow);
            const int N=Kit.Nitro>0.?15:8;
            for(int I=0;I<N;++I){
                const double Side=I%2?1.:-1.;
                const double U=FMath::Frac(C.Time*(1.47+Flow*1.1+(I%4)*.15)+I*.61803399);
                const double Height=(FMath::Frac(I*.44178+.36)-.43)*1.85;
                const double A=.321+U*U*.178,B=A+.009+.075*U*U;
                const double W=V*U*(1.-U)*1.92;
                const double H=.56+V*U*(I%3==1?1.91:.93);
                const double X0=D.X*(.5+Side*A),Y0=D.Y*(.47+Height*A);
                const double X1=D.X*(.5+Side*B),Y1=D.Y*(.47+Height*B);
                Stroke(D,X0,Y0,X1,Y1,Effect,H*6.8,W*.122);
                Stroke(D,X0,Y0,X1,Y1,(I%3==0?Porcelain:Effect),H,W);
            }
        }
        if(Kit.Pop99>0.&&Kit.Picked99!=EGift98::Strip){
            const double Phase=FMath::Clamp((.84-Kit.Pop99)/.62,0.,1.);
            const double U=Phase*Phase*(3.-2.*Phase);
            const double SX=Kit.Capture99.X*D.X,SY=Kit.Capture99.Y*D.Y;
            const double DX=D.X-(Kit.bExtraPickup99?145.:317.),DY=D.Y-238.;
            const double CX=FMath::Lerp(SX,DX,U)+272.*U*(1.-U);
            const double CY=FMath::Lerp(SY,DY,U)-268.*U*(1.-U);
            const auto Tone=GiftHue99(Kit.Picked99);
            const double Gain=FMath::Clamp(Kit.Pop99*5.,0.,1.);
            Shade(D,CX,CY,104.,86.,Gain*.38,Tone);
            if(Phase<1.)Badge(D,Kit.Picked99,CX,CY,FMath::Lerp(49.,Kit.bExtraPickup99?24.:28.,U),Porcelain,.93f);
        }
    }
