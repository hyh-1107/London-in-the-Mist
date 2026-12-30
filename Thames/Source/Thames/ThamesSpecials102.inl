// Included inside FMachine99. Round over tyre shoulders, rim recesses and hub
// caps explicitly. The trike's two driven wheels share a single rotating mesh.
    void Rim102(int Kind,bool IsFront)
    {
        const auto& P=ThamesCycles102::Item(Kind);
        const double R=IsFront?P.FrontR:P.BackR;
        const bool Twin=Kind==4&&!IsFront;
        const double Tyre=Kind==4?3.35:Kind==7?1.27:Kind==5?2.01:2.42;
        const int End=R>43.?80:R>=22.?56:40;
        auto Point=[End](double X,double A,double Radius){
            const double U=2.*UE_DOUBLE_PI*A/End;
            return FVector(X,Radius*FMath::Cos(U),Radius*FMath::Sin(U));
        };
        const int Colour=Coat102(Kind==4?Red:Kind==5?Bronze:Kind==6?Red:Bronze);
        for(int Slot=0;Slot<(Twin?2:1);++Slot){
            const double DX=Twin?(Slot?21.:-21.):0.;
            auto Span=[&](double X0,double X1,double R0,double R1,int Tone,int Start=0,int Stop=0){
                for(int I=Start;I<(Stop?Stop:End);++I){
                    const FVector A=Point(DX+X0,I,R0),B=Point(DX+X1,I,R1),C=Point(DX+X1,I+1,R1),E=Point(DX+X0,I+1,R0);
                    const auto Face=FVector(R0-R1,0.,0.)+Point(0.,I+.5,X1-X0);
                    Quad(A,B,C,E,Tone,X0<0.&&X1<0.?-Face:Face);
                }
            };
            // A continuous tyre, rounded tread and turned rim rather than flat discs.
            const double In=R-1.64*Tyre;
            Span(-Tyre*.46,Tyre*.46,R,R,Rubber);
            for(double S:{-1.,1.}){
                Span(S*.46*Tyre,S*.89*Tyre,R,R-.37*Tyre,Rubber);
                Span(S*.89*Tyre,S*Tyre,R-.37*Tyre,R-1.1*Tyre,Rubber);
                Span(S*Tyre,S*.87*Tyre,R-1.1*Tyre,In,Kind==4?Chalk:Kind==7?Bronze:Black);
                Span(S*.86*Tyre,S*.65*Tyre,In,In-.65,Bright);
                Span(S*.65*Tyre,S*.58*Tyre,In-.65,In-1.65,Colour);
                for(int I=0;I<End;I+=End/2)Span(S*.67*Tyre,S*.63*Tyre,In-.68,In-1.27,Chalk,I+3,I+6);
            }
            Span(.58*Tyre,-.58*Tyre,In-1.65,In-1.65,Bright);
            Tube99({DX-4.3,0,0},{DX+4.3,0,0},Kind==4?3.8:2.44,Kind==4?3.8:2.44,Bright,12);
            const int N0=Kind==4?5:Kind==7&&IsFront?40:20;
            for(int I=0;I<N0;++I){
                const double Sector=double(End)/N0*I,S=(I%2?-1.:1.);
                if(Kind==4){
                    for(double J:{-1.,1.}){
                        const double K=DX+1.32*J;
                        Quad(Point(K,Sector-1.65,2.4),Point(K,Sector+.7,2.4),Point(K,Sector+1.84,In-1.32),Point(K,Sector-.33,In-1.32),Colour,FVector(J,0,0));
                        Quad(Point(K,Sector-.33,In-1.32),Point(K,Sector-1.65,2.4),Point(DX,Sector-1.65,2.4),Point(DX,Sector-.33,In-1.32),Colour,Point(0.,Sector-End*.25,1.));
                    }
                }else{
                    const auto A=Point(DX+S*2.24,Sector-S*2.,1.84);
                    const auto H=Point(DX,Sector,In-1.55);
                    Bar(A,H,FVector::XAxisVector,.21,.27,Kind==7?Bright:I%4?Black:Bright);
                    if(I%10==1)Bar(FMath::Lerp(A,H,.60),FMath::Lerp(A,H,.83),FVector::XAxisVector,.94,1.24,Kind==7?Bronze:Chalk);
                }
            }
            for(double S:{-1.,1.})Tube99({DX+S*4.,0,0},{DX+S*5.22,0,0},Kind==4?3.2:1.6,1.3,Colour,9);
        }
    }
    void Special102(int Kind,bool IsFork)
    {
        const auto& Size=ThamesCycles102::Item(Kind);
        const bool Small=Kind==4,Mini=Kind==5,Cargo=Kind==6,Vintage=Kind==7;
        const int Tone=Coat102(Small?Lacquer:Mini?Chalk:Black);
        const int Edge=Small?Chalk:Vintage?Bronze:Bright;
        const FVector X=FVector::XAxisVector,Y=FVector::YAxisVector,Z=FVector::ZAxisVector;
        const double Rise=Size.SeatRise;
        const FVector Pedal(0,Size.CrankY,Size.CrankZ),Saddle(0,-13.,86.+Rise),RearHub(0.,Size.Back,Size.BackR),FrontHub(0.,Size.Front,Size.FrontR);
        const FVector Head(0.,42.,Vintage?113.:87.+Rise),Lower(0.,44.,Vintage?109.:75.+Rise),Grip(0.,34.,105.8+Rise);
        auto Rail=[&](FVector A,FVector B,double R,int K){Tube99(A,B,R,R,K,10);};
        auto Case=[&](FVector Mid,double W,double L,double H,int K){
            Bar(Mid-Z*H*.5,Mid+Z*H*.5,X,W,L,K);
        };
        if(IsFork){
            const auto Steerer=Head+Z*(Vintage?5.7:11.);
            Rail(Head,Steerer,1.39,Edge);
            Rail(Steerer,Grip,1.54,Black);
            Rail(Grip-X*14.,Grip+X*14.,1.3,Edge);
            for(double Sign:{-1.,1.}){
                const FVector Offset=X*Sign;
                Rail(Grip+Offset*9.,Grip+Offset*25.,1.19,Edge);
                Rail(Grip+Offset*19.,Grip+Offset*30.,1.81,Vintage?27:Rubber);
                Rail(Grip+Offset*29.,Grip+Offset*30.6,1.83,Edge);
                const auto Pivot=Grip+Offset*17.6;
                Rail(Pivot,Pivot+Y*3.-Z,1.29,Black);
                Rail(Pivot+Y*3.-Z,Pivot+Y*4.+Offset*9.-Z*1.44,.5,Bright);
                // Curved stay with a wide high-wheeler fork to clear the tread.
                const auto A=Lower+Offset*6.76;
                const auto B=FrontHub+Offset*6.72;
                Rail(Lower,A,1.72,Tone);
                const auto Elbow=FMath::Lerp(A,B,.65)+Y*(Vintage?4.:-2.);
                Tube99(A,Elbow,1.7,1.34,Tone);
                Tube99(Elbow,B,1.34,1.,Tone);
                Rail(B+Offset*1.03,B-Offset*1.79,1.82,Edge);
                const auto Lead=Pivot+Y*4.-Z;
                const auto Arc=Lead-Offset*3.+Y*5.7-Z*(Vintage?4.6:13.);
                Rail(Lead,Arc,.27,Black);Rail(Arc,Head+Offset*3.,.27,Black);
            }
            if(Small){
                // A brass bell, cream horn and the front number plate.
                const auto B=Grip-X*14.;
                Tube99(B+Z*1.,B+Z*4.4,3.25,1.13,Bronze,16);
                Rail(B+Z*4.4,B+Z*5.,.67,Black);
                const auto H=Grip+X*12.+Z*3.;
                Rail(H,H-Z*3.,1.,Bright);
                Tube99(H-Y*6.,H-Y*2.,2.15,3.,Red);Tube99(H-Y*2.,H+Y,3.,1.04,Red);
                Tube99(H,H+Y*7.,.8,3.97,Chalk);Rail(H+Y*6.85,H+Y*7.43,4.19,Red);
                Case(Head+Y*3.9,15.,.9,10.6,Chalk);
                for(double W:{-1.,1.})Case(Head+FVector(W*2.3,4.5,0.),1.35,.43,6.3,Red);
            }else{
                Rail(Head+Y*1.,Head+Y*6.,3.24,Black);Rail(Head+Y*6.,Head+Y*6.48,2.88,Chalk);
                Stripe.Beam(Head+FVector(-2.,6.97,0.),Head+FVector(2.,6.97,0.),Y,1.82,FColor(255,221,164),0.f,.48f);
            }
            return;
        }
        // Crank, split rear stays and saddle. No auxiliary colliders on clothing.
        const FVector Stem=Saddle+Y*4.-Z*(Small?14.:27.);
        Rail(Pedal,Stem,Small?2.45:2.19,Tone);
        Rail(Stem,Saddle,1.55,Edge);Rail(Stem-Z*1.4,Stem+Z*1.3,2.62,Black);
        Rail(Lower,Head+Z*3.,2.52,Tone);
        Rail(Head+Z*2.8,Head+Z*4.,2.62,Edge);
        Rail(Pedal-X*8.,Pedal+X*8.,3.26,Black);
        for(double S:{-1.,1.}){
            const auto Hub=RearHub+X*(S*6.8);
            Rail(Hub,Pedal+X*S*2.,Small?1.8:1.1,Tone);
            Rail(Hub,Stem+X*S,Small?1.33:.89,Tone);
            Rail(Saddle+FVector(4.*S,-6.,-3.),Saddle+FVector(2.3*S,4.,-3.),.74,Bright);
            Tube99(Saddle+FVector(3.75*S,-8.,0.),Saddle+FVector(1.5*S,7.,0.),4.94,1.98,Small?Chalk:Vintage?27:Black,14,.54);
            Rail(RearHub+FVector(-7.,0,3.4*S),Pedal+FVector(-7.,0,5.39*S),.36,Black);
        }
        Rail(RearHub-X*8.,RearHub+X*8.,1.64,Black);
        if(Small){
            Rail(Pedal,Lower,3.53,Tone);
            Tube99(FMath::Lerp(Pedal,Lower,.57),FMath::Lerp(Pedal,Lower,.75),3.76,3.76,Chalk);
            Rail(RearHub-X*21.,RearHub+X*21.,2.12,Bright);
            // Slatted toy-box and two rounded upright side rails.
            Case({0.,-44.,33.},28.,21.,2.6,Chalk);
            for(double S:{-1.,1.}){
                Rail({13.*S,-50.,33.},{13.*S,-50.,49.},.86,Bronze);
                Rail({13.*S,-33.8,33.},{13.*S,-33.8,49.},.86,Bronze);
                for(int K=0;K<3;++K)Case({S*13.,-42.,36.+K*5.},1.46,19.,3.8,Tone);
                Rail({S*8.,-38.,15.},{S*8.,-44.,33.},1.34,Black);
                Case({S*11.,-52.4,41.},2.65,1.,4.7,Bronze);
                Rail({S*14.,-17.,24.},{S*14.,-32.,24.},2.86,Chalk);
                Rail({S*14.,-32.,24.},{S*13.,-38.,15.},1.27,Tone);
                Rail({S*14.,-18.,24.},{S*3.55,-18.,21.},1.09,Tone);
            }
            for(int K=0;K<3;++K)Case({0.,-52.2,36.+K*5.},25.,1.6,3.8,Chalk);
            // Small polished pennant on a flexible mast. Offset left from the rider.
            const FVector Heel102(13.,-50.,34.), Tip102(29.,-65.,146.);
            Rail(Heel102,Tip102,.45,Bright);
            Rail(Heel102,FMath::Lerp(Heel102,Tip102,.13),1.13,Black);
            Rail(Tip102-Z*.88,Tip102+Z*.88,1.05,Bronze);
            const FVector Fall102=(Heel102-Tip102)*.125;
            const FVector Fly102(11.8,-19.,-2.9);
            for(double Sign:{-1.,1.}){
                auto FlagPoint=[&](double U,double Across102){return Tip102+Fly102*U+Fall102*(.5+(Across102-.5)*(1.-U*.96));};
                for(int Stripe102=0;Stripe102<3;++Stripe102){
                    const double Across102=Stripe102/3.,V1=(Stripe102+1)/3.;
                    Quad(FlagPoint(0.,Across102),FlagPoint(1.,Across102),FlagPoint(1.,V1),FlagPoint(0.,V1),Stripe102==1?Chalk:Red,X*Sign);
                }
            }
        }else if(Mini){
            Rail(Stem,Lower,3.85,Tone);
            const auto Lock=FMath::Lerp(Stem,Lower,.54);
            Rail(Lock-Z*4.62,Lock+Z*4.22,3.72,Black);
            Rail(Lock-X*4.6,Lock+X*4.6,1.29,Edge);
            Case(Lock+FVector(4.68,-3.,0.),1.11,8.2,2.41,Chalk);
            for(double Sign:{-1.,1.}){
                const FVector Eye=RearHub+X*(Sign*4.3)+Z*26.;
                Rail(Stem-Z*8.+X*Sign,Eye,.92,Edge);
                Rail(Eye,RearHub+X*(Sign*4.2),.89,Bright);
            }
            Rail(Pedal,Lock,1.54,Tone);
            for(double S:{-1.,1.})Rail(RearHub+X*(S*4.),RearHub+X*(S*4.)-Y*10.+Z*26.4,.66,Black);
            Case(RearHub+Z*26.,11.6,25.,1.4,Black);Case(RearHub+Z*26.-Y*12.6,6.1,.72,2.9,Red);
        }else if(Cargo){
            Rail(Pedal,Lower,2.84,Tone);
            Rail(Stem+Z*5.,Head-Z*2.,2.,Tone);
            Rail(FMath::Lerp(Stem+Z*5.,Head-Z*2.,.4),FMath::Lerp(Stem+Z*5.,Head-Z*2.,.73),2.17,Chalk);
            // Leather dispatch bags, reflective tape, strapped wicker box with post.
            for(double S:{-1.,1.}){
                Rail({S*6.,-54.,34.},{S*8.,-69.,73.},.77,Black);
                Rail({S*6.,-54.,34.},{S*8.,-38.,73.},.77,Black);
                const FVector P0(S*13.8,-55.,57.);
                Case(P0,12.7,27.,29.,Tone);
                Case(P0+Z*13.,13.8,28.,3.9,27);
                Case(P0-Y*13.6,11.8,.53,2.3,Chalk);
                for(double K:{-1.,1.}){
                    Case(P0+X*(S*6.57)+Y*(K*8.),.89,1.9,28.,Black);
                    Case(P0+X*(S*7.)+Y*(K*8.)+Z*5.,1.07,2.6,2.7,Bronze);
                }
                Rail({S*5.4,44.,68.},{S*11.5,73.,68.},.88,Black);
                Rail({S*5.4,44.,68.},Lower+Z*.52,1.15,Black);
                Rail({S*10.,65.,68.},Lower+Z*1.71,.86,Edge);
            }
            Case({0.,-55.,73.},23.,33.,2.,27);
            Case({0.,66.,69.},33.,23.,2.,27);
            for(double S:{-1.,1.}){
                Case({0.,66.+S*11.,78.},33.,1.3,17.,27);
                Case({S*16.,66.,78.},1.2,23.,17.,27);
                for(int K=0;K<4;++K){
                    Case({0.,66.+S*11.8,72.+K*4.},33.,.76,1.2,Bronze);
                    Case({S*16.8,66.,72.+K*4.},.86,23.,1.2,Bronze);
                }
            }
            Case({-6.5,66.,79.},15.,16.,20.,Bronze);
            Case({-6.5,66.,89.15},2.21,16.,.59,Chalk);
            for(int Q=0;Q<4;++Q)Case({8.,60.+Q*3.5,79.-Q*.86},11.,2.84,24.-Q*1.05,Q%2?Chalk:Bright);
        }else{
            // High-wheeler: offset loop and two stout arch stays bypass the
            // leading 108 cm wheel. It retains a chain and a separate crank.
            Rail(Pedal,Pedal+FVector(0.,1.,21.),2.36,Black);
            for(double S:{-1.,1.}){
                FVector L=RearHub+X*(S*5.6);
                for(int I=1;I<=20;++I){
                    const double Tip102=I/20.,U=1.-Tip102;
                    const auto H=FVector(5.6*S,0.,0.)+RearHub*U*U+FVector(0,-28.,119.)*(2.*Tip102*U)+Head*Tip102*Tip102;
                    Rail(L,H,I<7?1.21:1.69,Tone);
                    if(I%5==0)Rail(H,L*.31+H*.69,1.86,Bronze);
                    L=H;
                }
            }
            Rail(Head-X*6.,Head+X*6.,2.13,Bronze);
            const FVector Bridge=RearHub*.3721+FVector(0.,-28.,119.)*.4758+Head*.1521;
            Rail(Bridge-X*5.7,Bridge+X*5.7,1.46,Bronze);
            Rail(Stem,Bridge,1.34,Bronze);
            Rail(Saddle-Y*5.,Bridge,.95,Tone);
            Rail({0.,-42.,45.},{0.,-38.,53.},1.14,Black);
            Case({0.,-42.,45.},22.,5.,1.1,Bronze);
            Case({0.,-38.,53.},21.,3.9,1.33,Bronze);
        }
    }
