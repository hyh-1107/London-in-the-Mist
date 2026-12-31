// The pole table is versioned separately from the map. Existing street fixtures
// keep their original base, poles, visors and collision. Only lenses are relit.
#include "ThamesJunction105.h"
#include "ThamesDistrict.h"
#include "ThamesEvents96.h"
#include "ThamesCivic104.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Serialization/MemoryReader.h"
#include "HAL/PlatformFileManager.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

bool FThamesJunction105::Read(FThamesLife& Life)
{
    FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Atlas100/Signals105.bin"));
#if WITH_EDITOR
    Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("../build/City105/Signals105.bin"));
#endif
    FPaths::NormalizeFilename(Path);
    TUniquePtr<IFileHandle> Handle(FPlatformFileManager::Get().GetPlatformPhysical().OpenRead(*Path));
    if(!Handle||Handle->Size()<24||Handle->Size()>4*1024*1024)return false;
    TArray<uint8> Bytes;Bytes.SetNumUninitialized(int32(Handle->Size()));
    if(!Handle->Read(Bytes.GetData(),Bytes.Num()))return false;
    FMemoryReader Data(Bytes);
    char MarkId[4];Data.Serialize(MarkId,4);
    int32 Version=0,Count=0,Poles=0,Lanes=0,Controls=0;
    Data<<Version<<Count<<Poles<<Lanes<<Controls;
    if(FMemory::Memcmp(MarkId,"Q105",4)!=0||Version!=1||Count<=0||Count>2000||Poles<1||Poles>15000||
        Lanes<1||Lanes>4096||Controls<1||Controls>20000)return false;
    auto Position=[&](FVector& P){
        FVector3f V(0.f);
        Data<<V.X<<V.Y<<V.Z;
        P=FVector(V);
        return !Data.IsError()&&!P.ContainsNaN()&&P.SizeSquared()<1.e12;
    };
    Places.SetNum(Count);
    for(auto& J:Places){
        int32 Seed=0,Dual=0;float X=0,Y=0,Width=0;
        Data<<Seed<<Dual<<X<<Y<<Width;
        if(Data.IsError()||Seed<0||Seed>123473||Dual<0||Dual>1||!FMath::IsFinite(X+Y+Width)||
            FMath::Abs(X)+FMath::Abs(Y)>1.e6||Width<0.f||Width>3200.f)return false;
        J.Clock=ThamesSignals105::Plan(Seed,Dual!=0,Width);
        J.Centre=FVector2D(X,Y);
    }
    Posts.SetNum(Poles);
    for(auto& P:Posts){
        Data<<P.Kind<<P.Link<<P.Arm;
        if(P.Kind<0||P.Kind>4||!Position(P.At)||(P.Kind<3?!Places.IsValidIndex(P.Link):P.Link!=-1)||P.Arm<0||P.Arm>1)return false;
        Data<<P.Face<<P.Height<<P.Foot;
        if(Data.IsError()||!FMath::IsFinite(P.Height+P.Face+P.Foot)||P.Height<0||P.Height>1300||
           FMath::Abs(P.Face)>361.f||FMath::Abs(P.Foot)>1000.f||(P.Kind>=3&&P.Pedestrian()))return false;
    }
    Strips.SetNum(Lanes);
    for(int32 I=0;I<Lanes;++I){
        auto& C=Strips[I];
        int32 Length=0;
        Data<<C.Link<<C.Seed<<Length;
        if(!Places.IsValidIndex(C.Link)||Length<2||Length>300||C.Seed<0||C.Seed>123473)return false;
        C.Route.SetNum(Length);
        double Width=0.;
        for(int32 K=0;K<Length;++K){
            if(!Position(C.Route[K]))return false;
            if(K>0)Width+=FVector::Dist(C.Route[K-1],C.Route[K]);
        }
        if(Width<295.||Width>Places[C.Link].Clock.span+1.)return false;
        Places[C.Link].Crossings.Add(I);
    }
    Approaches.SetNum(128);
    for(int32 I=0;I<Controls;++I){
        Gate G;int32 Lane=-1;float Span=0.;
        Data<<Lane<<G.Link<<G.Arm<<G.Stop<<G.Extent<<Span;
        if(Data.IsError()||!Approaches.IsValidIndex(Lane)||!Places.IsValidIndex(G.Link)||G.Arm<0||G.Arm>1||
           !FMath::IsFinite(G.Stop+G.Extent+Span)||G.Stop<0.||G.Stop>Span||Span<100.||G.Extent<0.||G.Extent>8000.)return false;
        if(Life.bStreet95){
            const Run* R=Life.Runs95.FindByPredicate([Lane](const Run& V){return (V.bLimited104?V.Line104+6:V.Number104)==Lane;});
            // Life may have the original five services only (local traffic disabled).
            if(R&&FMath::Abs(R->Loop-Span)>.84)return false;
        }
        Approaches[Lane].Add(G);
    }
    if(!Data.AtEnd()||Data.IsError())return false;
    THAMES_EVENT96(Display,TEXT("SITES105 places=%d posts=%d paths=%d gates=%d"),Count,Poles,Lanes,Controls);
    return true;
}

void FThamesJunction105::Populate(FThamesQuarter104& Town)const
{
    using namespace City104;
    // Share meshes, clothing, activation cells and the existing crowd budget.
    // One reservation at each proven, traversable strip, never a global pawn.
    for(int32 I=0;I<Strips.Num();++I){
        const auto& Route=Strips[I];
        const int32 N=Town.Schedule.Num();
        FCall& C=Town.Schedule.AddDefaulted_GetRef();
        C.Address=int32(Area::Lane)*10000+9300+I;
        C.Seed=191000+Route.Seed;
        C.Body=uint8((Route.Seed*19+I)%12);
        C.Rules=City104::Motion;
        C.Period=19.1f;
        C.Height=.939f+float((Route.Seed*29)%102)*.001f;
        C.Offset=float(Route.Seed%937)*.001f;
        C.N=Route.Route.Num();C.First=Town.Knots.Num();C.Signal105=Route.Link;
        for(int32 K=0;K<C.N;++K){
            const FVector& W=Route.Route[K];
            if(K>0)C.Length+=float(FVector::Distance(W,Route.Route[K-1]));
            auto& At=Town.Knots.AddDefaulted_GetRef();
            At.At=FVector3f(W);At.AtCm=C.Length;
            const FIntPoint Bin(FMath::FloorToInt(W.X/3800.),FMath::FloorToInt(W.Y/3800.));
            Town.Cells.FindOrAdd(Bin).AddUnique(N);
        }
    }
}

void FThamesJunction105::Start(Run& R,double Now)
{
    // Only on an *unseen* dispatch, before inserting the vehicle in the scene.
    // Do not spawn it on a live crossing during a red phase.
    const int32 Line=R.bLimited104?R.Line104+6:R.Number104;
    if(R.Tag!=1||!Approaches.IsValidIndex(Line))return;
    R.Wait105=-1;
    for(int32 Attempt=0;Attempt<3;++Attempt){
        bool Relocated=false;
        for(const Gate& G:Approaches[Line]){
            double Gap=G.Stop-(R.Distance+R.Length);
            if(!R.bLimited104||R.bClosed104)Gap-=FMath::RoundToDouble(Gap/R.Loop)*R.Loop;
            if(Gap>2300.||Gap< -G.Extent-2.*R.Length-70.)continue;
            const auto View=Places[G.Link].Clock.At(Now);
            if(View.lane[G.Arm]==ThamesSignals105::Green)continue;
            if(Gap<0.){
                R.Distance+=Gap;
                if(R.bLimited104&&R.bClosed104&&R.Distance<0.)R.Distance+=R.Loop;
                if(R.bLimited104&&!R.bClosed104)R.Distance=FMath::Max(0.,R.Distance);
                R.Pause=0.;R.Speed=0.;
                if(R.Stop>=0&&R.NextStop-R.Loop>R.Distance)R.NextStop-=R.Loop;
                ++StartGuards;Relocated=true;break;
            }
            R.Speed=FMath::Min(R.Speed,FMath::Sqrt(391.*Gap));
        }
        if(!Relocated)break;
    }
}

double FThamesJunction105::Allow(Run& R,double Now)
{
    using namespace ThamesSignals105;
    const int32 Line=R.bLimited104?R.Line104+6:R.Number104;
    if(R.Tag!=1||!Approaches.IsValidIndex(Line))return 1.e8;
    double Room=1.e8;
    int32 Control=-1,Channel=-1,Colour=0;
    for(const Gate& G:Approaches[Line]){
        double Gap=G.Stop-(R.Distance+R.Length);
        if(!R.bLimited104||R.bClosed104)Gap-=FMath::RoundToDouble(Gap/R.Loop)*R.Loop;
        if(Gap<-.25||Gap>3350.||Gap>=Room)continue;
        const Aspect Light=Places[G.Link].Clock.At(Now).lane[G.Arm];
        if(Halt(Light,Gap,R.Speed)){
            Room=FMath::Max(0.,Gap);Control=G.Link;Channel=G.Arm;Colour=int32(Light);
        }
    }
    if(Control>=0&&Room<1.&&R.Wait105!=Control){
        ++Stops;R.Wait105=Control;
        if(bAudit)THAMES_EVENT96(Display,TEXT("HALT105 t=%.3f car=%d line=%d site=%d arm=%d lamp=%d nose=%.2f v=%.1f"),
            Now,R.Number104,Line,Control,Channel,Colour,Room,R.Speed);
    }else if(R.Wait105>=0&&(Control<0||Room>65.)){
        if(bAudit)THAMES_EVENT96(Display,TEXT("GO105 t=%.3f car=%d line=%d site=%d"),Now,R.Number104,Line,R.Wait105);
        R.Wait105=-1;
    }
    return Room;
}

bool FThamesJunction105::Holds(const FVector& At,const FVector& Move)const
{
    const double D=Move.SizeSquared2D();
    if(D<.0001)return false;
    for(int32 K:NearPoles){
        const Post& P=Posts[K];
        if(At.Z>=P.At.Z+P.Height||At.Z+170.<P.At.Z)continue;
        const FVector To=P.At-At;
        const double Projection=To.X*Move.X+To.Y*Move.Y;
        if(Projection<=0.)continue; // already touching the post and backing out
        if((To-Move*FMath::Min(1.,Projection/D)).SizeSquared2D()<FMath::Square(15.+P.Radius()))return true;
    }
    return false;
}

bool FThamesJunction105::Walk(int32 Link,double Time,double Length,int32 Key,double& X,double& Pace,bool& Returning,double& Turn)const
{
    using namespace ThamesSignals105;
    if(!Places.IsValidIndex(Link))return false;
    const Site& S=Places[Link];
    const double Duration=TimeToWalk(Length,Key);
    const double T=Time-S.Began-.22-.009*(Key%194);
    Returning=((Key+S.Serial)&1)!=0;
    const auto Step=Stride(T,Duration);
    X=Returning?1.-Step.p:Step.p;
    Pace=Length*Step.speed;
    // Slow, look along the kerb, then face the crossing on the other side.
    Turn=S.Serial>0?180.*FMath::SmoothStep(Duration+.64,Duration+2.14,T):0.;
    if(S.Serial==0){X=Returning?0.:1.;Pace=0.;Turn=180.;}
    return true;
}

void FThamesJunction105::Tick(FThamesLife& Life,const FVector& Eye)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_Signal105);
    const double Now=Life.Seconds;
    const FVector Ground=Life.bVisitor?Life.Visitor:Eye;
    if(FVector::DistSquared2D(Feet,Ground)>FMath::Square(650.)||FMath::Abs(Feet.Z-Ground.Z)>600.){
        Feet=Ground;NearPoles.Reset();
        for(int32 I=0;I<Posts.Num();++I){
            const Post& P=Posts[I];
            if(P.Kind>0&&FVector::DistSquared2D(P.At,Ground)<FMath::Square(2050.))NearPoles.Add(I);
        }
    }
    // Rebuild only on a change of district. Never run crowd/traffic ticks
    // in streets that are outside the player's catchment.
    const bool Seek=Now<Previous-.001||Now-Previous>.81;
    const bool Cut=Seek||FVector::DistSquared2D(Eye,Last)>FMath::Square(1870.);
    if(Cut){
        District.Reset();Last=Eye;
        for(int32 K=0;K<Places.Num();++K)if((Places[K].Centre-FVector2D(Eye)).SizeSquared()<FMath::Square(31000.))District.Add(K);
    }
    Previous=Now;
    bool Change=Cut;
    for(int32 I:District){
        Site& S=Places[I];
        const auto View=S.Clock.At(Now);
        if(Seek){S.Invitation=MIN_int32;S.Serial=0;S.Began=-1.e9;S.LastWalk=-1.e9;S.bWalk=false;}
        if(View.lane[0]!=S.State.lane[0]||View.lane[1]!=S.State.lane[1])Change=true;
        if(View.walk&&S.Invitation!=View.cycle&&!S.Crossings.IsEmpty()){
            S.Invitation=View.cycle;
            bool Clear=true;
            // A stalled vehicle can still occupy a crossing after its green.
            // Check the entire physical strip, not a circle around the post.
            for(int32 Index:Life.TrafficView104){
                const Run& Car=Life.Runs95[Index];
                if(Life.ClosedRoad96||Car.Tag!=1||!Car.bLive||!Car.bShowing||Car.bPendingClear96||Car.bDepart104)continue;
                const FVector At=Car.Body.GetLocation();
                if((FVector2D(At)-S.Centre).SizeSquared()>FMath::Square(7100.))continue;
                for(int32 StripId:S.Crossings){
                    const auto& Path=Strips[StripId].Route;
                    if(FMath::Abs(Path[0].Z-At.Z)>200.)continue;
                    for(const FVector& MarkAt:Path){
                        const FVector Near=Car.Body.InverseTransformPositionNoScale(MarkAt);
                        if(FMath::Abs(Near.X)<Car.Width+61.&&FMath::Abs(Near.Y)<Car.Length+61.){Clear=false;break;}
                    }
                    if(!Clear)break;
                }
                if(!Clear)break;
            }
            if(Clear){
                ++Invites;++S.Serial;S.Began=Now-View.age;S.LastWalk=S.Began+S.Clock.Invite();
            }else ++Balked;
        }
        const bool Foot=View.walk&&Now<=S.LastWalk;
        if(S.bWalk!=Foot)Change=true;
        S.bWalk=Foot;S.State=View;
    }
    if(Change)Paint(Eye,Cut);
}
void FThamesJunction105::Report(FThamesLife& Life)const
{
    if(!bAudit)return;
    int32 Moving=0,Waiting=0,People=0;
    for(int32 K:Life.TrafficView104){
        const Run& Car=Life.Runs95[K];
        if(Car.Tag!=1||!Car.bShowing||Car.bPendingClear96||Car.bDepart104)continue;
        ++Moving;if(Car.Wait105>=0)++Waiting;
    }
    if(Life.Quarter104)People=Life.Quarter104->Playing;
    THAMES_EVENT96(Display,TEXT("LOCAL105 t=%.3f x=%.2f y=%.2f closed=%d motors=%d stops=%d held=%d permits=%d deferred=%d town=%d bodies=%d poles=%d sites=%d"),
        Life.Seconds,Life.Visitor.X,Life.Visitor.Y,int(Life.ClosedRoad96),Moving,Stops,Waiting,Invites,Balked,People,Life.Bodies104.Num(),NearPoles.Num(),District.Num());
    int32 Cones=0;float Bright=0;double Closest=1.e7;
    for(const auto& Pool:Life.Pools105)if(auto* Lamp=Pool.Cone.Get()){
        if(Pool.Lamp>=0&&Lamp->IsVisible()&&Lamp->CastShadows&&Lamp->Intensity>.5f){
            ++Cones;Bright+=Lamp->Intensity;
            Closest=FMath::Min(Closest,FVector::Dist2D(Lamp->GetComponentLocation(),Life.Visitor));
        }
    }
    THAMES_EVENT96(Display,TEXT("POOLS105 t=%.3f preset=%d lamps=%d shadows=%d flux=%.3f near=%.2f"),
        Life.Seconds,Life.Settings->Weather,Life.ActiveLights.Num(),Cones,Bright,Closest);
    for(int32 K:District){
        const auto& S=Places[K];
        if((S.Centre-FVector2D(Last)).SizeSquared()>FMath::Square(5200.))continue;
        THAMES_EVENT96(Display,TEXT("ASPECT105 t=%.3f site=%d a=%d b=%d ped=%d state=%d age=%.2f"),Life.Seconds,K,int32(S.State.lane[0]),int32(S.State.lane[1]),int(S.bWalk),S.Serial,S.State.age);
    }
}

void FThamesJunction105::Close()
{
    for(auto P:Instances)if(P.IsValid())P->DestroyComponent();
    Instances.Reset();
    if(Details.IsValid())Details->DestroyComponent();
    if(Display.IsValid())Display->DestroyComponent();
    if(bAudit)THAMES_EVENT96(Display,TEXT("SITES105 end stops=%d spawn=%d permits=%d deferred=%d"),Stops,StartGuards,Invites,Balked);
}

bool FThamesJunction105::Open(FThamesLife& Life)
{
    if(!Read(Life)||!Life.Host.IsValid())return false;
    bAudit=FParse::Param(FCommandLine::Get(),TEXT("THSignals105"))&&ThamesEvents96::Active();
    // Already cooked for this map. Reuse their material, distance LODs and
    // shadow settings. No new texture atlas, per-pole actor or physics body.
    constexpr int32 Kinds[]={1,3,4};
    const TCHAR* Assets[]={TEXT("M_55c5bd4f72bd72eef8a5ed"),TEXT("M_ce49bce14ab7db66e924b0"),TEXT("M_1f90bb60740cb040d69b00")};
    int32 Lights=0,Count=0;
    for(int32 K=0;K<3;++K){
        const FString Id(Assets[K]);
        const FString Object=FString(TEXT("/Game/Thames/Mesh/"))+Id.Mid(2,2)+TEXT("/")+Id+TEXT(".")+Id;
        UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*Object);
        if(!Mesh||!Mesh->GetMaterial(0)){THAMES_EVENT96(Warning,TEXT("SITES105 fixture missing %s"),*Id);return false;}
        if(!K)Material=Mesh->GetMaterial(0);
        auto* Kit=NewObject<UInstancedStaticMeshComponent>(Life.Host.Get(),NAME_None,RF_Transient);
        Kit->SetMobility(EComponentMobility::Movable);
        Kit->SetCanEverAffectNavigation(false);
        Kit->SetGenerateOverlapEvents(false);Kit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Kit->SetStaticMesh(Mesh);Kit->SetCastShadow(true);
        Kit->SetCullDistances(22200,25200);
        Kit->SetWorldTransform(FTransform::Identity);
        TArray<FTransform> Transforms;
        for(const auto& P:Posts)if(P.Kind==Kinds[K]){
            const double Scale=P.Kind==3?P.Height/569.5448:P.Kind==4?P.Height/617.5:1.;
            const FQuat Rot=FRotator(0.,P.Face,0.).Quaternion();
            Transforms.Add(FTransform(Rot,P.At,FVector(1.,1.,Scale)));
        }
        Kit->AddInstances(Transforms,false,false,false);
        Kit->RegisterComponent();Kit->SetComponentTickEnabled(false);
        Instances.Add(Kit);Count+=Transforms.Num();
    }
    for(const auto& P:Posts)if(P.Kind>=3){
        FThamesLife::FPractical L;
        const bool Classic=P.Kind==3;
        const FVector D=FRotator(0.,P.Face,0.).Vector();
        const FVector Lamp=P.At+FVector(0.,0.,P.Height*(Classic?.824:.962))-D*(Classic?0.:56.1);
        L.Base=FTransform(FRotationMatrix::MakeFromXZ(-FVector::UpVector,D).ToQuat(),Lamp);
        L.Colour=Classic?FLinearColor(1.f,.722f,.444f):FLinearColor(1.f,.883f,.736f);
        L.Type=0;L.Track=-1;L.Radius=Classic?44.f:16.f;L.Power=FMath::Clamp(P.Height*.41f,163.f,417.f);
        L.bStreet=true;L.bEvening=true;
        Life.Lamps.Add(MoveTemp(L));++Lights;
    }
    auto Layer=[&](bool Shadow){
        auto* Part=NewObject<UProceduralMeshComponent>(Life.Host.Get(),NAME_None,RF_Transient);
        Part->SetMobility(EComponentMobility::Movable);Part->SetCanEverAffectNavigation(false);
        Part->SetGenerateOverlapEvents(false);Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(Shadow);Part->SetMaterial(0,Material.Get());Part->RegisterComponent();
        Part->SetComponentTickEnabled(false);return Part;
    };
    Details=Layer(true);
    Display=Layer(false);
    THAMES_EVENT96(Display,TEXT("SITES105 fixtures=%d lights=%d"),Count,Lights);
    return true;
}

namespace StreetPaint105
{
    // X points in the direction of travel. On the face of a signal +Y is
    // right, Z is up. All dimensions below are in centimetres.
    struct Batch
    {
        TArray<FVector> V,N;
        TArray<FVector2D> Tex,Dye,Static;
        TArray<int32> T;
        TArray<FProcMeshTangent> Tangents;
        FVector Base=FVector::ZeroVector,Fwd=FVector::ForwardVector,Side=FVector::RightVector;
        void Frame(FVector At,double Yaw)
        {
            Base=At;Fwd=FRotator(0.,Yaw,0.).Vector();
            Side=FVector(-Fwd.Y,Fwd.X,0.);
        }
        FVector Point(double X,double Y,double Z)const{return Base+Fwd*X+Side*Y+FVector::UpVector*Z;}
        void Vertex(FVector P,FVector Face,FVector Along,int32 Colour)
        {
            V.Add(P);N.Add(Face);Tangents.Emplace(Along,false);
            Tex.Emplace((P|Along)*.01,(P|(Face^Along))*.01);
            Dye.Emplace((double(Colour)+.5)/512.,-.075);Static.Emplace(.9375,1.);
        }
        void Quad(FVector A,FVector B,FVector C,FVector D,FVector Face,int32 Colour)
        {
            const FVector U=(B-A).GetSafeNormal();
            const int32 S=V.Num();
            for(const auto& P:{A,B,C,D})Vertex(P,Face,U,Colour);
            if((((B-A)^(D-A))|Face)>0.)T.Append({S,S+2,S+1,S,S+3,S+2});
            else T.Append({S,S+1,S+2,S,S+2,S+3});
        }
        void Case(double X,double Y,double Z,double Thick,double Wide,double High,int32 Shade)
        {
            const auto Mid=Point(X,Y,Z),F=Fwd*(.5*Thick),R=Side*(.5*Wide),U=FVector::UpVector*(.5*High);
            auto Plate=[&](FVector A,FVector B,FVector C,int32 Ink){
                const auto Normal=A.GetSafeNormal();
                for(double Dir:{1.,-1.}){
                    const FVector M=Mid+A*Dir;
                    Quad(M+B+C,M+B-C,M-B-C,M-B+C,Normal*Dir,Ink);
                }
            };
            Plate(F,R,U,Shade);Plate(R,F,U,Shade);Plate(U,F,R,Shade);
        }
        void FaceStroke(double X,double Y0,double Z0,double Y1,double Z1,double Width,int32 Colour)
        {
            const FVector A=Point(X,Y0,Z0),B=Point(X,Y1,Z1);
            const FVector W=((B-A)^Fwd).GetSafeNormal()*(Width*.5);
            Quad(A+W,B+W,B-W,A-W,-Fwd,Colour);
        }
        void Disc(double X,double Y,double Z,double Radius,int32 Sides,int32 Colour)
        {
            const int32 S=V.Num();
            for(int32 J=0;J<Sides;++J){
                const double Angle=UE_DOUBLE_TWO_PI*double(J)/Sides;
                Vertex(Point(X,Y+Radius*FMath::Cos(Angle),Z+Radius*FMath::Sin(Angle)),-Fwd,Side,Colour);
                if(J>=2)T.Append({S,S+J-1,S+J});
            }
        }
        void Cylinder(double Lo,double Hi,double Radius,int32 Colour)
        {
            for(int32 K=0;K<10;++K){
                const double A=K*UE_DOUBLE_TWO_PI/10.,B=(K+1)*UE_DOUBLE_TWO_PI/10.;
                const FVector X=(Fwd*FMath::Cos(A)+Side*FMath::Sin(A))*Radius;
                const FVector Y=(Fwd*FMath::Cos(B)+Side*FMath::Sin(B))*Radius;
                Quad(Base+X+FVector::UpVector*Lo,Base+Y+FVector::UpVector*Lo,
                     Base+Y+FVector::UpVector*Hi,Base+X+FVector::UpVector*Hi,(X+Y).GetSafeNormal(),Colour);
            }
        }
        void Street(bool Pole)
        {
            if(Pole){Cylinder(-6.,241.,5.8,33);Cylinder(0.,20.,7.1,458);Cylinder(132.,137.,6.2,401);}
            Case(-7.7,0.,218.,15.,27.,49.,33);
            Case(-15.8,0.,218.,1.4,24.4,46.8,458);
            Case(-18.2,0.,241.8,10.5,28.6,1.8,33);
            Case(-18.,0.,218.,8.2,26.,1.2,33);
            // Tactile push-button unit on the footway side of the pole.
            if(!Pole)return; // the original signal already carries a push-button unit
            Case(6.,0.,108.,10.,12.,19.,327);
            Case(11.1,0.,108.,.7,9.9,15.,33);
            Case(11.9,0.,104.,1.1,4.3,4.1,344);
            Case(11.9,0.,112.,1.1,6.4,1.3,401);
        }
        void Figure(bool Green,int32 Colour)
        {
            const double X=-17.2,Z=Green?206.6:229.6;
            Disc(X,Green?1.08:0.,Z+6.87,1.91,10,Colour);
            FaceStroke(X,Green?.52:0.,Z+4.32,0.,Z-1.,3.14,Colour);
            if(Green){
                FaceStroke(X,.1,Z+3.,-4.9,Z-.36,1.48,Colour);
                FaceStroke(X,.1,Z+3.,3.3,Z+1.,1.52,Colour);
                FaceStroke(X,3.2,Z+.96,5.7,Z+2.2,1.43,Colour);
                FaceStroke(X,.1,Z-.3,-5.2,Z-7.45,1.92,Colour);
                FaceStroke(X,0.,Z-.3,3.5,Z-3.4,2.,Colour);
                FaceStroke(X,3.43,Z-3.23,4.86,Z-7.99,1.95,Colour);
            }else for(double Y:{-1.,1.}){
                FaceStroke(X,Y,Z+3.82,Y*2.88,Z+2.76,1.57,Colour);
                FaceStroke(X,Y*2.85,Z+3.28,Y*2.85,Z-1.6,1.48,Colour);
                FaceStroke(X,Y*.93,Z-.73,Y*1.34,Z-8.26,1.98,Colour);
            }
        }
        void Submit(UProceduralMeshComponent* Part,FVector Origin)
        {
            Part->SetWorldLocation(Origin);
            if(!V.Num()){Part->ClearAllMeshSections();return;}
            Part->CreateMeshSection(0,V,T,N,Tex,Dye,Static,TArray<FVector2D>(),TArray<FColor>(),Tangents,false);
        }
    };
}

void FThamesJunction105::Paint(const FVector& Eye,bool Rebuild)
{
    if(!Display.IsValid()||!Details.IsValid())return;
    // Two batches, regardless of the number of visible lights. Lenses share
    // the existing opaque emissions lookup. No translucency, decals, particle
    // sprites, set of realtime point lights per head, or dynamic materials.
    auto Pixel=[this](const Mark& Tag){
        const auto& P=Posts[Tag.PostId];
        const auto& S=Places[P.Link];
        const int32 State=int32(S.State.lane[P.Arm])|(S.bWalk?16:8);
        return (State&Tag.Mask)?Tag.Colour:230;
    };
    if(Rebuild){
        StreetPaint105::Batch Frame,Face;
        Marks.Reset();LastPixels.Reset();
        for(int32 K=0;K<Posts.Num();++K){
            const auto& P=Posts[K];
            if(P.Kind>2||FVector::DistSquared2D(Eye,P.At)>FMath::Square(23600.))continue;
            const bool Near=FVector::DistSquared2D(Eye,P.At)<FMath::Square(9800.);
            auto Commit=[&](int32 Start,int32 Mask,int32 Colour){
                const Mark Tag{K,Start,Face.V.Num()-Start,Mask,Colour};
                Marks.Add(Tag);
                const int32 Id=Pixel(Tag);LastPixels.Add(Id);
                for(int32 J=Start;J<Face.V.Num();++J)Face.Dye[J].X=(double(Id)+.5)/512.;
            };
            if(P.Kind<2){
                Face.Frame(P.At-Eye,P.Face);
                // Slightly ahead of the embedded 20.8cm lenses, yet inside
                // each visor. Cover the old indication even when unlit.
                for(int32 Row=0;Row<3;++Row){
                    const int32 Start=Face.V.Num();
                    Face.Disc(-26.78,0.,257.8+31.5*Row,11.21,Near?22:12,230);
                    Commit(Start,4>>Row,Row==0?154:Row==1?503:350);
                }
            }
            if(P.Pedestrian()&&FVector::DistSquared2D(Eye,P.At)<FMath::Square(14500.)){
                const FVector Mount=P.At-Eye-FVector(0.,0.,P.Kind==2?0.:17.);
                Face.Frame(Mount,P.Foot);Frame.Frame(Mount,P.Foot);
                Frame.Street(P.Kind==2);
                for(int32 J=0;J<2;++J){
                    const int32 Start=Face.V.Num();
                    Face.Figure(J==1,230);
                    Commit(Start,J?16:8,J?154:350);
                }
            }
        }
        Frame.Submit(Details.Get(),Eye);
        Face.Submit(Display.Get(),Eye);
        Points=MoveTemp(Face.V);Lens=MoveTemp(Face.Dye);
    }else{
        bool Dirty=false;
        for(int32 I=0;I<Marks.Num();++I){
            const auto& M=Marks[I];
            const int32 Id=Pixel(M);
            if(Id==LastPixels[I])continue;
            LastPixels[I]=Id;Dirty=true;
            for(int32 J=M.First;J<M.First+M.Count;++J)Lens[J].X=(double(Id)+.5)/512.;
        }
        if(Dirty)Display->UpdateMeshSection(0,Points,TArray<FVector>(),TArray<FVector2D>(),Lens,
            TArray<FVector2D>(),TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>());
    }
}
