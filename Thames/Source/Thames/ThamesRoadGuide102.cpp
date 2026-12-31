#include "ThamesWalker.h"
#include "ThamesEvents96.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

// Distances on the sign and in the paint are wheel distances, not the shared
// gate parameter. At a fork those can be dozens of metres apart. No screen
// projection, HUD mask or collision proxies are needed to paint this course.
namespace ThamesWay102
{
    constexpr double MarkPitch102=83.;
    constexpr int Panels=80, Ring=Panels+8;
    constexpr int Budget=Panels*4*4;
    inline double Fade(double V)
    {
        V=FMath::Clamp(V,0.,1.);
        return V*V*(3.-2.*V);
    }
    inline FColor Pigment(FColor A,FColor B,double K)
    {
        auto L=[K](int X,int Y){return uint8(FMath::RoundToInt(X+(Y-X)*K));};
        return FColor(L(A.R,B.R),L(A.G,B.G),L(A.B,B.B));
    }
    struct FPainter
    {
        const FVector Origin;
        TArray<FVector> P;
        TArray<FVector2D> UV,Power;
        TArray<FColor> Dye;
        explicit FPainter(FVector At):Origin(At)
        {
            P.Reserve(Budget);UV.Reserve(Budget);Power.Reserve(Budget);Dye.Reserve(Budget);
        }
        void Point(FVector At,double U,double Distance,double Watt,FColor Col)
        {
            P.Add(At-Origin);
            UV.Emplace(U,Distance);
            // Clock phase does not vary between neighbours, so paint reads as
            // one static design and not as successive moving runway lights.
            Power.Emplace(-U*.60,Watt);Dye.Add(Col);
        }
        void Bake(UProceduralMeshComponent& Mesh)
        {
            if(Mesh.GetNumSections()>0){
                Mesh.UpdateMeshSection(0,P,{},UV,Power,{},{},Dye,{});
                return;
            }
            TArray<int32> Indices;
            Indices.Reserve(P.Num()*3/2);
            for(int i=0;i<P.Num();i+=4)Indices.Append({i,i+1,i+2,i,i+2,i+3});
            Mesh.CreateMeshSection(0,P,Indices,{},UV,Power,{},{},Dye,{},false);
        }
    };
}

void AThamesWalker::ClearGuide102()
{
    if(IsValid(RoadInk102))RoadInk102->DestroyComponent();
    RoadInk102=nullptr;
    LaneCache102.Reset();LaneFlag102=-1;
    PaintClock102=-1.;InkSpeed102=0.;
    Ride96.Cue102={};
}

void AThamesWalker::RoadGuide102(double Dt)
{
    using namespace ThamesWay102;
    using namespace ThamesCircuit96;
    auto& C=Ride96;
    if(!C.InMotion()||C.Length<=0.)return;
    const auto& Kit=C.Fx;
    const auto& R=C.Meta();
    const auto& B=Life.Rig.Bike;
    const bool Fork=Kit.WantCut;
    const bool Last=R.Sprint||C.Lap+1==C.Laps;
    const double Arc=C.Arc;
    const double Here=C.Miles98(Arc,Fork,Kit.Ways);
    const double Finish=C.Miles98(C.Length,Fork,Kit.Ways);
    auto& Hint102=C.Cue102;
    const double LastLimit=Hint102.Limit;
    Hint102={};
    // A single next direction. Ignore the unselected branch and merge short
    // repeated heading samples within a bend. The second cue is for S bends.
    for(const auto& Turn:Kit.Turns){
        if(Turn.Branch?!(Turn.Branch&Kit.Ways):C.InsideAt99(Turn.Arc,true)!=nullptr)continue;
        if(Turn.Cut!=(Fork&&R.InFork(Turn.Arc)))continue;
        double Gap=C.Miles98(Turn.Arc,Fork,Kit.Ways)-Here;
        if(Gap< -170.&&!Last)Gap+=Finish;
        if(Gap< -170.||Gap>13100.)continue;
        if(Gap<Hint102.Turn){
            Hint102.Next=Hint102.Turn;Hint102.NextAngle=Hint102.Angle;
            Hint102.Turn=Gap;Hint102.Angle=Turn.Angle;
        }else if(Gap<Hint102.Next){
            Hint102.Next=Gap;Hint102.NextAngle=Turn.Angle;
        }
    }
    Hint102.bTurn=Hint102.Turn<FMath::Clamp(4640.+B.Speed*2.5,4640.,12200.);
    if(C.Guide102==0){
        if(RoadInk102)RoadInk102->SetVisibility(false);
        return;
    }
    const int Flag=int(Fork)+2*int(Last)+4*C.Guide102;
    const bool Invalidate=LaneBits102!=Kit.Ways||LaneFlag102!=Flag;
    if(Invalidate){
        LaneCache102.Reset();LaneCache102.SetNum(Ring);
        LaneBits102=Kit.Ways;LaneFlag102=Flag;
    }
    const double Wet=FMath::Clamp((double(Life.PooledWater)-.35)/.65,0.,1.);
    const double Decel=Wet>0.?788.:883.;
    const double Grip=B.Drive.Corner99()*(Kit.Grip>0.?1.39:1.)*(1.-(Kit.Grip>0.?.025:.22)*Wet);
    InkSpeed102+=(B.Speed-InkSpeed102)*(1.-FMath::Exp(-11.*Dt));
    const double Pace=InkSpeed102;
    const double Stopping=Pace*Pace/(2.*Decel);
    const int First=FMath::FloorToInt(Here/MarkPitch102)-1;
    auto Fetch=[&](double M){
        const double A=C.Ahead98(0.,M,Fork,Kit.Ways);
        return C.At(Life,R.Sprint?FMath::Clamp(A,0.,C.Length):A);
    };
    // Rolling window lives on the track. Contact work is done ONLY at the
    // entering end; camera movement never retraces or moves existing marks.
    auto Datum=[&](int Index)->FDatum102& {
        auto& K=LaneCache102[(Index%Ring+Ring)%Ring];
        if(K.Tick==Index)return K;
        K={};K.Tick=Index;
        const double M=Index*MarkPitch102;
        K.Arc=C.Ahead98(0.,M,Fork,Kit.Ways);
        auto Local=R.Wrap(K.Arc,C.Length);
        K.Gap=(R.Sprint&&M<0.)||(Last&&M>Finish+MarkPitch102*.35);
        K.Branch=(Fork&&R.InFork(Local))||C.InsideAt99(Local,true)!=nullptr;
        const auto P=Fetch(M),A=Fetch(M-185.),B1=Fetch(M+185.);
        const auto T=(P-A).GetSafeNormal2D(),U=(B1-P).GetSafeNormal2D();
        const auto Tangent=(B1-A).GetSafeNormal2D();
        K.Across=FVector::UpVector^Tangent;
        const auto Left=(P-Fetch(M-525.)).GetSafeNormal2D();
        const auto Right=(Fetch(M+525.)-P).GetSafeNormal2D();
        K.Curvature=FMath::Abs(FMath::Atan2((T^U).Z,T|U));
        K.Apex=FMath::Atan2((Left^Right).Z,Left|Right);
        // Ease out the authored polyline joints. The displacement from the
        // playable line is deliberately capped near kerbs and traffic islands.
        const auto Q=(Fetch(M-96.)+Fetch(M+96.))*.5;
        K.Point=P+((Q-P)*.35).GetClampedToMaxSize(14.);
        if(!K.Gap){
            FHitResult Ground;
            const auto Reach=FVector(0.,0.,122.);
            if(const auto* Flyover106=Deck106(C.Course,Local,Kit.Ways)){
                K.Point.Z=P.Z;
                K.Across.Z=Flyover106->Cross(Local);
            }else if(Ray(K.Point+Reach,K.Point-Reach,Ground)&&FMath::Abs(Ground.ImpactNormal.Z)>.69){
                K.Point.Z=Ground.ImpactPoint.Z;
                K.Across.Z=-((K.Across.X*Ground.ImpactNormal.X+K.Across.Y*Ground.ImpactNormal.Y)/Ground.ImpactNormal.Z);
            }
            if(Fork&&R.InFork(Local)){
                const double D=R.Offset(Local);
                if(D>R.Toe-55.&&D<(R.Pier?R.Edge+445.:R.Lip+672.))K.Gap=true;
            }
            for(const auto& Pad:Kit.Marks){
                if(Pad.Kind!=EGift98::Strip&&Pad.Kind!=EGift98::Ramp)continue;
                if(!Pad.Track99(R,Fork,Kit.Ways,Inside99(C.Course)))continue;
                if(FMath::Abs(Local-Pad.Arc)>Pad.Radius*5.+270.)continue;
                if(FVector::DistSquared2D(P,Pad.At)<FMath::Square(Pad.Radius+38.)){K.Gap=true;break;}
            }
        }
        K.Point.Z+=3.9;
        return K;
    };
    PaintClock102+=Dt;
    if(!Invalidate&&RoadInk102&&PaintClock102<.042){
        // The arrow doesn't quantise with the 24 Hz geometry refresh.
        Hint102.Limit=LastLimit;
        Hint102.Brake=FMath::Clamp((Pace-LastLimit+60.)/400.,0.,1.);
        return;
    }
    PaintClock102=0.;
    auto* Glow=Cast<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Thames/Surfaces/M_Ribbon98.M_Ribbon98")).ResolveObject());
    if(!Glow)return;
    FPainter Coat(C.Staging);
    const int Count=Panels+1;
    FDatum102* Slice[Count];
    double Limit[Count],Weight[Count],Pinch[Count];
    FColor Dye[Count];
    double Entry=3050.;
    double Bend=0.;
    for(int I=Count-1;I>=0;--I){
        FDatum102& K=Datum(First+I);
        Slice[I]=&K;
        const double A=K.Curvature;
        double Safe=2850.;
        if(A>.02){
            Safe=FMath::Clamp(FMath::Sqrt(185.*802.*Grip/A),211.,2850.);
            if(A>.095)Safe=FMath::Min(Safe,FMath::Clamp(153.*Grip/A,211.,2850.));
            if(A>.17)Safe=FMath::Min(Safe,FMath::Sqrt(185.*690.*Grip/A));
        }
        // Backwards braking envelope, the same tyre coefficients as the assist.
        // This remains advisory when manual steering is in control.
        Entry=FMath::Min(Safe,FMath::Sqrt(Entry*Entry+2.*Decel*MarkPitch102));
        Limit[I]=Entry;
        Bend=FMath::Max(FMath::Abs(K.Apex),Bend*.914);
        K.Envelope=Bend;
    }
    Hint102.Limit=Limit[4];
    Hint102.Brake=FMath::Clamp((Pace-Limit[4]+60.)/400.,0.,1.);
    const double Span=FMath::Clamp(3060.+Pace*.94+Stopping*.22,3100.,6260.);
    for(int I=0;I<Count;++I){
        const auto& K=*Slice[I];
        const double Along=(First+I)*MarkPitch102-Here;
        const double Warning=Fade((Pace-Limit[I]+225.)/445.);
        const double Hard=Fade((Pace-Limit[I]-90.)/393.);
        const double Facing=Fade((K.Envelope-.028)/.155);
        const double Attention=FMath::Max(Facing,Warning);
        const double SpeedFade=Fade((Span-Along)/1170.);
        const double Near=Fade((Along-116.)/315.);
        const double Amp=C.Guide102==1?Attention:1.;
        const FColor Pearl=K.Branch?FColor(250,145,31):FColor(43,132,246);
        Dye[I]=Pigment(Pigment(Pearl,FColor(255,132,18),Warning),FColor(255,16,5),Hard);
        Pinch[I]=Hard;
        Weight[I]=K.Gap?0.:SpeedFade*Near*Amp*(.33+.18*Attention);
    }
    // Engraved feather, not a sequence of flat texture quads. A cut through
    // each four-piece spine gives its direction even in monochrome. Short
    // side vanes tighten into a double stitch inside a braking zone.
    for(int I=0;I<Panels;++I){
        const auto& A=*Slice[I];
        const auto& E=*Slice[I+1];
        const int Slot=((First+I)%4+4)%4;
        const double Pressure=FMath::Max(Pinch[I],Pinch[I+1]);
        const double Y=FMath::Clamp((FMath::Max(A.Envelope,E.Envelope)-.035)*3.4,0.,1.);
        const bool Split=(Slot/2==0&&Pressure>.48);
        const double Inlet=Slot==0?.43:0.;
        const double Outlet=Slot==3?.86:1.;
        const double Width=12.8+Y*3.7+Pressure*5.;
        const double Nose=Slot==3?24.:Slot==0?16.:5.;
        const bool Join=!A.Gap&&!E.Gap&&FMath::Abs(A.Point.Z-E.Point.Z)<42.;
        const double Att=Join?1.:0.;
        const auto Along=(E.Point-A.Point).GetSafeNormal();
        auto Put=[&](double T,double D,double Setback,double V,double Light){
            const auto Loc=FMath::Lerp(A.Point,E.Point,T)+FMath::Lerp(A.Across,E.Across,T)*D-Along*Setback;
            const double Strength=FMath::Lerp(Weight[I],Weight[I+1],T);
            Coat.Point(Loc,T,V,Att*Strength*Light,Pigment(Dye[I],Dye[I+1],T));
        };
        for(double Side:{-1.,1.}){
            const double W=Side*Width;
            const double N=Slot==0?0.:Slot==3?Nose:4.;
            const double Rake=Slot==0?16.:Slot==1?4.:Slot==2?4.:4.;
            const double Core=.018+.197*Pressure;
            // White inlay is suppressed where red needs to remain saturated.
            Put(Inlet,0.,0.,Core,1.);
            Put(Inlet,W,Rake,.48,.81);
            Put(Outlet,W,N,.48,.91);
            Put(Outlet,0.,0.,Core,1.);
            const double Accent=FMath::Clamp((Slot==0||Slot==3?.42*Y:0.)+(Split?1.:.15)*Pressure,0.,1.);
            const double L=Slot==3?.55:.1;
            const double L1=Slot==3?.97:.53;
            Put(L,W*1.18,0.,.25,Accent);
            Put(L,W*1.75,8.,.56,Accent);
            Put(L1,W*1.72,11.,.56,Accent);
            Put(L1,W*1.18,0.,.25,Accent);
        }
    }
    if(!RoadInk102){
        RoadInk102=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
        RoadInk102->SetMobility(EComponentMobility::Movable);
        RoadInk102->SetCanEverAffectNavigation(false);
        RoadInk102->SetGenerateOverlapEvents(false);
        RoadInk102->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        RoadInk102->SetCastShadow(false);
        RoadInk102->SetWorldLocation(C.Staging);
        RoadInk102->SetMaterial(0,Glow);
        Coat.Bake(*RoadInk102);
        RoadInk102->RegisterComponent();
        RoadInk102->SetComponentTickEnabled(false);
        THAMES_EVENT96(Display,TEXT("ROAD102 track=%d vertices=%d line=%d collision=off"),C.Course+1,Coat.P.Num(),C.Guide102);
    }else{
        RoadInk102->SetVisibility(true);
        Coat.Bake(*RoadInk102);
    }
}
