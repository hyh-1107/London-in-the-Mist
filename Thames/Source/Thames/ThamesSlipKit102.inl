// World-space tyre history. Recording by distance rather than one point per
// frame keeps the wake length independent of display refresh and slow motion.
using ThamesCircuit96::EGift98;
using ThamesCircuit96::GiftHue99;
struct FTrace102
{
    static constexpr int Length=32;
    TWeakObjectPtr<const AThamesWalker> Owner;
    FVector Points[Length]{};
    FRotator Frame=FRotator::ZeroRotator;
    FVector Now=FVector::ZeroVector;
    double Stamp=-2.;
    int Top=0,Count=0;
    void Add(const AThamesWalker* Who,double At,FVector Pos,FRotator Yaw){
        if(Who!=Owner.Get()||Stamp>=At||At-Stamp>.17||FVector::DistSquared(Pos,Now)>340.*340.){
            Count=0;Owner=Who;
        }
        if(!Count||FVector::DistSquared(Pos,Points[Top])>11.*11.){
            Top=(Top+1)%Length;Points[Top]=Pos;Count=FMath::Min(Count+1,Length);
        }
        Stamp=At;Now=Pos;Frame=Yaw;
    }
    FVector Behind(double Requested)const{
        FVector A=Now;
        double Left=Requested;
        for(int J=0;J<Count;++J){
            const FVector D=Points[(Top+Length-J)%Length]-A;
            const double L=D.Size();
            if(L>Left+.0001)return Frame.UnrotateVector(A-Now+D*(Left/L));
            A+=D;Left-=L;
        }
        return Frame.UnrotateVector(A-Now)-FVector(Left,0.,0.);
    }
};
struct FShow102
{
    FFilaments& Air;
    FFittings& M;
    const FTrace102& Route;
    const FThamesCycle& B;
    const ThamesCircuit96::FExtras98& F;
    const FRotator R;
    const FVector Origin;
    const double T,W,Age,Delayed,Speed,Sway;
    const bool Quiet,Third,InAir;
    static constexpr double Tau=2.*UE_DOUBLE_PI;
    FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;
    double Ax=0.,Hub=0.,Track=0.,Socket=0.;
    static double Cycle(double Phase){return Phase-FMath::FloorToDouble(Phase);}
    static double Window(double H){return Smooth(H*5.)*Smooth((1.-H)*3.);}
    static FVector Angle(FVector U,FVector V,double A){return U*FMath::Cos(A)+V*FMath::Sin(A);}
    FVector Mount(double D,double H,double Up)const{return X*D+Y*H+Z*Up;}
    FVector Trail(FVector At,double Span,double U)const{
        const auto P=Route.Behind(Span*U);
        return At+P;
    }
    // A half lens on the road. Projected onto sampled wheel heights rather
    // than glowing through the street. No decals, lights or collision proxies.
    void Patch(FVector A,double Span,double Radius,uint32 Paint,double Strength){
        if(InAir||!Third||Quiet||B.Support<.85||FMath::Abs(B.Offset100)>6.)return;
        Air.Tint=Pigment(Paint);
        const auto J=Route.Behind(Span);
        A.Z=1.1;
        Air.Mist(A,A+J,Radius,Radius*.71,Strength,0.,.41);
    }
    void Flecks(FVector Start,double Side,int Count,double Span,double Spread,double H,uint32 Warm,uint32 Cool,double Heat){
        if(Quiet||Heat<.05)return;
        for(int I=0;I<Count;++I){
            double K=Cycle(I*.618034+Side*.11);
            double U=Cycle(W*(2.13+1.72*K)+K*17.9);
            double Fling=FMath::Sin(I*67.4+Side);
            double Mask=Window(U)*Heat*(.62+.35*K);
            FVector D=FVector(-1.,Side*FMath::Abs(Fling)*.38,(1.-U*2.)*K*.71);
            FVector P=Trail(Start,Span*(.53+.48*K),U)+FVector(0.,Side*U*Spread*(1.+Fling),H*U*(1.-U)*(Fling+.4));
            if(!InAir)P.Z=FMath::Max(P.Z,2.);
            Air.Tint=Pigment(K>.56?Cool:Warm);
            Air.Mist(P,P+D*(1.+K*9.),.59+K*1.19,.2,Mask*1.5,0.,.25);
        }
    }
    void Hinge(FVector A,FVector D,double Size){
        M.Rod(A,A+D*2.,Size,Size*.88,Carbon102,7);
        M.Rod(A+D*1.9,A+D*2.7,Size*.72,Size*.64,Alu102,6,true);
    }
    // Two short stages: perforated nozzle, pressure diamonds, translucent
    // outer envelope. The expanding half-profiles are never full-white.
    void Burner(double H,bool Echo,bool Second,double Intensity,double Onset){
        double Travel=Echo?(Second?1.15:.78):1.;
        double Split=Echo?(Second?10.:2.):0.;
        double Pulse=Quiet?0.:FMath::Sin(W*18.+H)*.62;
        const auto Out=H*Y;
        const auto Vent=Mount(Ax-22.-Split,H*(Track+10.+Split*.6),Socket-7.+(Echo?H*2.:0.));
        const auto N=(-X+Out*(.16+Split*.014)-Z*.054).GetSafeNormal();
        const auto U=(Z^N).GetSafeNormal(),V=N^U;
        double Extension=Smooth(Onset*7.);
        double Iris=4.+3.25*Intensity+Pulse*.21;
        const auto Lip=Vent+N*(3.+Extension*7.);
        M.Rod(Mount(Ax,0.,Hub),Vent-N*8.,1.55,2.5,Anodised102,6);
        M.Rod(Vent-N*22.,Vent-N*17.,1.9,5.8,Alu102,9);
        M.Rod(Vent-N*17.,Vent,5.8,7.4,Ink102,12);
        for(int J=0;J<3;++J){
            auto Q=Vent-N*(1.7+J*5.45);
            M.Rod(Q-N*1.4,Q,7.78-J*.51,7.92-J*.51,J==0?Anodised102:Alu102,10);
        }
        M.Rod(Vent,Lip,7.5,Iris+1.,Carbon102,12);
        M.Cowl(Lip,U,V,Iris*.75,Iris+1.1,0.,Tau,1.52,12,Anodised102,Alu102);
        M.Rod(Lip,Lip+N*.36,Iris*.78,Iris*.79,Ink102,10,true);
        // The rear opening has a rolled inner sleeve, not a black void.
        M.Cowl(Lip+N*.38,U,V,Iris*.19,Iris*.72,0.,Tau,.29,9,Anodised102,Ink102);
        for(int K=0;K<8;++K){
            const auto E=Angle(U,V,K*Tau/8.);
            const auto A=Vent+E*7.5,D=Lip+E*(Iris+1.3);
            M.Inset((A+D)*.5,(D-A)*.52,(N^E)*1.64,E*.65,K%2?Alu102:Ink102,Anodised102);
        }
        if(Intensity<.01||!Third)return;
        const auto P=Lip+N*1.7;
        const uint32 Core=Echo?(Second?0xD6F9FF:0xFFF4D8):0xFFF1B7;
        const uint32 Inner=Echo?(Second?0x51BAFF:0xFF6686):0xFF782B;
        const uint32 Outer=Echo?(Second?0x4933D7:0xE01A67):0xE42A12;
        const double Reach=(74.+101.*Speed)*(1.+.27*Smooth(1.-Onset*2.)+.065*Pulse)*Travel;
        auto Jet=[&](double U0){
            const auto P0=P+Route.Behind(Reach*U0);
            return P0+FVector(0.,H*(U0*(24.+Split)+3.*U0*FMath::Cos(W*14.+U0*11.)),U0*(4.-11.*Speed)+U0*U0*5.*FMath::Sin(W*11.+H+U0*10.));
        };
        Air.Tint=Pigment(Inner);
        for(int I=0;I<10;++I){
            const auto Mid=Angle(U,V,Tau*(I+.5)/10.);
            const auto End=P+Mid*(Iris*.73);
            Air.Tint=Pigment(I%2?Core:Inner);
            Air.Mist(P,End,Iris*.14,Iris*.27,Intensity*.13,Intensity*1.26,.265);
        }
        Air.Tint=Pigment(Inner);
        Air.Mist(P,Jet(.11),Iris*.72,8.5,Intensity*1.33,Intensity,.19);
        Air.Tint=Pigment(Core);
        Air.Mist(P,Jet(.21),Iris*.5,1.,Intensity*1.26,.015,.20);
        for(int I=0;I<9;++I){
            double S0=I/9.,S1=(I+1.)/9.;
            Air.Tint=Pigment(I>2?Outer:Inner);
            double U0=Intensity*(1.-S0),U1=Intensity*(1.-S1);
            const auto Width=[&](double U2){return (7.+9.*U2)*(1.+.18*FMath::Sin(U2*9.-W*17.));};
            Air.Mist(Jet(S0),Jet(S1),Width(S0),Width(S1),U0*1.09,U1*1.09,.275);
            Air.Tint=Pigment(I>4?Inner:Core);
            Air.Mist(Jet(S0),Jet(S1),3.5*(1.-S0)+.4,3.5*(1.-S1)+.4,U0*.36,U1*.36,.28);
        }
        for(int K=0;K<3;++K){
            double U0=.12+K*.116+.02*Pulse;
            Air.Tint=Pigment(Core);
            Air.Mist(Jet(U0),Jet(U0+.085),3.5-K*.65,.04,.79*Intensity,0.,.16);
        }
        Flecks(P,H,10,230.,24.,78.,Inner,Core,Intensity);
        Patch(P,142.,36.,Inner,.76*Intensity);
    }
    void Calipers(double H,double Power){
        const auto Side=Y*H;
        const bool Loaded=H*Sway>0.;
        const double Stress=Power*(.27+FMath::Abs(Sway)*.71);
        const double Flex=(Loaded?1.:.55)*Stress;
        const auto U=X,V=Z,Wing=Side*(B.Drive.model99==4?24.:6.8);
        const auto Root=Mount(Ax,0.,Hub)+Wing;
        const auto Pad=Root+Side*(2.+Flex*4.);
        const auto R0=Hub+1.7;
        const double Arc0=1.23,Arc1=3.72;
        M.Cowl(Pad,U,V,R0-6.,R0,Arc0,Arc1,H*2.8,15,Carbon102,Alu102);
        for(int J=0;J<5;++J){
            const double A=Arc0+J*.49;
            M.Cowl(Pad+Side*2.95,U,V,R0-5.5,R0+.53,A,A+.43,H*1.4,3,J==1?Anodised102:Enamel102,Ink102);
            const auto L=Angle(U,V,A+.08),L1=Angle(U,V,A+.34);
            Air.Tint=Pigment(0x9856FF);
            Air.Mist(Pad+Side*4.47+L*(R0-3.),Pad+Side*4.47+L1*(R0-3.),1.2,1.5,Power*.78,Power*.78,.26);
            if(J==0||J==3)M.Rod(Root,Pad+L*(Hub-2.),1.9,2.28,Ink102,6);
        }
        Hinge(Root-Side*3.,Side,3.8);
        const auto Low=Mount(Ax-8.,(Track+10.+Flex*12.)*H,8.-Flex*3.);
        const auto Shank=Mount(Ax-Hub*.8,H*(Track+6.),Hub*.54);
        M.Rod(Shank,Low,1.8,1.6,Anodised102,6);
        M.Inset(Low,X*18.,Side*4.,Z*3.,Ink102,Alu102,.73);
        M.Inset(Low+Z*2.95,X*13.,Y*2.,Z*.71,Anodised102,Carbon102);
        if(InAir)return;
        const auto Pos=Low-Z*2.;
        const auto Run=85.+89.*Speed;
        for(int J=0;J<7;++J){
            const double A=J/7.,D=(J+1.)/7.;
            Air.Tint=Pigment(0x8261D7);
            Air.Mist(Trail(Pos,Run,A),Trail(Pos,Run,D),4.+A*9.,4.+D*9.,(.54+Flex)*(1.-A),(.54+Flex)*(1.-D),.37);
        }
        Flecks(Pos,H,9,128.,14.,38.,0xB284FF,0xFFF7BA,Power*(.29+Flex));
        Patch(Pos,126.,21.,0x8A4CDA,Power*.93);
    }
    void Battery(double H,double Power){
        const auto Side=Y*H;
        const auto Root=Mount(Ax-13.,H*(Track+7.),Socket-11.);
        M.Rod(Mount(Ax,0.,Hub),Root,1.6,2.,Ink102,7);
        const auto Axis=(X*.18+Z).GetSafeNormal(),Normal=(-X+Z*.18).GetSafeNormal();
        M.Inset(Root,X*7.,Y*7.8,Axis*21.,Carbon102,Carbon102,1.02);
        for(int K=-1;K<=1;++K){
            const auto Cap=Root+Normal*6.7+Y*(K*4.84);
            M.Rod(Cap,Cap+Axis*21.,2.51,2.51,K?Forest102:Anodised102,8);
            M.Rod(Cap+Axis*20.,Cap+Axis*22.1,2.5,2.37,Alu102,7,true);
        }
        for(int J=0;J<2;++J)
            M.Inset(Root+Axis*(J*18.+1.),Axis*1.49,Y*8.4,Normal*10.5,Enamel102,Alu102,.92);
        for(int K=0;K<5;++K){
            const auto Q=Root+Axis*(K*3.16+4.35)+Normal*9.45;
            const double Fizz=Quiet?.6:Cycle(K*.17-W*1.87);
            M.Inset(Q,Axis*.739,Y*5.47,Normal*.68,Forest102,Ink102);
            Air.Tint=Pigment(K==4?0xFFF29E:0x7DFF45);
            Air.Mist(Q+Normal*.91-Y*4.94,Q+Normal*.91+Y*4.94,1.66,1.66,Power*(.22+.7*Fizz),Power*(.22+.7*Fizz),.24);
        }
        if(!Quiet){
            for(int M0=0;M0<2;++M0){
                const double A=Cycle(W*2.+M0*.5+H*.11);
                const auto Start=Root+Normal*8.+Axis*22.;
                const auto End=Mount(Ax-7.,H*6.,Hub+3.);
                auto At=[&](double Q){return FMath::Lerp(Start,End,Q)+Side*(12.+FMath::Sin(Q*45.+W*24.)*5.)*FMath::Sin(UE_DOUBLE_PI*Q);};
                Air.Tint=Pigment(0xB4F356);
                for(int I=0;I<3;++I)
                    Air.Mist(At(A+.07*I),At(A+.07*(I+1)),1.21,1.,Window(A)*Power,Window(A)*Power,.18);
            }
        }
    }
    void Magnet(double H,double Power){
        const auto Side=Y*H;
        const auto Joint=Mount(Ax-6.,H*Track,Socket-7.);
        const double K=FMath::Sin(W*3.+H*.26);
        const auto Here=Joint+Side*(17.+K*2.);
        const auto L=(-X+Side*.19).GetSafeNormal(),V=(Z+Side*(.23+K*.087)).GetSafeNormal();
        const auto Out=(V^L).GetSafeNormal()*H;
        M.Rod(Joint,Here,2.6,3.18,Ink102,8);
        M.Rod(Joint-Y*H*Track,Joint,1.8,1.8,Alu102,6);
        M.Cowl(Here,V,L,7.6,14.,-UE_DOUBLE_PI,0.,H*5.4,12,Cherry102,Anodised102);
        for(double I:{-1.,1.}){
            const auto Pole=Here+V*(10.6*I)+Out*2.67;
            M.Rod(Pole-L*1.,Pole+L*18.,3.3,3.35,Ink102,8);
            for(int J=0;J<4;++J)
                M.Rod(Pole+L*(J*2.76+.8),Pole+L*(J*2.76+2.17),4.25,4.2,Anodised102,8);
            M.Inset(Pole+L*13.,L*3.4,V*3.73,Out*3.15,Cherry102,Alu102,.96);
            M.Rod(Pole+L*15.,Pole+L*19.,4.14,3.62,Alu102,8,true);
            Air.Tint=Pigment(I>0.?0xFF4277:0x56AAFF);
            Air.Mist(Pole+L*19.14-V*2.,Pole+L*19.14+V*2.,3.1,3.1,.62*Power,.62*Power,.26);
            if(Quiet)continue;
            for(int G=0;G<5;++G){
                const double U=Cycle(W*(1.35+G*.08)+G*.383+I*.14);
                const auto A=Pole+L*(19.+88.*U*U)+Side*U*(32.+G*9.)+Z*U*(G*11.-28.);
                const auto Axis=Angle(V,L,U*13.+G*2.7);
                M.Inset(A,Axis*2.28,Side*1.11,(Axis^Side)*.79,G%2?Anodised102:Alu102,Ink102);
                Air.Mist(A,A+L*12.+Side*8.,1.6,.1,Power*Window(U)*.83,0.,.25);
            }
        }
    }
    // The clock escapement travels with the rear axle. A short ground
    // pressure wave stays centred on the actual point of activation.
    void Clockwork(double Weight){
        const auto At=Mount(Ax-Hub-8.,0.,Socket-2.);
        const auto D=(-X+Z*.36).GetSafeNormal(),V=Y^(-D);
        const double Size=17.5+8.6*Smooth((F.EMP99-3.17)*2.);
        M.Rod(At-D*17.,At,3.,4.,Ink102,7);
        M.Rod(At-D*4.,At,Size*.75,Size,Ink102,24,true);
        M.Cowl(At,Y,V,Size*.81,Size,0.,Tau,2.,24,Anodised102,Alu102);
        M.Cowl(At+D*.4,Y,V,Size*.44,Size*.77,0.,Tau,.7,20,Enamel102,Anodised102);
        for(int I=0;I<12;++I){
            const auto J=Angle(Y,V,I*Tau/12.);
            M.Inset(At+D*1.14+J*(Size*.654),J*(I%3?1.86:3.03),(D^J)*(I%3?.58:1.2),D*.58,Ink102,Anodised102);
            M.Inset(At+J*(Size*.935)+D*1.95,J*2.87,(D^J)*1.33,D*1.1,Alu102,Ink102);
        }
        for(int I=0;I<2;++I){
            const auto J=Angle(Y,V,I?W*1.8:.66+W*.22);
            M.Inset(At+D*(2.+I*.7)+J*(Size*(I?.32:.22)),J*(Size*(I?.43:.33)),(D^J)*1.18,D*.68,Cherry102,Ink102);
        }
        Hinge(At+D*3.,D,3.14);
        Air.Tint=Pigment(0xFFB240);
        const auto Age0=4.4-F.EMP99;
        const auto Src=R.UnrotateVector(F.WindStart102-Origin)+FVector(0.,0.,6.);
        if(Age0>=0.&&Age0<.91&&!Quiet&&F.Ignite102==EGift98::Wave){
            for(int I=0;I<27;++I){
                double U0=Tau*I/27.,L=89.+Age0*1744.;
                auto A=Src+FVector(FMath::Sin(U0),FMath::Cos(U0),0.)*L;
                auto Q=Src+FVector(FMath::Sin(U0+Tau/27.),FMath::Cos(U0+Tau/27.),0.)*L;
                Air.Mist(A,Q,13.+Age0*21.,13.+Age0*21.,.46*Window(Age0),.46*Window(Age0),.32);
            }
        }
        for(double H:{-1.,1.}){
            if(Age0<1.17)Flecks(At,H,12,232.,47.,82.,0xFF9624,0xFFF0B6,Weight);
            Patch(At+Y*H*10.,98.,29.,0xFF9917,.46*Weight);
        }
    }
    void Jetstream(double H,double Strength,bool Wing){
        const auto Side=Y*H;
        const double Wake=Wing?0.:Smooth(Strength);
        auto End=Mount(Ax-31.,H*44.,Socket+2.);
        if(Wing){
            if(const auto* Foil=B.Build99[H>0.?4:5].Get()){
                End=R.UnrotateVector(Foil->GetComponentTransform().TransformPosition(FVector(H*108.,-33.,15.))-Origin);
            }else End=Mount(-72.,H*103.,124.);
        }else{
            const auto Base=Mount(Ax,H*4.,Hub+2.);
            const auto Rib=Mount(Ax-4.,H*(15.+Wake*18.),Hub+10.);
            M.Rod(Base,Rib,1.9,1.57,Alu102,8);
            Hinge(Rib,Side,3.4);
            for(int I=0;I<3;++I){
                const auto P=Rib-X*(I*11.)+Side*(I*6.)+Z*(I*8.);
                const auto A=Z*(13.+I*2.)-X*(14.+I*2.)+Side*6.;
                const auto D=-X*(15.-I*2.);
                M.Inset(P+A*.5+D*.5,A*.52,D*.51,Side*1.71,I==1?Ink102:Forest102,Alu102,.87);
                M.Inset(P+A*.5+D*.5+Side*1.76,A*.42,D*.12,Side*.66,Enamel102,Ink102);
                if(I==2)End=P+A+D;
            }
        }
        const double Reach=(114.+149.*Speed)*(Wing?1.:.78);
        auto Q=[&](double U){
            const double Twist=U*8.+W*5.+H;
            return Trail(End,Reach,U)+Side*(U*(Wing?19.:-23.)+U*8.*FMath::Cos(Twist))+Z*(U*(FMath::Sin(Twist)*13.-12.));
        };
        for(int I=0;I<10;++I){
            const double A=I*.1,L=A+.1,Gain=Strength*(.37+.5*Speed);
            Air.Tint=Pigment(Wing?0xA2DCD7:0x8FAEDD);
            Air.Mist(Q(A),Q(L),4.+16.*A,4.+16.*L,Gain*(1.-A),Gain*(1.-L),.411);
            Air.Tint=Pigment(Wing?0xE1FFFF:0x7EBBFF);
            Air.Mist(Q(A),Q(L),1.7,1.6,Gain*(1.-A)*.48,Gain*(1.-L)*.48,.29);
        }
        if(!Wing&&!Quiet){
            for(int K=0;K<5;++K){
                double P=Cycle(W*(1.46+K*.12)+K*.528);
                const auto At=Q(P)+Z*(K*5.-14.)+Side*(16.+K*3.);
                Air.Mist(At,At-X*(23.+P*32.),2.8,.04,Window(P)*Strength*.41,0.,.29);
            }
        }
    }
    void Piston(double H,double Strength){
        const auto Side=Y*H;
        const double Plunge=Smooth(Age*6.)*Smooth((1.-Age)*1.65);
        const double Dart=15.+28.*Plunge;
        auto Top=Mount(Ax+1.,H*(Track+13.),Socket);
        auto D=(-Z-X*.64+Side*.25).GetSafeNormal();
        const auto Cross=D^Side;
        const auto Foot=Top+D*Dart;
        M.Rod(Mount(Ax,0.,Hub),Top,1.84,2.28,Ink102,7);
        Hinge(Top,Side,4.);
        M.Rod(Top,Top+D*(Dart*.61),4.4,4.4,Ink102,10);
        M.Rod(Top+D*(Dart*.58),Foot,2.1,2.07,Alu102,10);
        auto Q=[&](double U){return FMath::Lerp(Top,Foot,U)+Angle(Side,Cross,U*Tau*4.33)*5.67;};
        for(int I=0;I<36;++I)M.Rod(Q(I/36.),Q((I+1.)/36.),1.14,1.14,Anodised102,5);
        M.Inset(Foot,X*9.,Y*5.4,-Z*3.82,Ink102,Alu102,.76);
        Flecks(Foot,H,7,186.,41.,42.,0x6BFFA8,0xFFF6D1,Strength);
        const auto Arc=R.UnrotateVector(F.WindStart102-Origin)+FVector(0.,H*21.,8.);
        Air.Tint=Pigment(0xBCEEDB);
        if(!Quiet&&F.Ignite102==EGift98::Spring&&Age<.72){
            for(int I=0;I<8;++I){
                const auto Cloud=Arc+FVector(I*21.-85.,H*(11.+Age*I*18.),8.+Age*48.);
                Air.Mist(Cloud,Cloud+FVector(-61.,H*21.,16.),35.,21.,.65*(1.-Age/.72),.01,.411);
            }
        }
    }
    void Shield(double H,double Strength){
        const auto Side=Y*H;
        const auto Center=Mount(Ax-2.,0.,Socket-6.);
        const double Recoil=F.Rebound99>0.?FMath::Sin(Smooth(F.Rebound99/.66)*UE_DOUBLE_PI):0.;
        const double Lock=F.Ignite102==EGift98::Guard?Smooth(Age*3.5):1.;
        const double Width=Track+17.+Lock*4.+17.*Recoil;
        M.Rod(Center,Center+Side*(Width-2.),1.5,2.37,Alu102,7);
        for(int J=0;J<5;++J){
            auto U=Angle(Side,-X,.26+J*.274);
            const auto Hinge0=Center+U*Width+X*(17.-J*2.)+Z*(7.-J*1.79);
            const auto Guard=(Z*1.-U*.18-X*.23).GetSafeNormal();
            const auto Across=(Guard^U).GetSafeNormal();
            const double Radius=19.-J*.82+Recoil*3.;
            const double Wide=Width*.15+2.;
            M.Inset(Hinge0,Guard*Radius,Across*Wide,U*4.22,Carbon102,Alu102,.79);
            M.Inset(Hinge0+U*4.23,Guard*(Radius*.83),Across*(Wide*.76),U*1.65,J%2?Forest102:Enamel102,Ink102,.81);
            M.Inset(Hinge0+U*5.94+Guard*(Radius*.46),Guard*.92,Across*(Wide*.72),U*.71,Anodised102,Ink102);
            Air.Tint=Pigment(0x5374FF);
            const auto Slot=Hinge0+U*6.1-Guard*4.;
            Air.Mist(Slot-Across*Wide*.61,Slot+Across*Wide*.61,1.7,1.7,Strength*(.4+Recoil),Strength*(.4+Recoil),.29);
        }
        if(Recoil>.01)Flecks(Center,H,16,206.,81.,164.,0xBBCAFF,0xE3D593,Recoil);
        Patch(Center+Side*32.,97.,32.,0x4655C2,.68*Strength);
    }
    void Silk(double H,double Strength){
        const auto Side=Y*H;
        auto Joint=Mount(Ax-5.,H*(Track+6.),Socket+6.);
        M.Rod(Mount(Ax,0.,Hub),Joint,1.6,2.28,Ink102,7);
        const double Streak=FMath::Min(1.,B.Reward99+F.Push);
        const auto A=Joint+Side*6.;
        M.Rod(Joint,A,3.12,3.3,Anodised102,7,true);
        // Rolled two-sided pennants with a narrow fabric selvage. The back
        // is a second dye which appears as the fabric twists in the wind.
        for(int I=0;I<2;++I){
            double Length=(I?98.:151.)*(.84+.24*Speed+.25*Streak);
            auto Center=[&](double U){
                double Phi=W*8.+H*1.53+U*9.+I*2.;
                return Trail(A,Length,U)+Side*(U*(21.+18.*I)+7.*U*FMath::Cos(Phi))+Z*(U*12.*FMath::Sin(Phi)-U*(I?21.:7.)+3.*I);
            };
            auto Edge=[&](double U){return Angle(Z,Side,1.+H*.34+W*4.66-U*8.+I*2.)*((I?3.1:5.)*(1.-.64*U));};
            for(int J=0;J<10;++J){
                double L=J/10.,K=(J+1.)/10.;
                auto P=Center(L),Q=Center(K),E=Edge(L),G=Edge(K),D=((Q-P)^E).GetSafeNormal();
                M.Face(P-E,Q-G,Q+G,P+E,D,I?Cherry102:Forest102);
                M.Face(P-E,Q-G,Q+G,P+E,-D,I?Anodised102:Enamel102);
                Air.Tint=Pigment(I?0xFF609A:0x44CFCF);
                Air.Mist(P+E,Q+G,2.45,2.48,(1.-L)*Strength,(1.-K)*Strength,.292);
                Air.Mist(P,Q,10.,10.,(1.-L)*Strength*.63,(1.-K)*Strength*.63,.39);
            }
        }
        if(Streak>.04)Flecks(Joint,H,7,187.,34.,110.,0x6AFEE1,0xFF9EE7,Streak*Strength);
    }
    // The same engraved press marks as the road pickups. The triangle
    // soup never enters the collision scene or any of the steering systems.
    void Stamp(FVector Root,FVector Across,FVector Up,int Code,double Size){
        #include "ThamesDies102.inl"
        if(Code<1||Code>12)return;
        const auto Normal=Up^Across;
        auto At=[&](double K,double L){return Root+Across*((K-64.)*Size/64.)-Up*((L-64.)*Size/64.);};
        for(int I=Index[Code-1];I<Index[Code];++I){
            const auto& G=Shapes[I];
            auto A=At(G[0],G[1]),P=At(G[2],G[3]),Q=At(G[4],G[5]);
            M.Face(A,P,Q,Q,Normal,Enamel102);
        }
    }
    void Box(double H){
        const auto Prize=H<0.?F.Pocket:F.Extra99;
        const double Phase=FMath::Clamp(Age/1.12,0.,1.);
        const double Open=Smooth(Phase*3.6);
        const auto Main=Mount(Ax-12.+Phase*25.,H*(12.+24.*Open),Socket+12.+32.*FMath::Sin(Phase*UE_DOUBLE_PI));
        const auto V=Angle(Z,X,-.21);
        const auto Out=Y^V;
        const auto U=-Y;
        const double Size=10.5*Window(Phase);
        if(Size<.1)return;
        M.Inset(Main,V*Size,Y*Size,Out*Size*.54,Anodised102,Alu102,.83);
        M.Inset(Main+Out*Size*.54,V*Size*.786,Y*Size*.786,Out*Size*.09,Carbon102,Ink102);
        Stamp(Main+Out*Size*.64,-Y,V,int(Prize),Size*.84);
        for(double S:{-1.,1.}){
            const auto A=Main+V*Size*S;
            const auto Axis=Angle(-V*S,Out,Open*2.36);
            M.Inset(A+Axis*(Size*.44)+Out*Size*.66,Axis*(Size*.48),U*Size,(Axis^U)*Size*.12,Forest102,Anodised102);
            Air.Tint=Pigment(GiftHue99(Prize));
            Air.Mist(A+Out*6.-Y*Size,A+Out*6.+Y*Size,2.,2.,Window(Phase),Window(Phase),.298);
        }
        Flecks(Main,H,7,152.,23.,85.,GiftHue99(Prize),0xFFCC77,Window(Phase));
    }
    void Lever(EGift98 Item,double State,double Strength){
        // Exact sleeves transform, including the tricycle and high wheeler.
        auto* Hands=B.Parts[FThamesCycle::Sleeves].Get();
        if(!Hands||!Hands->IsVisible())return;
        const auto Pivot=Hands->GetComponentTransform();
        const auto Anchor=R.UnrotateVector(Pivot.TransformPosition(FVector(0.,42.3,107.))-Origin);
        const auto Up=R.UnrotateVector(Pivot.TransformVectorNoScale(FVector(0.,.76,.65))).GetSafeNormal();
        const auto Across=R.UnrotateVector(Pivot.TransformVectorNoScale(FVector(-1.,0.,0.))).GetSafeNormal();
        const auto Out=Up^Across;
        M.Rod(Anchor-FVector(0.,0.,4.),Anchor,2.,2.21,Ink102,8);
        M.Rod(Anchor-Out,Anchor,4.6,4.8,Carbon102,20,true);
        M.Cowl(Anchor,Up,Across,3.85,4.74,0.,Tau,.64,24,Anodised102,Alu102);
        Stamp(Anchor+Out*.14,Across,Up,int(Item),3.76);
        Air.Tint=Pigment(GiftHue99(Item));
        for(int K=0;K<15;++K){
            const double A=Tau*(K-7.)/16.;
            const auto U=Angle(Up,Across,A);
            const auto Mid=Anchor+U*4.32+Out*.65;
            const auto Along=(Out^U);
            M.Inset(Mid,Along*.44,U*.32,Out*.106,Ink102,Alu102);
            if(State*15.>K)Air.Mist(Mid+Out*.13-Along*.42,Mid+Out*.13+Along*.42,.44,.44,.68*Strength,.68*Strength,.25);
        }
    }
    void Render(){
        const auto& Spec=B.Size102();
        Ax=Spec.Back*.965;Hub=Spec.BackR;
        Track=B.Drive.model99==4?22.:B.Drive.model99==6?23.:14.;
        Socket=FMath::Max(2.*Hub+1.,61.+Spec.SeatRise);
        const auto Base=R.Quaternion().Inverse()*B.Attitude().Quaternion();
        X=Base.RotateVector(FVector::RightVector);
        Y=Base.RotateVector(FVector::ForwardVector);
        Z=Base.RotateVector(FVector::UpVector);
        // Only one set of heavy hardware. The latest use takes priority,
        // other long buffs persist on the dial. A second echo always fires.
        EGift98 Which=EGift98::Strip;
        double Left=0.,Duration=1.;
        auto Pick=[&](EGift98 Kind,double Remaining,double Total){
            if(Remaining>0.&&(Left<=0.||Kind==F.Ignite102)){
                Which=Kind;Left=Remaining;Duration=Total;
            }
        };
        Pick(EGift98::Gust,F.Nitro,2.85);
        Pick(EGift98::Echo,F.Echo99+(F.Echo99>0.?1.76:0.),3.88);
        Pick(EGift98::Grip,F.Grip,7.5);
        Pick(EGift98::Cell,F.Infinite99,10.);
        Pick(EGift98::Pull,F.Magnet99,12.);
        Pick(EGift98::Wave,F.EMP99,4.4);
        Pick(EGift98::Wake,F.Tunnel99,8.);
        Pick(EGift98::Guard,F.Shield99,12.);
        Pick(EGift98::Combo,F.Combo99,10.);
        if(F.Ignite102==EGift98::Cache)Pick(EGift98::Cache,1.12-Age,1.12);
        if(F.Ignite102==EGift98::Spring)Pick(EGift98::Spring,1.25-Age,1.25);
        if(F.Soaring){Which=EGift98::Wing;Left=FMath::Max(.28,2.08-B.FoilTime99);Duration=2.08;}
        else if(Delayed<1.77&&F.Nitro>0.){Which=EGift98::Echo;Left=F.Nitro;Duration=3.88;}
        else if(F.Rebound99>0.){Which=EGift98::Guard;Left=F.Rebound99;Duration=.66;}
        const auto Strength=Smooth(Left*4.7);
        if(!Third){
            if(Left>0.)Lever(Which,FMath::Clamp(Left/Duration,0.,1.),Strength);
            return;
        }
        if(Left>0.){
            if(Which==EGift98::Wave)Clockwork(Strength);
            for(double Hand:{-1.,1.}){
                switch(Which){
                case EGift98::Gust:
                case EGift98::Echo:Burner(Hand,Which==EGift98::Echo,Delayed<1.77,Smooth(F.Nitro*4.6),Delayed<1.77?Delayed:Age);break;
                case EGift98::Wing:Jetstream(Hand,Strength,true);break;
                case EGift98::Grip:Calipers(Hand,Strength);break;
                case EGift98::Cell:Battery(Hand,Strength);break;
                case EGift98::Pull:Magnet(Hand,Strength);break;
                case EGift98::Wake:Jetstream(Hand,Strength,false);break;
                case EGift98::Spring:Piston(Hand,Strength);break;
                case EGift98::Guard:Shield(Hand,Strength);break;
                case EGift98::Combo:Silk(Hand,Strength);break;
                case EGift98::Cache:Box(Hand);break;
                default:break;
                }
            }
            double Amount=Smooth(Left*5.)*(Which==F.Ignite102?Smooth(Age*9.):1.);
            if(Amount<.999&&Which!=EGift98::Cache&&Which!=EGift98::Wing){
                const auto Seat=Mount(Ax,0.,Socket);
                for(auto& P:M.V)P=FMath::Lerp(Seat,P,Amount);
            }
        }
        if(F.Pop99>0.&&F.Picked99!=EGift98::Strip){
            double Phase=(.84-F.Pop99)/.84;
            for(double H:{-1.,1.}){
                auto A=Mount(Ax,H*Track,Socket*.62);
                Flecks(A,H,7,114.,41.,188.,GiftHue99(F.Picked99),0xFFEDB8,Window(Phase));
            }
        }
        if((B.Reward99>0.||F.Push>0.)&&Air.V.Num()<(Capacity-52)*4){
            double Reward=Smooth(FMath::Max(B.Reward99,F.Push)*4.);
            for(double H:{-1.,1.}){
                auto P=Mount(Ax,H*9.,11.);
                const uint32 Paint=B.Reward99>0.?0xD5EC8E:0x8BCAFF;
                Patch(P,167.,24.,Paint,.98*Reward);
                if(T-F.LastPad102<.68||B.Reward99>0.)Flecks(P,H,9,210.,32.,56.,Paint,0xFFCE91,Reward);
            }
        }
    }
};
