#include "ThamesWalker.h"
#include "ThamesEvents96.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

namespace ThamesRaceFrame98
{
    // Reuse the roadster's material palette. One short-lived draw section per race;
    // none of these elements is stored in the London partitions or the HLODs.
#include "ThamesLamp98.inl"
    enum :int { Lacquer=18, Black=12, Bright=20, Bronze=10, Rubber=19, Red=22, Chalk=21, Warning107=509, Marker107=473 };
    struct FFrame
    {
        FVector Origin;
        TArray<FVector> V,N;
        TArray<int32> T;
        TArray<FVector2D> Albedo,Dye,Still;
        TArray<FProcMeshTangent> Tangents;
        bool RacePaint107=false;
    explicit FFrame(FVector Centre):Origin(Centre){}
        void Quad(FVector A,FVector B,FVector C,FVector D,int Shade,FVector Face)
        {
            const FVector X=(B-A).GetSafeNormal();
            const FVector Cross=((B-A)^(D-A)).GetSafeNormal();
            if(Cross.IsNearlyZero())return;
            const bool Reverse=(Cross|Face)>0.;
            const FVector Normal=Reverse?Cross:-Cross;
            const int Base=V.Num();
            for(const FVector& P:{A,B,C,D})
            {
                V.Add(P-Origin);N.Add(Normal);
                Albedo.Emplace(((P-A)|X)*.01,((P-A)|(Normal^X))*.01);
                if(RacePaint107){
                const int Ink107=Shade==Warning107||Shade==Marker107?Shade:Shade==Bright?346:Shade==Rubber?208:230;
                Dye.Emplace((Ink107+.5)/512.,0.);
            }
            else Dye.Emplace(80.5/512.,-Shade-.074);
            Still.Emplace(.9375,1.);
                Tangents.Emplace(X,false);
            }
            if(Reverse)T.Append({Base,Base+2,Base+1,Base,Base+3,Base+2});
            else T.Append({Base,Base+1,Base+2,Base,Base+2,Base+3});
        }
        void Bar(FVector A,FVector B,FVector Axis,double Thick,double Deep,int Shade)
        {
            const FVector D=(B-A).GetSafeNormal();
            const FVector Z=(D^Axis).GetSafeNormal()*Deep*.5;
            const FVector Y=(Z^D).GetSafeNormal()*Thick*.5;
            if(Z.IsNearlyZero())return;
            for(double S:{-1.,1.})
            {
                const FVector Q=Y*S,H=Z*S;
                Quad(A+Q+Z,B+Q+Z,B+Q-Z,A+Q-Z,Shade,Q);
                Quad(A+Y+H,B+Y+H,B-Y+H,A-Y+H,Shade,H);
                const FVector E=S>0.?B:A;
                Quad(E+Y+Z,E+Y-Z,E-Y-Z,E-Y+Z,Shade,D*S);
            }
        }
        void Platform(FVector From,FVector End,double Wide,double Foot,bool Roof)
        {
            const FVector Z=FVector::UpVector;
            const FVector X=(End-From).GetSafeNormal2D(),Y=Z^X;
            const double Length=FVector::Dist2D(From,End);
            const int Sections=FMath::CeilToInt(Length/102.);
            const double Half=Wide*.5;
            auto P=[&](double Along,double Across,double Height)
            {return FMath::Lerp(From,End,Along/Length)+Y*Across+Z*Height;};
            for(int J=0;J<Sections;++J)
            {
                const double A=J*Length/Sections,B=(J+1)*Length/Sections;
                Quad(P(A,-Half,0),P(B,-Half,0),P(B,Half,0),P(A,Half,0),Roof?Black:Rubber,Z);
                Quad(P(A,-Half,-8),P(B,-Half,-8),P(B,Half,-8),P(A,Half,-8),Black,-Z);
                Bar(P(A,-Half,-2.4),P(A,Half,-2.4),X,2.6,5.7,Bright);
                for(double S:{-1.,1.})
                {
                    const double Edge=S*(Half-5.);
                    Bar(P(A,Edge,-3.7),P(B,Edge,-3.7),Y,11.,9.,J%2?Bronze:Chalk);
                    Bar(P(A,S*(Half-18.),-13.),P(B,S*(Half-18.),-13.),Y,13.,14.,Black);
                    Quad(P(A+2.,S*(Half-26.),.4),P(B-2.,S*(Half-26.),.4),
                        P(B-2.,S*(Half-19.),.4),P(A+2.,S*(Half-19.),.4),J%3?Chalk:Red,Z);
                    // Slim diagonal anti-slip paint.
                    if(!Roof&&J%2==1)
                        Quad(P(A+7.,S*(Half-37.),.6),P(A+43.,0.,.65),P(A+60.,0.,.65),P(A+24.,S*(Half-37.),.6),Chalk,Z);
                    const auto Top=P(A,Edge,-12.);
                    if(Top.Z-Foot>34.&&J%2==0)
                    {
                        const FVector Bottom(Top.X,Top.Y,Foot-4.);
                        Bar(Bottom,Top,X,9.,9.,Bright);
                        Bar(Bottom,Bottom+Z*8.,X,30.,30.,Black);
                        if(J+2<Sections)
                        {
                            const auto Next=P(A+2.*Length/Sections,Edge,-12.);
                            Bar(Bottom+Z*14.,Next,X,5.,6.,Bronze);
                            if(Top.Z-Foot>142.)Bar(Top-Z*12.,FVector(Next.X,Next.Y,Foot+14.),X,4.,5.,Black);
                        }
                    }
                }
            }
            Bar(P(Length,-Half,-6),P(Length,Half,-6),X,6.,11.,Bronze);
        }
        void Pad(const ThamesCircuit96::FMark98& M)
    {
        using namespace ThamesCircuit96;
        const bool Board=M.Kind==EGift98::Ramp;
        const FVector Up=FVector::UpVector,Y=Up^M.Dir;
        const int Plates99=Board?4:M.Cut?5:M.Branch?6:9;
        const double R=M.Radius;
        auto P=[&](double A,double S,double H){return M.At+M.Dir*A+Y*S+Up*(H+A*M.Slope+M.Cross106*S+(Board?(A/R+1.)*15.5:0.));};
        // Sprint lanes are recessed pairs of directional blades. The tyre
        // path remains visible between them. A jump has a full load surface.
        if(Board){
            Quad(P(-R,-126.,1.1),P(-R,126.,1.1),P(R,126.,1.1),P(R,-126.,1.1),Rubber,Up);
            Quad(P(R,-126.,0.),P(R,126.,0.),P(R,126.,-31.),P(R,-126.,-31.),Black,M.Dir);
        }
        const int Pairs=Board?3:FMath::Max(2,Plates99/2);
        const double Pitch=2.*R/Pairs;
        for(double Side:{-1.,1.}){
            if(Board)Quad(P(-R,126.*Side,0.),P(R,126.*Side,0.),P(R,126.*Side,-31.),P(-R,126.*Side,-.8),Bronze,Y*Side);
            for(int I=0;I<Pairs;++I){
                const double A=-R+I*Pitch;
                const double W=105.*Side;
                auto Slice=[&](double X,double Z,double Length,int Tone){
                    Quad(P(A+X,W,Z),P(A+X+68.,24.*Side,Z),P(A+X+68.+Length,24.*Side,Z),P(A+X+Length,W,Z),Tone,Up);
                };
                Slice(10.,1.45,79.,Black);
                Slice(14.,1.69,3.2,Board?Bronze:Bright);
                Slice(45.,1.72,6.5,Board?Chalk:Lacquer);
                Slice(73.,1.75,10.,Board?Bronze:Bright);
                for(int J=0;J<5;++J){
                    const double U=A+10.+J*Pitch*.19;
                    Quad(P(U,116.*Side,1.8),P(U+Pitch*.138,116.*Side,1.8),
                        P(U+Pitch*.138,124.*Side,1.8),P(U,124.*Side,1.8),J==4?Bright:Black,Up);
                }
            }
            if(Board)Bar(P(-R,Side*122.,.1),P(R,Side*122.,.1),Y,7.,3.1,Bronze);
        }
    }
};
}
#include "ThamesViaduct106.inl"
#include "ThamesBarricade107.inl"
void AThamesWalker::CreateRaceKit98()
{
    using namespace ThamesCircuit96;
    auto& C=Ride96;const auto& R=C.Meta();
    if(RaceKit98||!C.InMotion())return;
    const auto* Bike=Life.Rig.Bike.Assets[0].Get();
    if(!Bike)return;
    C.Rails107.Reset();
    ThamesRaceFrame98::FFrame Mesh(C.Staging);
    ThamesRaceFrame98::FTube GridLight106(C.Staging);
    ThamesRaceFrame98::GridFurniture106(Mesh,GridLight106,C);
    ThamesRaceFrame98::Finish106(Mesh,GridLight106,C);
    for(const auto& M:C.Fx.Marks)
        if(M.Kind==EGift98::Strip||M.Kind==EGift98::Ramp)Mesh.Pad(M);
    if(R.Split())
    {
        FVector A=R.Cut.Sample(R.Toe),B=R.Cut.Sample(R.Lip);
        B.Z=A.Z+R.Rise;
        Mesh.Platform(A,B,R.Width,A.Z-1.,false);
        if(R.Pier)
        {
            A=R.Cut.Sample(R.Lip+572.);B=R.Cut.Sample(R.Edge);A.Z=B.Z=R.Roof;
            Mesh.Platform(A,B,R.Width*1.08,R.Pier,true);
        }
    }
    if(Mesh.V.IsEmpty())return;
    auto* Kit=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
    RaceKit98=Kit;
    Kit->SetMobility(EComponentMobility::Movable);
    Kit->SetCanEverAffectNavigation(false);Kit->SetGenerateOverlapEvents(false);
    Kit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Kit->SetCastShadow(false);
    Kit->SetWorldLocation(Mesh.Origin);
    Kit->SetMaterial(0,Bike->GetMaterial(0));
    Kit->CreateMeshSection(0,Mesh.V,Mesh.T,Mesh.N,Mesh.Albedo,Mesh.Dye,Mesh.Still,
        TArray<FVector2D>(),TArray<FColor>(),Mesh.Tangents,false);
    GridLight106.Build(Kit,C,Life);
    ThamesRaceFrame98::Lenses106(Kit,C);
    Kit->RegisterComponent();
    Kit->SetComponentTickEnabled(false);
    // Short independent bounds make frustum/occlusion culling effective on a
    // 2 km bridge. Race fixtures are independent of London partition cells.
    int Tri106=0;
    for(const auto& Road106:Decks106(C.Course))
    {
        const int N=FMath::Max(1,FMath::CeilToInt((Road106.To-Road106.From)/39600.));
        for(int Part=0;Part<N;++Part){
            const FVector O106=C.Lane98(Life,FMath::Lerp(Road106.From,Road106.To,(Part+.5)/N),false,Road106.Way);
            ThamesRaceFrame98::FFrame P106(O106);
            ThamesRaceFrame98::FTube Edge106(O106);
            ThamesRaceFrame98::Roadbed106(P106,Edge106,C,Life,Road106,Part,N);
            auto* Section=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
            Sections106.Add(Section);
            Section->SetMobility(EComponentMobility::Movable);Section->SetCanEverAffectNavigation(false);
            Section->SetCollisionEnabled(ECollisionEnabled::NoCollision);Section->SetGenerateOverlapEvents(false);
            Section->SetCastShadow(false);Section->SetWorldLocation(O106);
            Section->SetMaterial(0,Bike->GetMaterial(0));
            Section->CreateMeshSection(0,P106.V,P106.T,P106.N,P106.Albedo,P106.Dye,P106.Still,
                TArray<FVector2D>(),TArray<FColor>(),P106.Tangents,false);
            Edge106.Flush99(Section);
            Section->RegisterComponent();Section->SetComponentTickEnabled(false);
            Tri106+=(P106.T.Num()+Edge106.Tri.Num())/3;
        }
    }
    THAMES_EVENT96(Display,TEXT("R106 build course=%d sections=%d triangles=%d deck=%d"),C.Course+1,Sections106.Num(),Tri106,Decks106(C.Course).Num());
    auto* Enamel107=Cast<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Thames/Surfaces/M_Solid.M_Solid")).ResolveObject());
    if(!Enamel107)Enamel107=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Thames/Surfaces/M_Solid.M_Solid"));
    int32 Links107=0,Groups107=0,GuardTriangles107=0;
    const auto Mount107=[&](ThamesRaceFrame98::FFrame& Rail){
        if(Rail.T.IsEmpty())return;
        auto* Section=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
        Sections106.Add(Section);
        Section->SetMobility(EComponentMobility::Movable);
        Section->SetCanEverAffectNavigation(false);
        Section->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Section->SetGenerateOverlapEvents(false);
        Section->SetCastShadow(false);Section->SetWorldLocation(Rail.Origin);
        Section->SetMaterial(0,Enamel107?Enamel107:Bike->GetMaterial(0));
        Section->CreateMeshSection(0,Rail.V,Rail.T,Rail.N,Rail.Albedo,Rail.Dye,Rail.Still,
            TArray<FVector2D>(),TArray<FColor>(),Rail.Tangents,false);
        Section->SetCullDistance(20700.f);
        Section->RegisterComponent();Section->SetComponentTickEnabled(false);
        ++Groups107;GuardTriangles107+=Rail.T.Num()/3;
    };
    int32 Current107=INDEX_NONE;
    ThamesRaceFrame98::FFrame Block107(C.Staging);
    for(const auto& Piece:ThamesRaceFrame98::Closures107){
        if(Piece.Route!=C.Course)continue;
        if(Current107!=Piece.Batch){
            Mount107(Block107);
            Block107=ThamesRaceFrame98::FFrame(Piece.A);
            Block107.RacePaint107=Enamel107!=nullptr;
            Current107=Piece.Batch;
        }
        ThamesRaceFrame98::Lock107(Block107,C.Rails107,Piece);
        ++Links107;
    }
    Mount107(Block107);
    THAMES_EVENT96(Display,TEXT("R107 guards route=%d links=%d sections=%d triangles=%d solids=%d"),
        C.Course+1,Links107,Groups107,GuardTriangles107,C.Rails107.Segments.Num());
    if(bBatch&&FParse::Param(FCommandLine::Get(),TEXT("THWheelAudit"))){
        ThamesRaceFrame98::Check107(C.Rails107);
    }
    int Boards99=0,Bands99=0;
    for(const auto& P:C.Fx.Marks){Boards99+=int(P.Kind==EGift98::Ramp);Bands99+=int(P.Kind==EGift98::Strip);}
    THAMES_EVENT96(Display,TEXT("R99 setup course=%d splits=%d boards=%d strips=%d items=%d"),C.Course+1,
        Inside99(C.Course).Num()+int(R.Split()),Boards99+int(R.Split()),Bands99,C.Fx.Marks.Num()-Boards99-Bands99);
    THAMES_EVENT96(Display,TEXT("RIBBON98 frame route=%d triangles=%d sections=%d points=%d"),C.Course+1,Mesh.T.Num()/3,Kit->GetNumSections(),C.Fx.Marks.Num());
}
void AThamesWalker::RemoveRaceKit98()
{
    auto& F=Ride96.Fx;
    ClearGuide102();
    EndTrail102();
    if(RaceKit98){RaceKit98->DestroyComponent();RaceKit98=nullptr;}
    for(auto& Part106:Sections106)if(Part106)Part106->DestroyComponent();
    Sections106.Reset();
    Ride96.Rails107.Reset();
    // Leaving a timed ride on a temporary structure must not leave an
    // invisible bridge, a floating rider, or a race bonus on the street.
    if((F.OnDeck||F.OnPier)&&!bInAir)
    {
        bFreeDrop=true;LeaveLedge(FVector::ZeroVector);
    }
    F.OnDeck=F.OnPier=false;F.Push=F.Tune=F.Grip=0.;
    Life.Rig.Bike.Rise99=Life.Rig.Bike.FoilTime99=0.;
    for(auto& Item99:Pickup99)if(IsValid(Item99))Item99->DestroyComponent();
    for(auto& PickupMat102:Claim102)if(IsValid(PickupMat102))PickupMat102->DestroyComponent();
    Claim102.Reset();
    Pickup99.Reset();PickupIndex99.Reset();
}
#include "ThamesPickup102.inl"
// Nearby race-only containers share a small pool. The angular brass housing,
// illuminated inlay and central pickup are all depth-tested in the city.
void AThamesWalker::PickupMeshes99()
{
    using namespace ThamesCircuit96;
    using namespace ThamesRaceFrame98;
    const auto& C=Ride96;
    if(!C.InMotion()||!RaceKit98)return;
    const auto* Model=Life.Rig.Bike.Assets[0].Get();
    if(!Model)return;
    const auto& F=C.Fx;
    const double Now99=double(GetWorld()->GetTimeSeconds());
    const auto Branches=Inside99(C.Course);
    int Slot99=0;
    for(int I=0;I<F.Marks.Num()&&Slot99<6;++I){
        const auto& M=F.Marks[I];
        if(M.Spent||M.Kind==EGift98::Strip||M.Kind==EGift98::Ramp||M.Arc<C.Arc-650.||M.Arc>C.Arc+8050.)continue;
        // Before a divide the two physical prizes should both be visible.
        if(M.Arc-C.Arc<680.&&!M.Track99(C.Meta(),F.WantCut,F.Ways,Branches))continue;
        if(FVector::DistSquared(Feet,M.At)>FMath::Square(7110.))continue;
        if(Slot99>=Pickup99.Num()){
            auto* Body99=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
            Body99->SetMobility(EComponentMobility::Movable);
            Body99->SetCanEverAffectNavigation(false);Body99->SetGenerateOverlapEvents(false);
            Body99->SetCollisionEnabled(ECollisionEnabled::NoCollision);Body99->SetCastShadow(false);
            auto* PickupMat102=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
            PickupMat102->SetMobility(EComponentMobility::Movable);PickupMat102->SetCanEverAffectNavigation(false);
            PickupMat102->SetGenerateOverlapEvents(false);PickupMat102->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            PickupMat102->SetCastShadow(false);PickupMat102->SetWorldLocation(M.At);
            PickupMat102->RegisterComponent();PickupMat102->SetComponentTickEnabled(false);Claim102.Add(PickupMat102);
            Body99->SetWorldLocation(M.At+FVector(0,0,110.));Body99->RegisterComponent();
            Body99->SetComponentTickEnabled(false);Pickup99.Add(Body99);PickupIndex99.Add(-1);
        }
        auto* Gem99=Pickup99[Slot99].Get();
        if(PickupIndex99[Slot99]!=I){
            PickupIndex99[Slot99]=I;
            ThamesRaceFrame98::FFrame Box99(FVector::ZeroVector);
            FTube Light99(FVector::ZeroVector);
            const uint32 Hue99=GiftHue99(M.Kind);
            const FColor Paint99(uint8(Hue99>>16),uint8((Hue99>>8)&255),uint8(Hue99&255));
            ThamesInlay102::Strike(Box99,Light99,M.Kind,Paint99);
            ThamesRaceFrame98::FTube Base(FVector::ZeroVector);
            ThamesInlay102::Spot(Base,Paint99);
            auto* Mat102=Claim102[Slot99].Get();
            Mat102->SetWorldTransform(FTransform(FRotator(FMath::RadiansToDegrees(FMath::Atan(M.Slope)),M.Dir.Rotation().Yaw,0.),M.At));
            Base.Flush99(Mat102);
            Gem99->SetMaterial(0,Model->GetMaterial(0));
            Gem99->CreateMeshSection(0,Box99.V,Box99.T,Box99.N,Box99.Albedo,Box99.Dye,Box99.Still,
                TArray<FVector2D>(),TArray<FColor>(),Box99.Tangents,false);
            Light99.Flush99(Gem99);
            THAMES_EVENT96(Display,TEXT("R99 loot_mesh=%d slot=%d tri=%d glow=%d"),int(M.Kind),Slot99,Box99.T.Num()/3,Gem99->GetNumSections());
        }
        const double Beat=Now99*3.42+I*.71;
        const double Range99=FVector::Dist2D(Feet,M.At);
        const bool Empty99=F.Pocket==EGift98::Strip||(F.Magnet99>0.&&F.Extra99==EGift98::Strip);
        const double Pull99=Empty99?FMath::Clamp(1.-Range99/(F.Magnet99>0.?1670.:465.),0.,1.):0.;
        // A full pocket leaves an unclaimed token on the course. Once passed,
        // it must not drift between a following camera and the rider. Keep
        // the painted target and its swept pickup test at their exact anchor.
        const double Ahead106=M.Arc-C.Arc;
        const double Approach106=FMath::Min(Range99,Ahead106);
        const double Rise106=FMath::SmoothStep(Empty99?62.:168.,Empty99?497.:725.,Approach106);
        const FVector Aim106=FMath::Lerp(M.At,Feet,.55*FMath::Square(Pull99));
        const FVector Position=Aim106+FVector(0,0,9.+Rise106*(100.+FMath::Sin(Beat)*7.));
        // Bound apparent size in first person and when a wall compresses the chase camera.
        const double Cap106=FMath::Max(0.,(FVector::Distance(Position,CameraPosition)-49.)/934.);
        const double Scale106=FMath::Min(Cap106,Rise106*(1.+.13*Pull99));
        const bool Face106=Scale106>.042;
        if(Face106){
            const FRotator Angle99(3.+FMath::Sin(Beat)*3.,M.Dir.Rotation().Yaw+FMath::Sin(Beat*.47)*12.,FMath::Cos(Beat)*3.);
            Gem99->SetWorldTransform(FTransform(Angle99,Position,FVector(Scale106)));
        }
        if(Gem99->IsVisible()!=Face106)Gem99->SetVisibility(Face106);
        const bool Spot106=Ahead106>=-195.;
        if(Claim102[Slot99]->IsVisible()!=Spot106)Claim102[Slot99]->SetVisibility(Spot106);
        ++Slot99;
    }
    for(int S=Slot99;S<Pickup99.Num();++S){
        if(Pickup99[S]->IsVisible())Pickup99[S]->SetVisibility(false);
        if(Claim102[S]->IsVisible())Claim102[S]->SetVisibility(false);
    }
}

#include "ThamesMachines99.inl"

#include "ThamesPalm100.inl"
#include "ThamesStudio102.inl"
