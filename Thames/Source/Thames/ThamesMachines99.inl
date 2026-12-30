// Three frames cut around the shared 109 cm wheelbase. The hub, chain,
// hands and feet continue to use the reference rig and real wheel rotation.
namespace ThamesRaceFrame98 {
struct FMachine99: FFrame {
    FTube Stripe{FVector::ZeroVector};
    FMachine99():FFrame(FVector::ZeroVector){}
    int Enamel102=0;
    int Coat102(int Factory)const{
        return Enamel102==1?Bronze:Enamel102==2?Red:Enamel102==3?Bright:Factory;
    }
    // On the original steel roadster the choice is a real roll-top bag.
    // It attaches to the rear rack and never intersects the pedals.
    void Rack102(){
        const int Body102=Coat102(27);
        for(double Sign:{-1.,1.}){
            const double U=Sign*11.1;
            const FVector Along(0.,1.,0.);
            Bar(FVector(U,-50.,50.),FVector(U,-50.,69.),Along,23.,10.2,Body102);
            Bar(FVector(U,-50.,69.),FVector(U,-50.,72.2),Along,24.1,10.4,Black);
            Bar(FVector(U,-50.,68.4),FVector(U,-50.,70.),Along,24.12,10.74,Body102);
            for(double K:{-57.,-43.}){
                Bar(FVector(16.35*Sign,K,59.),FVector(16.35*Sign,K,70.4),Along,1.29,.57,Black);
                Bar(FVector(16.72*Sign,K,60.),FVector(16.72*Sign,K,61.82),Along,1.76,.39,Bright);
                Bar(FVector(4.93*Sign,K,72.2),FVector(16.6*Sign,K,72.2),Along,1.29,.53,Black);
            }
            Bar(FVector(16.34*Sign,-60.,53.),FVector(16.34*Sign,-40.,53.),FVector::UpVector,.61,.54,Chalk);
            Bar(FVector(U,-61.69,54.),FVector(U,-61.69,59.),FVector::ForwardVector,3.9,.66,Red);
        }
    }
    void Tube99(FVector A,FVector B,double R0,double R1,int Paint,int Steps99=12,double Flatten=1.)
    {
        const FVector W=(B-A).GetSafeNormal();
        if(W.IsNearlyZero())return;
        const FVector U=(W^(FMath::Abs(W.X)>.85?FVector::UpVector:FVector::ForwardVector)).GetSafeNormal();
        const FVector Y=W^U;
        auto Around=[&](int I){
            const double T0=UE_DOUBLE_PI*2.*I/Steps99;
            return U*FMath::Cos(T0)*Flatten+Y*FMath::Sin(T0);
        };
        for(int J=0;J<Steps99;++J){
            const FVector L=Around(J),R=Around(J+1);
            Quad(A+L*R0,B+L*R1,B+R*R1,A+R*R0,Paint,L+R);
            Quad(A+L*R0,A+R*R0,A+R*.016,A+L*.016,Paint,-W);
            Quad(B+L*R1,B+R*R1,B+R*.016,B+L*.016,Paint,W);
        }
    }
    // The aerofoils pivot on the rack behind the saddle. Their span changes
    // while banking or braking, without changing the rider collision capsule.
    void Foil99(double Hand){
        const FVector Z=FVector::UpVector;
        const FColor Mint99(109,201,220);
        auto V0=[&](double X,double Y,double H){return FVector(X*Hand,Y,H);};
        Tube99(V0(0,0,0),V0(20,-9,3),2.7,2.3,Black,9);
        Tube99(V0(1,-3,.7),V0(17,-24,2),1.47,1.1,Bronze,7);
        Tube99(V0(16,-3,2),V0(16,-32,1),1.72,1.5,Black,7);
        for(int I=0;I<4;++I){
            const auto Hub=V0(15.,-6.-I*7.96,2.1-I*1.26);
            const double Tip=109.-I*14.5;
            const auto Head=V0(Tip,-27.-I*15.,15.-4.3*I);
            auto S=[&](int J,double Pos,double Depth){
                const double U=J/8.;
                const double Span=7.3+U*3.5+FMath::Sin(U*UE_DOUBLE_PI)*4.3;
                const double Back=1.9+U*U*9.;
                const double Arch=FMath::Sin(U*UE_DOUBLE_PI);
                return FMath::Lerp(Hub,Head,U)+V0(-Back*Pos,-Span*Pos+Arch*2.,5.*Arch-Pos*(2.7+U*2.3)+Depth*(1.32-.71*U));
            };
            for(int J=0;J<8;++J){
                for(double Sign:{-1.,1.}){
                    const int Paint=Sign<0.?Black:J==7?Black:(I==1||I==2?Lacquer:Chalk);
                    auto Q=[&](double A,double B,int Dye0){
                        Quad(S(J,A,Sign),S(J+1,A,Sign),S(J+1,B,Sign),S(J,B,Sign),Dye0,Z*Sign);
                    };
                    Q(0.,.16,Bright);Q(.16,.79,Paint);Q(.79,.86,Bronze);Q(.86,1.,Black);
                }
                for(double Across102:{0.,1.})
                    Quad(S(J,Across102,-1.),S(J+1,Across102,-1.),S(J+1,Across102,1.),S(J,Across102,1.),Across102==1.?Black:Bronze,FVector(0.,1.-2.*Across102,0.));
                if(I==0||I==3)Stripe.Beam(S(J,.16,1.28),S(J+1,.16,1.28),Z,.98,Mint99,0.f,.42f);
                if(J==2||J==5||J==7){
                    Tube99(S(J,.15,1.)+Z*.062,S(J,.88,1.)+Z*.06,.194,.172,Black,5);
                    for(double Spot:{.24,.71}){
                        const auto Head99=S(J,Spot,1.);
                        Tube99(Head99,Head99+Z*.28,.46,.37,Bronze,6);
                    }
                }
                if(J==6){
                    auto Point99=[&](double K,double L){return FMath::Lerp(S(J,K,1.),S(J+1,K,1.),L)+Z*.113;};
                    for(double Offset99:{.0,.39}){
                        Quad(Point99(.21,.02+Offset99),Point99(.21,.2+Offset99),Point99(.76,.59+Offset99),Point99(.76,.41+Offset99),I==1?Chalk:Bronze,Z);
                    }
                }
            }
            Quad(S(8,0,-1.),S(8,1,-1.),S(8,1,1.),S(8,0,1.),Bright,V0(1.,0.,0.));
            Quad(S(0,0,-1.),S(0,1,-1.),S(0,1,1.),S(0,0,1.),Black,V0(-1.,0.,0.));
            Tube99(Hub-Z*2.,Hub+Z*2.8,2.78,2.41,Bronze,8);
            Tube99(Hub+Z*2.69,Hub+Z*3.11,1.29,1.27,Bright,6);
            Tube99(Hub-Z*.7,S(5,.16,-1.),1.63,.57,Black,6);
        }
    }
    void Hoop99(double X,double R0,double R1,int Paint,int Start=0,int End=72){
        auto P=[&](int I,double R){
            const double J=I*UE_DOUBLE_PI/36.;
            return FVector(X,R*FMath::Cos(J),R*FMath::Sin(J));
        };
        for(int J=Start;J<End;++J)
            Quad(P(J,R0),P(J+1,R0),P(J+1,R1),P(J,R1),Paint,FVector(X,0,0));
    }
    void Wheel99(int Kind,bool Rear99){
        const bool Disk=Kind==3&&Rear99;
        for(double S:{-1.,1.}){
            const int Paint=Kind==3?Black:Kind==2?Red:Lacquer;
            Hoop99(S*1.38,Disk?1.4:Kind==3?23.2:Kind==2?25.9:28.1,31.1,Black);
            Hoop99(S*1.49,29.8,30.69,Kind==3?Bronze:Paint);
            if(Disk){
                Hoop99(S*1.55,5.,7.,Bronze);
                for(int N0=0;N0<3;++N0){
                    Hoop99(S*1.59,18.9,24.5,Bronze,N0*24,N0*24+12);
                    Hoop99(S*1.62,25.5,26.8,Chalk,N0*24+5,N0*24+15);
                }
            }else if(Kind>1){
                for(int N0=0;N0<3;++N0)Hoop99(S*1.56,27.,28.4,Chalk,24*N0+2,24*N0+10);
                if(Kind==3)for(int M=0;M<3;++M){
                    double Angle=M*2.*UE_DOUBLE_PI/3.;
                    auto P=[&](double Len,double Phase){return FVector(S*1.55,Len*FMath::Cos(Angle+Phase),Len*FMath::Sin(Angle+Phase));};
                    Quad(P(2.,-.5),P(3.,.9),P(26.,.4),P(26.,.135),Black,FVector(S,0,0));
                }
            }
        }
        if(Kind==1)for(int Q=0;Q<42;++Q){
            const double T0=2.*UE_DOUBLE_PI*Q/42.;
            const FVector Along(0,FMath::Cos(T0),FMath::Sin(T0));
            Bar(Along*33.1+FVector(-2.3,0,0),Along*33.1+FVector(2.3,0,0),Along,1.42,1.68,Rubber);
        }
    }
#include "ThamesSpecials102.inl"
    void Chassis99(int Kind){
        const int Paint=Coat102(Kind==1?Lacquer:Kind==2?Chalk:Black);
        const int Trim=Enamel102?Black:Kind==1?Bronze:Kind==2?Red:Bronze;
        const FVector Pedal(0,5,30.5),Seat(0,-10,74),Head(0,41,83),Hub(0,44,74),Pin(0,-13,85);
        Tube99(Pedal,Seat,Kind==3?3.37:1.92,2.,Paint,14,Kind==3?1.66:1.);
        Tube99(Seat,Pin,1.48,1.29,Black,12);
        Tube99(Pedal,Hub,Kind==3?3.7:2.97,Kind==3?3.06:2.34,Paint,14,Kind==3?1.81:1.22);
        Tube99(Seat,Head,Kind==1?1.59:2.06,Kind==3?3.39:2.11,Paint,14,Kind==3?1.56:1.);
        Tube99(Hub,FVector(0,40.,90.),2.48,2.22,Paint);
        Tube99(FVector(-9,5,30.5),FVector(9,5,30.5),3.,3.,Black);
        Tube99(FVector(0,-21.4,86.),FVector(0,1,86.6),2.18,1.16,Black,14,.86);
        for(double S:{-1.,1.}){
            const FVector End(S*6.6,-47,34.);
            const FVector B(S*3.8,-22,86.3),F(S*1.5,-3,86.3);
            Tube99(B,F,3.14,1.46,Black,10,.77);
            Tube99(B+FVector(0,1,-1.9),F+FVector(0,0,-1.),.78,.45,Trim,7);
            Tube99(End,FVector(2.*S,5.,30.5),1.46,1.13,Paint,10,1.29);
            Tube99(End,FVector(S*1.2,-8,Kind==3?61:73),1.18,1.38,Paint,10,1.43);
            Tube99(FVector(S*2.,-8.,74.2),FVector(S*2.5,40.,84.4),.46,.61,Trim,7);
            const FVector A(S*3.32,11.,37.),H(S*3.,40.,69.);
            Tube99(A,H,.58,.46,Trim,8);
            if(Kind==3){
                Quad(FVector(S*2.85,6,34),FVector(S*2.76,-3,60),FVector(S*2.78,14,59),FVector(S*2.85,18,47),Black,FVector(S,0,0));
                for(int J=0;J<3;++J)Bar(FVector(S*3.,J*4.,49),FVector(S*3.,J*4.+2.,55),FVector::XAxisVector,.44,1.5,Bronze);
                Stripe.Beam(A,H,FVector::XAxisVector*S,.9,FColor(23,199,232),.6,.68);
            }
        }
        for(double H:{-.52,.52})Tube99(FVector(-8,-47,34+3.5*H),FVector(-8.,5.,30.5+10.*H),.31,.31,Bright,6);
        Tube99(FVector(-8,-47,34),FVector(-5.3,-47,34),3.5,3.1,Bright,13);
        // Bidon and contrasting cap.
        if(Kind!=3){
            // Bolt the cage to the seat tube, leaving room for the two cranks.
            for(double Side:{-1.,1.}){
                const FVector Base(0.,1.,41.4),Upper(0.,-2.1,51.),Bend(3.45*Side,8.,41.45),Lip(3.57*Side,8.2,52.8);
                Tube99(Base,Bend,.46,.46,Black,7);
                Tube99(Bend,Lip,.42,.42,Black,7);
                Tube99(Upper,Lip,.42,.42,Black,7);
                Tube99(Lip,FVector(0.,10.58,52.8),.42,.42,Bright,7);
            }
            Tube99(FVector(0.,10.,42.),FVector(0.,5.,58.),3.62,3.56,Chalk);
            Tube99(FVector(0.,5.,58.),FVector(0.,4.,61.),3.6,2.6,Trim);
            Tube99(FVector(0.,8.,48.),FVector(0.,7.35,50.1),3.68,3.68,Trim);
        }
        if(Kind==1){
            // Paired leather panniers, rack, stay bolts and rear lamp.
            for(double S:{-1.,1.}){
                Tube99(FVector(S*6.,-47.,34),FVector(S*6.,-64.,72.),.69,.52,Black,7);
                Bar(FVector(S*5.5,-66.,71.8),FVector(S*5.5,-10.,72.8),FVector::UpVector,1.4,1.41,Black);
                auto Strap=[&](double Y,double L,double H,double W,double Z,int C){
                    Bar(FVector(S*L,Y,51.),FVector(S*L,Y,51.+H),FVector::ForwardVector,W,Z,C);
                };
                Strap(-53.,11.4,18.,10.2,23.,27);
                Bar(FVector(S*11.4,-65.,68.9),FVector(S*11.4,-41.,68.9),FVector::UpVector,5.,11.4,Black);
                for(double Y:{-60.,-46.})Strap(Y,16.67,19.,1.24,2.18,Bronze);
                Bar(FVector(S*17.,-63.,57.),FVector(S*17.,-43.,57.),FVector::UpVector,2.,.76,Chalk);
            }
            Bar(FVector(-6.,-65.,72.),FVector(6.,-65.,72.),FVector::UpVector,3.6,3.1,Black);
            Stripe.Beam(FVector(-3.7,-66.9,72.),FVector(3.7,-66.9,72.),FVector(0,-1,0),2.18,FColor(255,21,8));
        }else{
            Bar(FVector(0,-22,84),FVector(0,-22,87),FVector::ForwardVector,5.,2.,Red);
            Stripe.Beam(FVector(-2.3,-23.4,85.),FVector(2.3,-23.4,85.),FVector(0,-1,0),1.42,FColor(255,32,12));
        }
    }
    void Cockpit99(int Kind){
        const int Paint=Coat102(Kind==1?Lacquer:Kind==2?Red:Black);
        const int Trim=Kind==2?Chalk:Bronze;
        Tube99(FVector(0,41,86),FVector(0,38,99),1.63,1.29,Black);
        Tube99(FVector(0,38,99),FVector(0,44,104),1.99,1.46,Black);
        Bar(FVector(-6,44,74),FVector(6,44,74),FVector::UpVector,3.82,3.65,Paint);
        for(double S:{-1.,1.}){
            const FVector Hub(S*5.6,62,34),Knee(S*5.5,51,56),Top(S*5.4,44.,75.);
            Tube99(Hub,Knee,1.04,Kind==1?1.96:1.46,Paint,12,1.29);
            Tube99(Knee,Top,1.68,1.97,Kind==1?Bright:Paint,12,1.24);
            Tube99(Knee,Knee+FVector(0,-1.3,3.3),2.,2.03,Trim);
            const FVector Out(S*16.,42.,105.),Grip99(S*25.,34.,105.8);
            Tube99(FVector(0,44.,104.),Out,1.59,1.32,Black);
            Tube99(Out,Grip99,1.31,1.25,Black);
            Tube99(FVector(S*19.,39.,105.),FVector(S*30.,31.,105.8),1.68,1.61,Kind==2?Red:Black);
            Tube99(FVector(S*28.,32.34,105.7),FVector(S*29.,31.7,105.8),1.82,1.8,Trim);
            Tube99(FVector(S*18.,41.,104.6),FVector(S*22.,45.,100.),.5,.43,Bright,7);
            Tube99(FVector(S*22.,45.,100.),FVector(S*24.,39.,97.),.48,.38,Bright,7);
            if(Kind==2){
                const FVector B(S*23,40,97),K(S*24.,35.,92.);
                Tube99(Grip99,B,1.34,1.34,Red);
                Tube99(B,K,1.34,1.34,Red);
                Tube99(K,FVector(S*24,27,91.5),1.34,1.34,Red);
            }
            if(Kind==3){
                Tube99(FVector(S*8.,44.,104.),FVector(S*6.8,64.,108.),1.07,.83,Black);
                Tube99(FVector(S*6.8,64.,108.),FVector(S*6.1,69.,110.),1.1,.9,Bronze);
                Bar(FVector(S*9.,40.,105.5),FVector(S*9.,46.,105.5),FVector::UpVector,1.51,6.37,Rubber);
            }
        }
        Bar(FVector(0,37.5,102.),FVector(0,45.,104.),FVector::ForwardVector,6.8,1.95,Black);
        Stripe.Beam(FVector(-2.,39.,103.6),FVector(2.,39.,103.6),FVector::UpVector,.72,FColor(41,225,174));
    }
};
}
void FThamesCycle::HideDetail99(bool Destroy){
    for(auto& Ref:Build99)if(auto* Part=Ref.Get()){
        if(Destroy){Part->DestroyComponent();Ref.Reset();}
        else if(Part->IsVisible())Part->SetVisibility(false);
    }
    if(Destroy)Shape99=-1;
}
void FThamesCycle::Detail99(AActor* Owner,const FTransform& Base,const FQuat& Turn,const FVector& Pivot)
{
    const int Kind=Drive.model99;
    const int Cut102=Kind+Livery102*ThamesCycles102::Count;
    if(Shape99!=Cut102){HideDetail99(true);Shape99=Cut102;}
    if(FoilTime99<=0.)for(int I99=4;I99<6;++I99)if(Build99[I99].IsValid()&&Build99[I99]->IsVisible())Build99[I99]->SetVisibility(false);
    for(int J=Kind||Livery102?0:4;J<(FoilTime99>0.?6:4);++J){
        if(Kind==0&&J>0&&J<4)continue;
        auto* Piece=Build99[J].Get();
        if(!Piece){
            ThamesRaceFrame98::FMachine99 Mesh;
            Mesh.Enamel102=Livery102;
            if(Kind>=4&&J<4){
                if(J>=2)Mesh.Rim102(Kind,J==3);else Mesh.Special102(Kind,J==1);
            }else if(!J&&!Kind)Mesh.Rack102();else if(J==0)Mesh.Chassis99(Kind);else if(J==1)Mesh.Cockpit99(Kind);else if(J<4)Mesh.Wheel99(Kind,J==2);else Mesh.Foil99(J==4?1.:-1.);
            Piece=NewObject<UProceduralMeshComponent>(Owner,NAME_None,RF_Transient);
            Piece->SetMobility(EComponentMobility::Movable);
            Piece->SetCanEverAffectNavigation(false);Piece->SetGenerateOverlapEvents(false);
            Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);Piece->SetCastShadow(true);
            Piece->SetWorldTransform(Base);Piece->SetMaterial(0,Assets[0]->GetMaterial(0));
            Piece->CreateMeshSection(0,Mesh.V,Mesh.T,Mesh.N,Mesh.Albedo,Mesh.Dye,Mesh.Still,TArray<FVector2D>(),TArray<FColor>(),Mesh.Tangents,false);
            Mesh.Stripe.Flush99(Piece);
            Piece->RegisterComponent();Piece->SetComponentTickEnabled(false);
            Build99[J]=Piece;
            THAMES_EVENT96(Display,TEXT("R99 chassis=%d part=%d tris=%d"),Kind,J,Mesh.T.Num()/3);
        }
        if(J>=4){
            const double Hand=J==4?1.:-1.;
            const double Extend=FMath::Clamp(FoilTime99*4.8,0.,1.);
            const double Fold=17.+44.*FMath::Square(1.-Extend)+(bBrake?26.:0.)+FMath::Clamp(Roll*Hand*.25,-5.,5.);
            const FQuat Unfurl(FVector::YAxisVector,-Hand*FMath::DegreesToRadians(Fold));
            Piece->SetWorldTransform(FTransform(Base.GetRotation()*Unfurl,Base.TransformPosition(FVector(0.,-39.,78.+Size102().SeatRise)),Base.GetScale3D()));
            if(!Piece->IsVisible())Piece->SetVisibility(true);
            continue;
        }
        const FVector Local=J==0?FVector::ZeroVector:J==1?Pivot:J==2?Center102(false):Pivot+Turn.RotateVector(Center102(true));
        const FQuat Rotation=(J==1||J==3?Turn:FQuat::Identity)*(J>=2?FQuat(FVector::XAxisVector,-Wheel*34./Center102(J==3).Z):FQuat::Identity);
        Piece->SetWorldTransform(FTransform(Base.GetRotation()*Rotation,Base.TransformPosition(Local),Base.GetScale3D()));
        if(!Piece->IsVisible())Piece->SetVisibility(true);
    }
}
