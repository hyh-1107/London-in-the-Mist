// A transient inspection stage. No pawns, physics, persistent lights, static
// scene proxies or map sections are added to the city. Share the bike palette.
#include "Components/PointLightComponent.h"

void FThamesGarage102::Release()
{
    Exhibit.Hide(true);Exhibit.Reset();
    if(Plinth.IsValid())Plinth->DestroyComponent();
    if(Mat.IsValid())Mat->DestroyComponent();
    Plinth.Reset();Mat.Reset();
    for(auto& Light:Fill){if(Light.IsValid())Light->DestroyComponent();Light.Reset();}
    bDrag=false;Last=-1;
}
void FThamesGarage102::Stage(AActor* Owner)
{
    using namespace ThamesRaceFrame98;
    if(!Owner||!Exhibit.Ready())return;
    const FVector Axis(1.,0.,0.),Right(0.,1.,0.),Up(0.,0.,1.);
    auto Bake=[&](ThamesRaceFrame98::FFrame& R,FTube& G){
        auto* Surface=NewObject<UProceduralMeshComponent>(Owner,NAME_None,RF_Transient);
        Surface->SetMobility(EComponentMobility::Movable);
        Surface->SetCanEverAffectNavigation(false);Surface->SetGenerateOverlapEvents(false);
        Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Surface->SetCastShadow(false);Surface->SetWorldLocation(Base);
        Surface->SetMaterial(0,Exhibit.Assets[0]->GetMaterial(0));
        Surface->CreateMeshSection(0,R.V,R.T,R.N,R.Albedo,R.Dye,R.Still,TArray<FVector2D>(),TArray<FColor>(),R.Tangents,false);
        G.Flush99(Surface);Surface->RegisterComponent();Surface->SetComponentTickEnabled(false);return Surface;
    };
    const bool First=!Plinth.IsValid();
    if(First){
    ThamesRaceFrame98::FFrame R(FVector::ZeroVector);
    FTube G(FVector::ZeroVector);
    constexpr FColor Milk102(242,218,191),Dawn102(176,202,229);
    // Dark reveal, chamfered concrete base and a rolled sweep behind the bike.
    auto Floor=[&](double A,double B,double U,double V,double H,int Finish){
        R.Quad({A,U,H},{A,V,H},{B,V,H},{B,U,H},Finish,Up);
    };
    Floor(-650.,300.,-1300.,1300.,-14.,Black);
    R.Quad({-650.,-1300.,510.},{-650.,1300.,510.},{420.,1300.,510.},{420.,-1300.,510.},Rubber,-Up);
    R.Quad({420.,-1300.,510.},{420.,1300.,510.},{420.,1300.,-30.},{420.,-1300.,-30.},Rubber,-Axis);
    for(double Side:{-1.,1.})
        R.Quad({-650.,Side*1297.,-22.},{425.,Side*1297.,-22.},{425.,Side*1297.,512.},{-650.,Side*1297.,512.},Rubber,-Right*Side);
    for(int I=-13;I<11;++I){
        const double A=I*64.,B=A+64.;
        const int Tone=I<-3?Black:Chalk;
        auto P=[](double T,double Y0){return FVector(153.+87.*FMath::Sin(T),Y0,73.-87.*FMath::Cos(T));};
        for(int J=0;J<19;++J){
            const double T0=J*UE_DOUBLE_HALF_PI/19.,T1=(J+1)*UE_DOUBLE_HALF_PI/19.;
            R.Quad(P(T0,A),P(T0,B),P(T1,B),P(T1,A),Tone,Up-Axis);
        }
        R.Quad({240.,A,73.},{240.,B,73.},{240.,B,451.},{240.,A,451.},Tone,-Axis);
        if(I<-3||I>=4){
            for(int K=0;K<8;++K)
                R.Bar({222.,A+8.*K,-14.},{222.,A+8.*K,427.},Right,4.2,7.,K%7?Black:27);
        }
    }
    // Fine vertical lighting ribs. No flickering race materials on broad panels.
    for(double U:{-308.,-226.,213.,285.}){
        R.Bar({198.,U,-14.},{198.,U,326.},Right,8.4,6.3,Black);
        R.Bar({193.,U,-13.},{193.,U,326.},Right,4.,4.,Bright);
        G.Beam({190.,U,-12.},{190.,U,319.},-Axis,2.5,U>0.?Milk102:Dawn102,.3f,.33f);
    }
    for(double U:{-131.,115.}){
        R.Bar({-350.,U,224.},{199.,U,224.},Right,12.8,5.1,Rubber);
        G.Beam({-336.,U,221.},{186.,U,221.},-Up,4.,Milk102,.5f,.46f);
    }
    // Matte turntable with concentric machined aluminium lip and index marks.
    auto P=[](double T,double H,double Radius){return FVector(Radius*FMath::Cos(T),Radius*FMath::Sin(T),H);};
    constexpr int Count=144;
    for(int J=0;J<Count;++J){
        const double A=J*2.*UE_DOUBLE_PI/Count,B=(J+1)*2.*UE_DOUBLE_PI/Count;
        const auto N=P(.5*(A+B),0.,1.);
        auto Ring=[&](double From,double To,double H,double Top,int Tone,FVector Normal){
            R.Quad(P(A,H,From),P(B,H,From),P(B,Top,To),P(A,Top,To),Tone,Normal);
        };
        Ring(.004,116.,-.13,-.13,Black,Up);
        Ring(116.,118.1,-.13,-.13,Rubber,Up);
        Ring(118.1,118.67,-.13,-.13,Bronze,Up);
        Ring(118.67,123.7,-.13,-.13,Black,Up);
        Ring(123.7,124.7,-.13,-1.12,Bright,Up+N);
        Ring(124.7,124.7,-1.12,-4.65,Black,N);
        Ring(124.7,124.7,-4.65,-5.9,Bronze,N);
        Ring(121.,121.,-5.9,-14.,Rubber,N);
        if(J%12!=11)G.Beam(P(A,-5.27,124.78),P(B,-5.27,124.78),N,.48,Milk102,.15f,.22f);
        if(J%3==0)R.Bar(P(A,-.038,119.33),P(A,-.038,J%12?120.78:122.2),Up,.068,J%12?.19:.41,Bright);
    }
    Plinth=Bake(R,G);
    THAMES_EVENT96(Display,TEXT("C102 workshop stage=%d"),R.T.Num()/3);
    }
    if(Mat.IsValid()){Mat->DestroyComponent();Mat.Reset();}
    const auto& Size=Exhibit.Size102();
    const bool Tiny=Exhibit.Drive.model99==4;
    const double Hub=Size.Back*.965;
    // A second transform rides with the bike. Two wheel contacts, an inset
    // stand with rubber fork, and wheel cradle remain in register as it turns.
    ThamesRaceFrame98::FFrame Foot(FVector::ZeroVector);FTube Blank(FVector::ZeroVector);
    for(int Slot=0;Slot<(Tiny?3:2);++Slot){
        const double Y0=Slot==0?Size.Front*.965:Hub;
        const double DX=Tiny&&Slot>0?(Slot==1?-20.18:20.18):0.;
        const int Steps=32;
        auto Q=[&](int K,double D,double Z){
            const double T=K*2.*UE_DOUBLE_PI/Steps;
            return FVector(DX+D*FMath::Sin(T)*3.85,Y0+D*FMath::Cos(T)*11.5,Z);
        };
        for(int I=0;I<Steps;++I)Foot.Quad(Q(I,.02,-.08),Q(I+1,.02,-.08),Q(I+1,1.,-.08),Q(I,1.,-.08),Rubber,Up);
    }
    if(!Tiny){
    Foot.Bar({-9.5,Hub-15.,.32},{9.5,Hub-15.,.32},Right,1.68,1.08,Black);
    for(double S:{-1.,1.}){
        const FVector Rear(9.1*S,Hub,Size.BackR);
        Foot.Bar(FVector(S*9.1,Hub-15.,.32),FVector(S*9.1,Hub+8.,.32),Axis,1.06,.76,Rubber);
        Foot.Bar(FVector(S*9.1,Hub-11.,.32),Rear,Axis,.86,.95,Black);
        Foot.Bar(FVector(S*9.1,Hub+7.,.32),Rear,Axis,.79,.94,Black);
        Foot.Bar(Rear,FVector(5.95*S,Hub,Size.BackR),Up,1.91,2.47,Bright);
    }
    }
    Mat=Bake(Foot,Blank);
    if(!First)return;
    for(int K=0;K<3;++K){
        auto* Lamp=NewObject<UPointLightComponent>(Owner,NAME_None,RF_Transient);
        Lamp->SetMobility(EComponentMobility::Movable);Lamp->SetCastShadows(false);
        Lamp->SetCanEverAffectNavigation(false);Lamp->SetIntensityUnits(ELightUnits::Lumens);
        Lamp->SetAttenuationRadius(475.f);Lamp->SetSourceRadius(K==0?52.f:38.f);
        Lamp->SetSoftSourceRadius(57.f);Lamp->SetSourceLength(K==0?72.f:46.f);
        Lamp->SetLightColor(K==0?FLinearColor(1.f,.88f,.76f):K==1?FLinearColor(.81f,.91f,1.f):FLinearColor(1.f,.81f,.65f));
        Lamp->SetIntensity(K==0?53.f:K==1?36.f:22.f);
        const FVector Spot=K==0?FVector(-112,89,186):K==1?FVector(114,28,132):FVector(-86,-119,103);
        Lamp->SetWorldLocation(Base+Spot);Lamp->RegisterComponent();Lamp->SetComponentTickEnabled(false);Fill[K]=Lamp;
    }
}
