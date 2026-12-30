#include "ThamesWalker.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "ThamesEvents96.h"

// Two depth-tested sections: painted fittings and soft vapour. No allocation of
// particle components per item. Powers cannot inject light into the street,
// cast shadows, raise camera shake, attract input or affect movement queries.
namespace ThamesSlip102
{
    constexpr int Capacity=240;
    #include "ThamesFinish102.inl"
    inline FColor Pigment(uint32 C){return FColor(C>>16,(C>>8)&255,C&255);}
    inline double Smooth(double V){V=FMath::Clamp(V,0.,1.);return V*V*(3.-2.*V);}
    struct FFilaments
    {
        TArray<FVector> V;
        TArray<FVector2D> UV,Timing;
        TArray<FColor> C;
        FVector Eye;
        FColor Tint=FColor::White;
        float Gain=1.f;
        explicit FFilaments(FVector From):Eye(From){
            V.Reserve(Capacity*4);UV.Reserve(Capacity*4);Timing.Reserve(Capacity*4);C.Reserve(Capacity*4);
        }
        FFilaments()=default;
        // M_Ribbon can sample the outer soft lobe on its own. Where the
        // opening is away from the centre the material has no white core.
        void Mist(FVector A,FVector B,double W0,double W1,double A0,double A1,double Centre=.38)
        {
            if(V.Num()+8>Capacity*4||A0+A1<.008||W0+W1<.01)return;
            const auto D=((B-A)^(Eye-A)).GetSafeNormal();
            if(D.IsNearlyZero())return;
            for(double H:{-1.,1.}){
                V.Append({A,A+D*W0*H,B+D*W1*H,B});
                UV.Append({{0.,Centre},{0.,.99},{1.,.99},{1.,Centre}});
                Timing.Append({{0.,A0*Gain},{0.,A0*Gain},{-.6,A1*Gain},{-.6,A1*Gain}});
                for(int i=0;i<4;++i)C.Add(Tint);
            }
        }
        void Stroke(FVector A,FVector B,float Width,float W0,float W1,float Taper=.83f)
        {
            if(V.Num()>=Capacity*4||Width<=.01||W0+W1<.011)return;
            const auto N=((B-A)^(Eye-A)).GetSafeNormal()*Width;
            if(N.IsNearlyZero())return;
            V.Append({A-N,A+N,B+N*Taper,B-N*Taper});
            UV.Append({{0.,-1.},{0.,1.},{1.,1.},{1.,-1.}});
            Timing.Append({{0.,W0*Gain},{0.,W0*Gain},{-.6,W1*Gain},{-.6,W1*Gain}});
            for(int i=0;i<4;++i)C.Add(Tint);
        }
        void Bake(UProceduralMeshComponent& Body)
        {
            if(!V.Num()){Body.SetVisibility(false);return;}
            Body.SetVisibility(true);
            V.SetNumZeroed(Capacity*4);
            UV.SetNumZeroed(Capacity*4);
            Timing.SetNumZeroed(Capacity*4);
            C.SetNumZeroed(Capacity*4);
            if(Body.GetNumSections()==0){
                TArray<int32> T;T.Reserve(Capacity*6);
                for(int J=0;J<4*Capacity;J+=4)T.Append({J,J+1,J+2,J,J+2,J+3});
                Body.CreateMeshSection(0,V,T,{},UV,Timing,{},{},C,{},false);
            }else Body.UpdateMeshSection(0,V,{},UV,Timing,{},{},C,{});
        }
    };
    #include "ThamesSlipKit102.inl"
}

void AThamesWalker::EndTrail102()
{
    if(IsValid(Slip102))Slip102->DestroyComponent();
    Slip102=nullptr;
}

void AThamesWalker::SpawnTrail102(double /*Dt*/)
{
    using namespace ThamesSlip102;
    using namespace ThamesCircuit96;
    const auto& C=Ride96;
    const auto& F=C.Fx;
    const auto& B=Life.Rig.Bike;
    const double Clock=C.Time;
    const double TimeIn=Clock-F.CueAt102;
    const double Delayed=Clock-F.EchoAt102;
    const bool Quiet=UI.bReduced100;
    const auto Action=F.Ignite102;
    const bool Spark=Action==EGift98::Cache&&TimeIn<1.12;
    const bool Launch=Action==EGift98::Spring&&TimeIn<1.25;
    if(!C.InMotion()||(!Spark&&!Launch&&!F.Soaring&&F.Nitro<=0.&&F.Grip<=0.&&F.Tunnel99<=0.&&
        F.Shield99<=0.&&F.Combo99<=0.&&F.EMP99<=0.&&F.Push<=0.&&F.Infinite99<=0.&&F.Magnet99<=0.
        &&F.Rebound99<=0.&&F.Pop99<=0.&&F.Echo99<=0.&&B.Reward99<=0.)){
        if(Slip102&&Slip102->IsVisible())Slip102->SetVisibility(false);
        return;
    }
    const auto Origin=B.OriginAt(Feet);
    const auto R=FRotator(0.,B.Heading,0.);
    const double Factor=FMath::Clamp(B.Speed/2530.,.05,1.);
    const FVector Eye=R.UnrotateVector(CameraPosition-Origin);
    // The component copies all section data on the game thread. Scratch
    // storage is reused; our history excludes warps, resets and camera turns.
    static FFilaments Brush;
    static FFittings Rack;
    static FTrace102 Line;
    Brush.Eye=Eye;Brush.V.Reset();Brush.C.Reset();Brush.UV.Reset();Brush.Timing.Reset();
    Brush.Gain=(Quiet?.52f:.96f)*(Options.bThird?1.f:.72f);
    Rack.Begin();
    Line.Add(this,Clock,Origin,R);
    FShow102 Show{Brush,Rack,Line,B,F,R,Origin,Clock,Quiet?0.:Clock,TimeIn,Delayed,Factor,
        FMath::Clamp(B.Roll*.027,-1.,1.),Quiet,Options.bThird,bInAir};
    Show.Render();
    if(!Brush.V.Num()&&Rack.V.Num()){
        Brush.V.AddZeroed(4);Brush.UV.AddZeroed(4);Brush.C.AddZeroed(4);Brush.Timing.AddZeroed(4);
    }
    if(Rack.Full||Brush.V.Num()>=Capacity*4){
        static double Previous102=-1.;
        if(Clock<Previous102||Clock>Previous102+.5){
            THAMES_EVENT96(Display,TEXT("F102 budget action=%d fittings=%d air=%d"),int(Action),Rack.V.Num()/4,Brush.V.Num()/4);
            Previous102=Clock;
        }
    }
    if(!Slip102){
        const auto Path=FSoftObjectPath(TEXT("/Game/Thames/Surfaces/M_Ribbon98.M_Ribbon98"));
        auto* Material=Cast<UMaterialInterface>(Path.ResolveObject());
        if(!Material||!Brush.V.Num())return;
        Slip102=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
        Slip102->SetMobility(EComponentMobility::Movable);
        Slip102->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Slip102->SetCanEverAffectNavigation(false);Slip102->SetGenerateOverlapEvents(false);
        Slip102->SetCastShadow(false);Slip102->SetMaterial(0,Material);
        Slip102->SetWorldTransform(FTransform(R,Origin));
        Brush.Bake(*Slip102);Rack.Flush(*Slip102,B.Assets[0].Get());
        Slip102->RegisterComponent();Slip102->SetComponentTickEnabled(false);
        THAMES_EVENT96(Display,TEXT("POWER102 depth=1 max_tri=%d"),(Capacity+FFittings::Budget)*2);
    }else{
        Slip102->SetWorldTransform(FTransform(R,Origin));
        Brush.Bake(*Slip102);Rack.Flush(*Slip102,B.Assets[0].Get());
    }
}
