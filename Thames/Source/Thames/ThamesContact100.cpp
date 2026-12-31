#include "ThamesWalker.h"
#include "ThamesJunction105.h"
#include "ThamesViews102.h"
#include "ThamesCycles102.h"
#include "ThamesSupport100.h"
#include "ThamesCycleBounds104.h"
#include "ThamesBanks.h"
#include "ThamesMeadow.h"
#include "ThamesEvents96.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Async/MappedFileHandle.h"
#include "HAL/PlatformFileManager.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

namespace
{
    ThamesDeck::V AsPoint100(const FVector& P){return {float(P.X),float(P.Y),float(P.Z)};}
    constexpr double SlopeLimit100=.607;
    constexpr double Gravity100=981.;
    bool Measure100(){static const bool Run=FParse::Param(FCommandLine::Get(),TEXT("THAir100"));return Run;}
}
struct FDeckQuery100
{
    TUniquePtr<IMappedFileHandle> File;
    TUniquePtr<IMappedFileRegion> Window;
    TArray<uint8> Parking107;
    ThamesDeck::View Index;
    mutable ThamesDeck::Touch Last;
    mutable int64 Reads=0;
    mutable double Time=0,Peak=0;
    TArray<TSharedPtr<FDeckQuery100>> Service;
    explicit FDeckQuery100(int32 Slot=INDEX_NONE)
    {
        const FString Leaf=Slot==INDEX_NONE?FString(TEXT("Surfaces.bin")):FString::Printf(TEXT("Duty%d.bin"),Slot);
        FString Name=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Atlas100")/Leaf);
        #if WITH_EDITOR
        if(Slot>=1040&&Slot<1049)Name=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("../build/City104/Atlas100")/Leaf);
#endif
        FPaths::NormalizeFilename(Name);
        auto Result=FPlatformFileManager::Get().GetPlatformPhysical().OpenMappedEx2(*Name);
        if(Result.HasValue()){
            File=Result.StealValue();
            if(File&&File->GetFileSize()>0)Window.Reset(File->MapRegion());
        }
        if(Window&&Index.Open(Window->GetMappedPtr(),File->GetFileSize())){
            THAMES_EVENT96(Display,TEXT("A100 static models=%u poses=%u facets=%llu bytes=%llu"),Index.head->nm,Index.head->ni,Index.head->facets,Index.head->size);
        }else{
            THAMES_EVENT96(Warning,TEXT("A100 missing contact chart; retaining UE contacts"));
        }
    }
};
bool AThamesWalker::Chart100()
{
    if(!Deck100){
        Deck100=MakeShared<FDeckQuery100>();
        // One local triangle tree per shell, shared by every instance of this model.
        TMap<int32,TSharedPtr<FDeckQuery100>> Bodies;
        for(int32 I=0;I<Life.Runs95.Num();++I){
            int32 Id=Life.Runs95[I].DeckKey104;
            if(Id<0)Id=I;
            auto& Query=Bodies.FindOrAdd(Id);
            if(!Query.IsValid())Query=MakeShared<FDeckQuery100>(Id);
            Deck100->Service.Add(Query);
        }
    }
    return Deck100->Index.root!=nullptr;
}
#include "ThamesContact107.inl"
#include "ThamesLaneContact104.inl"
bool AThamesWalker::Cast100(const FVector& A,const FVector& B,FVector& Q,FVector& N,int32& Surface,int32 Mask,double MinUp)const
{
    if(!Deck100||!Deck100->Index.root)return false;
    const bool Audit=Measure100()&&bBatch;
    const double T0=Audit?FPlatformTime::Seconds():0.;
    ThamesDeck::Touch H;
    const FVector D=B-A;
    const bool Ok=Deck100->Index.Trace(AsPoint100(A),AsPoint100(D),H,uint32(Mask),float(MinUp));
    if(Audit){
        const double Elapsed=1.e6*(FPlatformTime::Seconds()-T0);
        ++Deck100->Reads;Deck100->Time+=Elapsed;Deck100->Peak=FMath::Max(Deck100->Peak,Elapsed);
        Deck100->Last=H;
    }
    if(!Ok)return false;
    Q=A+D*H.t;N=FVector(H.normal.x,H.normal.y,H.normal.z);
    Surface=int32(H.group);return true;
}
bool AThamesWalker::Under100(const FVector& A,const FVector& B,FVector& Q,FVector& N,int32& Surface)const
{
    bool Static=Cast100(A,B,Q,N,Surface);
    // Retain the engine's movable surfaces. Its walk hull can be a few mm
    // above the model. Resolve coincident hits in favour of the rendered face.
    FHitResult H;
    if(Ray(A,B,H)&&!H.bStartPenetrating&&FMath::Abs(H.ImpactNormal.Z)>.005
       &&(!Static||H.ImpactPoint.Z>Q.Z+.75)){
        N=H.ImpactNormal.Z>0.?H.ImpactNormal:-H.ImpactNormal;Q=H.ImpactPoint;Surface=32;Static=true;
    }
    if(Deck100){
        for(int32 I:Life.TrafficView104){
            const auto& R=Life.Runs95[I];
            if(!R.bShowing||!R.bLive||R.bPendingClear96||!Deck100->Service.IsValidIndex(I))continue;
            if(FVector::DistSquared2D(A,R.Body.GetLocation())>FMath::Square(R.Length+R.Width+90.))continue;
            const FVector Local=R.Body.InverseTransformPositionNoScale(A);
            const FVector RayDir=R.Body.InverseTransformVectorNoScale(B-A);
            ThamesDeck::Touch T;
            if(!Deck100->Service[I]->Index.Trace(AsPoint100(Local),AsPoint100(RayDir),T,ThamesDeck::Physical,.005f))continue;
            const FVector Here=A+(B-A)*T.t;
            if(Static&&Here.Z<Q.Z)continue;
            Q=Here;N=R.Body.TransformVectorNoScale(FVector(T.normal.x,T.normal.y,T.normal.z));
            Static=true;Surface=64+I;
        }
    }
    return Static;
}
void AThamesWalker::ReleaseCarrier100()
{
    if(!Life.Runs95.IsValidIndex(Life.Support100))return;
    const auto& R=Life.Runs95[Life.Support100];
    if(R.bLive)Speed+=Carrier100.GetUnitAxis(EAxis::Y).GetSafeNormal2D()*FMath::Clamp(R.Speed,0.,870.);
    Life.Support100=INDEX_NONE;
}
void AThamesWalker::FollowCarrier100()
{
    const int32 Index=Life.Support100;
    if(!Life.Runs95.IsValidIndex(Index)){Life.Support100=INDEX_NONE;return;}
    const auto& R=Life.Runs95[Index];
    if(bInAir||bFlying||Cycling()||bWaiting||bCamera||Riding()||RidingMetro()) {Life.Support100=INDEX_NONE;return;}
    const FVector P=R.Body.TransformPositionNoScale(Carrier100.InverseTransformPositionNoScale(Feet));
    if(!R.bShowing||R.bPendingClear96||!R.bLive||FVector::DistSquared(P,Feet)>FMath::Square(258.)||
       (UI.bReach&&ThamesBanks::Crosses(Feet,P))){
        AirNote100(TEXT("detach"));Life.Support100=INDEX_NONE;LeaveLedge(FVector::ZeroVector);return;
    }
    FVector Hit,Normal;int32 Tag=0;
    if(!Under100(P+FVector(0,0,4.),P-FVector(0,0,4.),Hit,Normal,Tag)||Tag!=64+Index){
        Life.Support100=INDEX_NONE;LeaveLedge(FVector::ZeroVector);return;
    }
    FVector Q,N;int32 K=0;
    if(Cast100(Feet+FVector(0,0,131.),P+FVector(0,0,131.),Q,N,K,ThamesDeck::Physical,-1.)){
        Life.Support100=INDEX_NONE;LeaveLedge(FVector::ZeroVector);return;
    }
    const double Yaw=(R.Body.GetRotation()*Carrier100.GetRotation().Inverse()).Rotator().Yaw;
    Look.Yaw+=Yaw;AvatarYaw+=float(Yaw);
    Feet=Hit;Carrier100=R.Body;
    if(Measure100()&&bBatch)THAMES_EVENT96(Display,TEXT("A100 ride service=%d t=%.4f speed=%.3f x=%.3f y=%.3f z=%.3f"),Index,double(CueAge),R.Speed,Feet.X,Feet.Y,Feet.Z);
}
void AThamesWalker::WarmDeck100(double Dt)
{
    if(bCamera||!Chart100())return;
    Life.Approach100=INDEX_NONE;
    if(Feet.Z<4000.&&Life.bStreet95){
        for(int32 I:Life.TrafficView104){
            const auto& R=Life.Runs95[I];
            if(!R.bShowing||R.Tag!=1||FVector::DistSquared2D(Feet,R.Body.GetLocation())>FMath::Square(R.Length+185.))continue;
            const FVector Loc=R.Body.InverseTransformPositionNoScale(Feet);
            if(Loc.Z>R.Height-36.||Loc.Z>245.){
                FVector P,N;int32 K=0;
                if(Under100(Feet+FVector(0,0,15.),Feet-FVector(0,0,160.),P,N,K)&&K==64+I){Life.Approach100=I;break;}
            }
        }
    }
    NextCast100-=Dt;
    if(NextCast100>0.)return;
    // Touch the branch below the body and just ahead, with no synchronous
    // WP loads, and no changes to the player's position or camera.
    NextCast100=Speed.Size2D()>10.? .165 : .83;
    FVector P=Feet+FVector(Speed.X,Speed.Y,0.)*.19,Q,N;int32 Kind=0;
    Cast100(P+FVector(0,0,2.),FVector(P.X,P.Y,-2500.),Q,N,Kind);
}
void AThamesWalker::AirNote100(const TCHAR* Key)const
{
    if(!bBatch||!Measure100())return;
    THAMES_EVENT96(Display,TEXT("A100 %s t=%.4f xyz=%.3f,%.3f,%.3f fly=%d fall=%d deck=%d slide=%d third=%d vz=%.2f v=%.2f eye=%.2f"),
        Key,double(CueAge),Feet.X,Feet.Y,Feet.Z,int(bFlying),int(bInAir),int(bDeck100),int(bSliding100),int(Follow96()),Lift,Speed.Size2D(),CameraPosition.Z);
}
void AThamesWalker::ObserveAir100(float Dt)const
{
    if(!bBatch||!Measure100()||!Deck100||bWaiting)return;
    if(bFlying||bInAir||LandingDip>0.)THAMES_EVENT96(Display,TEXT("A100 step t=%.5f dt=%.5f xyz=%.3f,%.3f,%.3f vz=%.2f eye=%.3f body=%d pose=%.3f drop=%.3f impact=%.3f dip=%.3f n=%lld us=%.3f max=%.3f"),
        double(CueAge),double(Dt),Feet.X,Feet.Y,Feet.Z,Lift,CameraPosition.Z,int(Life.bTravellerShown),double(Life.Rig.Hover100),double(Life.Rig.Plunge100),double(Life.Rig.Impact),LandingDip,
        Deck100->Reads,Deck100->Time,Deck100->Peak);
}
void AThamesWalker::Fly100()
{
    if(bWaiting||Ride96.Active()||RidingMetro())return;
    const bool FromAir=bInAir;
    const bool Keep=Follow96();
    AirNote100(TEXT("before_takeoff"));
    if(Riding())Leave(false);
    Life.Support100=INDEX_NONE;
    ParkCycle();StopJump();
    bDeck100=bSliding100=bFreeDrop=bRoofWalk=bLandWhenReady=bCamera=bStop=bTour=false;
    bFlying=true;NextCast100=0;SlopeAge100=Impact100=0;IntroTime=4.1f;
    Speed=FromAir?Speed.GetClampedToMaxSize(400.):FVector::ZeroVector;
    Speed.Z=0;
    Options.bThird=Keep;
    GoalFov=Keep?ThamesViews102::Air[Options.AirLens102].Fov:Options.WalkFov;
    LensShift=FVector2D::ZeroVector;
    AirNote100(TEXT("takeoff"));
    Notify(TEXT("自由飞行    E 上升   Q 下降    T 调速    Tab 视角    F 松开"),2.8f);
}
void AThamesWalker::ReturnOnFoot()
{
    if(!bFlying||bWaiting)return;
    if(UI.bReach&&!ThamesBanks::Contains(Feet)){
        Notify(TEXT("这里是远景区    ·    飞回街区内再降落"),1.6f);return;
    }
    Chart100();
    FVector Q,N;int32 Kind=0;
    const FVector A=Feet+FVector(0,0,.68);
    if(!Under100(A,FVector(A.X,A.Y,-2400.),Q,N,Kind)){
        Notify(TEXT("下方没有可接触的实体    ·    继续飞行"),1.5f);return;
    }
    bFlying=bStop=bTour=bCamera=bLandWhenReady=false;
    bFreeDrop=bDeck100=true;bRoofWalk=bSliding100=false;IntroTime=0.;
    LensShift=FVector2D::ZeroVector;GoalFov=Follow96()?73.f:Options.WalkFov;
    LaunchPoint=Feet;AirAge=ArcTop=LandingDip=SlopeAge100=0.;
    Lift=FMath::Clamp(double(Speed.Z),-690.,94.);
    Speed.Z=0;Speed=Speed.GetClampedToMaxSize(920.);
    bInAir=true;++Hops;
    AirNote100(TEXT("release"));
}
bool AThamesWalker::DeckFloor100(const FVector& At,FVector& Q,double Depth)const
{
    FVector Normal;int32 Kind=0;
    if(!Under100(At+FVector(0,0,28.15),At-FVector(0,0,Depth),Q,Normal,Kind))return false;
    return Normal.Z>=SlopeLimit100;
}
bool AThamesWalker::FreeSpan100(const FVector& At,const FVector& D,FVector& Normal)const
{
    if(D.SizeSquared2D()<.0001)return true;
    for(double Z:{38.,103.,166.}){
        FVector A=At+FVector(0,0,Z),Q;int32 Mask=0;
        if(Cast100(A,A+D,Q,Normal,Mask,ThamesDeck::Physical,-1.)&&FMath::Abs(Normal.Z)<.72&&FVector::DotProduct(Normal,D)<-.01)return false;
    }
    return true;
}
bool AThamesWalker::StepDeck100(const FVector& At,const FVector& D,FVector& Result,bool* Drop)const
{
    FVector N;
    if(!FreeSpan100(At,D,N))return false;
    int32 Kind=0;const FVector End=At+D;
    if(!Under100(End+FVector(0,0,28.15),End-FVector(0,0,28.05),Result,N,Kind)){
        if(Drop)*Drop=true;return false;
    }
    if(Result.Z-At.Z>28.03)return false;
    if(N.Z<SlopeLimit100){
        if(Drop&&Result.Z<=At.Z+.04)*Drop=true;
        return false;
    }
    if(!CanStand(Result))return false;
    FVector Over;int32 Top=0;
    return !Cast100(Result+FVector(0,0,35),Result+FVector(0,0,181.),Over,N,Top,ThamesDeck::Physical,-1.);
}

void AThamesWalker::Fall100(float Delta)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_AerialContact100);
    Life.Approach100=INDEX_NONE;
    const int32 Steps=FMath::Clamp(FMath::CeilToInt(Delta*120.f),1,32);
    const double Dt=double(Delta)/Steps;
    auto Float=[this](){
        AirNote100(TEXT("no_support"));
        StopJump();Speed=FVector::ZeroVector;
        bFreeDrop=bDeck100=bSliding100=bRoofWalk=false;bFlying=true;
        Notify(TEXT("下方不安全    ·    已在原位悬停"),1.6f);
    };
    for(int32 I=0;I<Steps&&bInAir;++I)
    {
        AirAge+=Dt;
        const FVector Previous=Feet;
        const double Old=Lift;Lift=FMath::Max(-4300.,Lift-Gravity100*Dt);
        double Dz=(Old+Lift)*.5*Dt;
        FVector Side=Speed*Dt;
        if(bSliding100){
            // Gravity projected into the tangent plane; re-sample on the new
            // facet each substep. A ridge is never skipped to find a lower floor.
            SlopeAge100+=Dt;
            const double Z=FMath::Max(.025,SlideNormal100.Z);
            const FVector Downhill=SlideNormal100.GetSafeNormal2D();
            const double Sin=FMath::Sqrt(FMath::Max(0.,1.-Z*Z));
            const double Slip=FMath::Clamp(SpeedAtContact100+Gravity100*Sin*SlopeAge100,85.,1290.);
            Side=Downhill*(Slip*Z*Dt);
            Lift=-Slip*Sin;Dz=Lift*Dt;
            Speed=Downhill*Slip*Z;
        }
        if(UI.bReach)Side=ThamesBanks::Slide(Previous,Side);
        FVector Block;FHitResult Wall;
        if(!Side.IsNearlyZero()){
            if(!FreeSpan100(Previous,Side,Block)||Life.DoorBlocks(Previous,Previous+Side)||
                Ray(Previous+FVector(0,0,86),Previous+FVector(0,0,86)+Side,Wall)){
                Side=FVector::ZeroVector;Speed=FVector::ZeroVector;
            }
        }
        if(Dz>0.){
            FVector Q,N;int32 Kind=0;
            const FVector A=Previous+FVector(0,0,EyeHeight+16.3);
            if(Cast100(A,A+FVector(0,0,Dz+1.5),Q,N,Kind,ThamesDeck::Physical,-1.)||
               Ray(A,A+FVector(0,0,Dz+1.5),Wall)){
                Lift=0;++Bonks;Dz=0.;
            }
            Feet=Previous+Side+FVector(0,0,Dz);
            ArcTop=FMath::Max(ArcTop,Feet.Z-LaunchPoint.Z);
            continue;
        }
        ++GroundChecks;
        const FVector Next=Previous+Side+FVector(0,0,Dz);
        FVector Q,N;int32 Kind=0;
        // Sweep a moving sole, not a view ray. A short vertical check catches
        // convex transitions where the old tangent departs the next facet.
        const double Pad=bSliding100?1.6:.49;
        bool Hit=Under100(Next+FVector(0,0,Pad-Dz),Next-FVector(0,0,Pad),Q,N,Kind);
        if(!Side.IsNearlyZero()&&!bSliding100){
            FVector Q2,N2;int32 K=0;
            if(Under100(Previous+FVector(0,0,.075),Next-FVector(0,0,.075),Q2,N2,K)
               &&(!Hit||Q2.Z>Q.Z+.32)){
                Hit=true;Q=Q2;N=N2;Kind=K;
            }
        }
        if(Hit){
            Feet=Q;
            if(!bSliding100&&Measure100())THAMES_EVENT96(Display,TEXT("A100 first t=%.4f pos=%.3f,%.3f,%.3f material=%d up=%.5f vz=%.2f secs=%.3f"),
                double(CueAge),Feet.X,Feet.Y,Feet.Z,Kind,N.Z,Lift,AirAge);
            if(N.Z<SlopeLimit100){
                if(!bSliding100){
                    SlopeAge100=0.;
                    SpeedAtContact100=FMath::Clamp(-Lift*.30,68.,760.);
                    bSliding100=true;AirNote100(TEXT("slope"));
                }
                SlideNormal100=N;
                if(SlopeAge100>12.){Float();break;}
                continue;
            }
            if(!CanStand(Feet)){AirNote100(TEXT("clearance"));Float();break;}
            bSliding100=false;
            Impact100=FMath::SmoothStep(180.,1450.,-Lift);
            // Retain the exact mesh for low canopies/railings too. On a
            // coincident pedestrian floor resume the cheap route queries.
            FHitResult WalkHull;
            const bool Sidewalk=Ray(Feet+FVector(0,0,3.),Feet-FVector(0,0,3.),WalkHull)&&
               FMath::Abs(WalkHull.ImpactNormal.Z)>.59&&FMath::Abs(WalkHull.ImpactPoint.Z-Feet.Z)<2.;
            FVector Under,Normal;int32 Source=0;
            const bool Raised=Sidewalk&&Cast100(Feet-FVector(0,0,30),Feet-FVector(0,0,440),Under,Normal,Source,ThamesDeck::Paving);
            bDeck100=!Sidewalk||Feet.Z>798.||Raised||Kind>=64;
            bRoofWalk=bFreeDrop=bDeck100;
            if(Kind>=64){
                Life.Support100=Kind-64;
                Carrier100=Life.Runs95[Life.Support100].Body;
            }
            LastGood=Feet;LastGoodView=Look;
            StopJump(true);++Landings;LandingDip=1.;
            Speed=Speed.GetClampedToMaxSize(386.);
            AirNote100(TEXT("land"));
            break;
        }
        bSliding100=false;Feet=Next;
        // Legacy traffic suppresses a car several cm before the actual roof.
        // Only allow approaching a rendered, verified contact from above.
        if(I==Steps-1&&Dz<=0.&&Feet.Z<4500.&&Life.bStreet95){
            for(int32 J:Life.TrafficView104){
                const auto& R=Life.Runs95[J];
                if(R.Tag!=1||!R.bShowing||FVector::DistSquared2D(Feet,R.Body.GetLocation())>FMath::Square(R.Length+90.))continue;
                FVector FootHit,N2;int32 S=0;
                if(Under100(Feet+FVector(0,0,.3),Feet-FVector(0,0,173.),FootHit,N2,S)&&S==64+J){
                    Life.Approach100=J;break;
                }
            }
        }
        if(Feet.Z< -2490.||AirAge>70.){Float();break;}
    }
}
