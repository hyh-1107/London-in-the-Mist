#include "ThamesMetro.h"
#include "ThamesWalker.h"
#include "ThamesDistrict.h"
#include "ThamesStreamPilot.h"
#include "ThamesSound.h"
#include "ThamesData.h"
#include "Camera/CameraTypes.h"
#include "Engine/AssetManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Dom/JsonObject.h"

namespace ThamesRail
{
    constexpr double Apron=-10.25;
    constexpr double Middle=36.;
    constexpr double Rise=11.51;
    constexpr double GateSpacing=1.035;
    constexpr double PassingTime=13.45;
    constexpr double Travel=19.7;
    constexpr double Accel=1.26;
    constexpr double DoorSeconds=1.5;
    constexpr double Toe=1.72;
    constexpr double Knee=.5;
    double Sat(double k){return FMath::Clamp(k,0.,1.);}
    double Ease(double k){k=Sat(k);return k*k*(3.-2.*k);}
    double Edge(int32 L){return L?-1.573:-1.466;}
    double Wall(int32 L){return L?-5.21:-4.694;}
    double RunAxis(int32 L){return L?-1.:1.;}
    double Bias(int32 L){return L?0.:-2.814;}
    double Cubic(double A,double B,double T){return FMath::Lerp(A,B,Ease(T));}
    double Sweep(double V,double Goal,double Amount){return V+FMath::Clamp(Goal-V,-Amount,Amount);}
    const TCHAR* Station[2][3]={{TEXT("沃克斯豪尔"),TEXT("皮姆利科"),TEXT("维多利亚")},{TEXT("威斯敏斯特"),TEXT("圣詹姆斯公园"),TEXT("维多利亚")}};
    const TCHAR* StationEN[2][3]={{TEXT("Vauxhall"),TEXT("Pimlico"),TEXT("Victoria")},{TEXT("Westminster"),TEXT("St James’s Park"),TEXT("Victoria")}};
    const TCHAR* Line[2]={TEXT("Victoria line"),TEXT("District line")};
    const TCHAR* Route[2][2]={{TEXT("Walthamstow Central"),TEXT("Brixton")},{TEXT("Wimbledon"),TEXT("Upminster")}};
    FTransform Local(double x=0,double y=0,double z=0,double a=0,double s=1.)
    {return FTransform(FRotator(0,-a,0),FVector(y*100.,x*100.,z*100.),FVector(s));}
}
using namespace ThamesRail;
FVector FThamesMetro::FFrame::Place(double x,double y,double z) const
{
    return P+FRotator(0,A,0).RotateVector(FVector(y,x,z)*100.);
}
FVector FThamesMetro::FFrame::Project(const FVector& World) const
{
    const auto L=FRotator(0,A,0).UnrotateVector(World-P)*.01;
    return FVector(L.Y,L.X,L.Z);
}
FTransform FThamesMetro::FFrame::Transform(double x,double y,double z,double angle)const
{return FTransform(FRotator(0,A+angle,0),Place(x,y,z));}
FThamesMetro::FFrame FThamesMetro::FFrame::Offset(double x,double y,double z,double angle)const
{return {Place(x,y,z),A+angle};}
bool FThamesMetro::Open(AThamesWalker& P,const TSharedPtr<FJsonObject>& Info)
{
    if(!Info.IsValid()||!P.Life.Host.IsValid()||Info->GetIntegerField(TEXT("schema"))!=1)return false;
    Walker=&P;
    TMap<FString,TSoftObjectPtr<UStaticMesh>> Assets;
    for(const auto& M:P.Life.Host->Movables)Assets.Add(M.ToSoftObjectPath().GetAssetName(),M);
    #include "ThamesMetroFinish.inl"
    const auto& H=Info->GetArrayField(TEXT("hubs"));
    const auto& D=Info->GetArrayField(TEXT("distances"));
    const auto& S=Info->GetArrayField(TEXT("stock"));
    if(H.Num()!=2||D.Num()!=2||S.Num()!=2)return false;
    for(int32 I=0;I<2;++I)
    {
        FHub& U=Hubs[I];
        auto Data=H[I]->AsObject();auto Car=S[I]->AsObject();
        const auto& At=Data->GetArrayField(TEXT("location"));
        if(At.Num()!=3||D[I]->AsArray().Num()!=2)return false;
        U.Gate={FVector(At[0]->AsNumber(),At[1]->AsNumber(),At[2]->AsNumber()),Data->GetNumberField(TEXT("yaw"))};
        U.Start=Data->GetNumberField(TEXT("start"));U.Run=Data->GetNumberField(TEXT("run"));U.Rise=Data->GetNumberField(TEXT("drop"));
        U.Count=Car->GetIntegerField(TEXT("cars"));U.Width=Car->GetNumberField(TEXT("width"));
        U.Pitch=Car->GetNumberField(TEXT("pitch"));U.Half=Car->GetNumberField(TEXT("halfDoor"));
        for(const auto& Doorway:Car->GetArrayField(TEXT("centres")))U.Holes.Add(Doorway->AsNumber());
        if(U.Count!=(I?7:8)||U.Holes.Num()!=(I?3:4)||U.Run<7.||U.Pitch<12.)return false;
        for(int j=0;j<2;++j){U.Span[j]=D[I]->AsArray()[j]->AsNumber();if(U.Span[j]<500.)return false;}
        U.Stations[0]=U.Gate.Offset(0,U.Start+U.Run+Toe-Apron,-U.Rise);
    }
    Hubs[0].Stations[1]={FVector(-164385.,-94263.,-3660.),-118.};
    Hubs[1].Stations[1]={FVector(-53282.,-92214.,-2930.),-44.};
    Hubs[0].Stations[2]={FVector(-87688.,-149983.,-4161.),-111.};
    Hubs[1].Stations[2]=Hubs[0].Stations[2].Offset(0,2.*Apron-Middle,Rise,180.);
    const auto& Groups=Info->GetObjectField(TEXT("groups"));
    for(const auto& Pair:Groups->Values)
    {
        auto& Set=Library.FindOrAdd(FString(Pair.Key));
        for(const auto& Model:Pair.Value->AsArray())
        {
            const auto Obj=Model->AsObject();
            const auto ID=Obj->GetStringField(TEXT("id"));
            auto& Unit=Set.AddDefaulted_GetRef();
            Unit.Asset=Assets.FindRef(ID);
            if(Unit.Asset.IsNull())return false;
            Paths.AddUnique(Unit.Asset.ToSoftObjectPath());
            for(const auto& Tx:Obj->GetArrayField(TEXT("poses")))
            {
                const auto& V=Tx->AsArray();if(V.Num()!=5)return false;
                Unit.Poses.Add(Local(V[0]->AsNumber(),V[1]->AsNumber(),V[2]->AsNumber(),V[3]->AsNumber(),V[4]->AsNumber()));
            }
        }
    }
    return Library.Num()>=35&&Paths.Num()>0;
}
USceneComponent* FThamesMetro::Node(USceneComponent* Parent)
{
    auto* Root=NewObject<USceneComponent>(Walker,NAME_None,RF_Transient);
    Root->SetMobility(EComponentMobility::Movable);
    if(Parent)Root->SetupAttachment(Parent);else Root->SetAbsolute(true,true,true);
    Root->RegisterComponent();Nodes.Add(Root);
    return Root;
}
void FThamesMetro::Place(USceneComponent* Parent,const FString& Name,const TArray<FTransform>& Copies,float Cull)
{
    const auto* Set=Library.Find(Name);
    if(!Set||Set->IsEmpty()||Copies.IsEmpty()){Failed=true;return;}
    for(const auto& Unit:*Set)
    {
        auto* Mesh=Unit.Asset.Get();if(!Mesh){Failed=true;return;}
        auto* Group=NewObject<UInstancedStaticMeshComponent>(Walker,NAME_None,RF_Transient);
        Group->SetMobility(EComponentMobility::Movable);
        Group->SetStaticMesh(Mesh);
        Group->SetCanEverAffectNavigation(false);Group->SetGenerateOverlapEvents(false);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCastShadow(false);Group->SetAffectDistanceFieldLighting(false);
        Group->SetHasPerInstancePrevTransforms(true);
        Group->SetBoundsScale(1.020f);
        Group->SetupAttachment(Parent);
        Group->SetVisibleInRayTracing(false);
        if(Cull>0.f)Group->SetCullDistances(int32(Cull*87),int32(Cull*100));
        TArray<FTransform> Poses;
        Poses.Reserve(Copies.Num()*Unit.Poses.Num());
        for(const auto& Copy:Copies)for(const auto& LocalPose:Unit.Poses)Poses.Add(LocalPose*Copy);
        Group->AddInstances(Poses,false,false,false);
        Group->RegisterComponent();
        Nodes.Add(Group);
    }
}
void FThamesMetro::Clear()
{
    Subgrade(false);
    for(int32 j=Nodes.Num()-1;j>=0;--j)
        if(auto* Object=Nodes[j].Get())Object->DestroyComponent();
    Nodes.Reset();Lamps.Reset();
    for(auto& X0:Barrier)X0.Reset();
    for(auto& X0:Train)X0.Reset();
    for(auto& X0:Bore)X0.Reset();
    for(auto& G:Rooms)for(auto& X0:G)X0.Reset();
    for(auto& G:Boards)for(auto& X0:G)X0.Reset();
    for(auto& G:Doors)for(auto& X0:G)X0.Reset();
    for(auto& G:Blades)for(auto& B:G)for(auto& X0:B)X0.Reset();
    Transfer.Reset();
    if(Request)Request->ReleaseHandle();
    Request.Reset();Ready=false;Idle=0.;LastLit=-9;
}
void FThamesMetro::Shutdown(){Clear();Walker=nullptr;}
void FThamesMetro::Assemble()
{
    // Keep moving doors as two banks. The gangways, glazing and saloon all follow one car origin.
    const TArray<FTransform> Single={Local()};
    for(int32 L=0;L<2;++L)
    {
        const FHub& U=Hubs[L];
        const FString Prefix=L?TEXT("S"):TEXT("T");
        auto* GateRoot=Node();Barrier[L]=GateRoot;GateRoot->SetWorldTransform(U.Gate.Transform());
        for(int LaneIndex=0;LaneIndex<5;++LaneIndex)
            for(int s=0;s<2;++s)
            {
                auto* Pivot=Node(GateRoot);Blades[L][LaneIndex][s]=Pivot;
                Pivot->SetRelativeTransform(Local((LaneIndex-2)*GateSpacing+(s?.176:-.176),0.,0.));
                Place(Pivot,s?TEXT("WingR"):TEXT("WingL"),Single);
            }
        TArray<FTransform> Cars;
        for(int j=0;j<U.Count;++j)Cars.Add(Local((j-3)*U.Pitch+Bias(L)));
        auto* Car=Node();Train[L]=Car;
        Place(Car,Prefix+TEXT("Car"),Cars);
        Place(Car,Prefix+TEXT("Head"),{Local(Bias(L)-3.5*U.Pitch,0.,0.,-90.),Local(Bias(L)+(U.Count-3.5)*U.Pitch,0.,0.,90.)});
        for(int s=0;s<2;++s)
        {
            auto* Bank=Node(Car);Doors[L][s]=Bank;
            const FString DoorKey=Prefix+(s?TEXT("R"):TEXT("L"));
            Place(Bank,DoorKey,Cars);
            if(!L)Place(Bank,DoorKey+TEXT("End"),Cars);
        }
        Car->SetVisibility(false,true);
        auto* Tube=Node();Bore[L]=Tube;
        TArray<FTransform> Full;
        for(int j=-16;j<=16;++j)Full.Add(Local(12.*j));
        Place(Tube,Prefix+TEXT("Track"),Full);
        Place(Tube,Prefix+TEXT("Wall"),Full);
        Tube->SetVisibility(false,true);
        TArray<FTransform> Extensions;
        for(int j=7;j<=22;++j){Extensions.Add(Local(12.*j));Extensions.Add(Local(-12.*j));}
        for(int j=0;j<3;++j)
        {
            auto* StopRoot=Node();Rooms[L][j]=StopRoot;StopRoot->SetWorldTransform(U.Stations[j].Transform());
            Place(StopRoot,FString::Printf(TEXT("Stop%d"),3*L+j),Single);
            Place(StopRoot,Prefix+TEXT("Track"),Extensions);
            Place(StopRoot,Prefix+TEXT("Wall"),Extensions);
            if(L)
            {
                TArray<FTransform> Opposite;
                for(const auto& T:Extensions)Opposite.Add(T*Local(0.,3.879,0.,180.));
                Place(StopRoot,TEXT("STrack"),Opposite);
                Place(StopRoot,TEXT("SWall"),Opposite);
            }
            if(j!=0)StopRoot->SetVisibility(false,true);
        }
        for(int j=0;j<2;++j)
        {
            auto* Board=Node();Boards[L][j]=Board;
            Place(Board,FString::Printf(TEXT("Board%d"),2*L+j),{Local(-29.),Local(-5.),Local(8.),Local(31.)});
            Board->SetVisibility(false,true);
        }
    }
    auto* Link=Node();Transfer=Link;
    Link->SetWorldTransform(Hubs[0].Stations[2].Transform(0,Apron,0,180.));
    Place(Link,TEXT("Change"),Single);Link->SetVisibility(false,true);
    Ready=!Failed;
    if(Failed)Clear();
}
void FThamesMetro::Poll(double dt)
{
    if(!Walker||Failed)return;
    const auto P=Walker->Feet;
    if(!Active())
    {
        bool Inside=false;
        for(const auto& U:Hubs)
        {
            if(FVector::DistSquared(P,U.Gate.P)>4400.*4400.)continue;
            const auto H=U.Gate.Project(P);
            if(FMath::Abs(H.X)<12.&&H.Y> -36.&&H.Y<2.82&&H.Z<1.64&&H.Z>-.79)Inside=true;
        }
        Subgrade(Inside);
    }
    const double D2=FMath::Min(FVector::DistSquared(P,Hubs[0].Gate.P),FVector::DistSquared(P,Hubs[1].Gate.P));
    if(Active()||D2<2900.*2900.)
    {
        Idle=0.;
        if(!Request)
            Request=UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths,FStreamableDelegate(),FStreamableManager::DefaultAsyncLoadPriority);
        if(Request&&!Ready&&Request->HasLoadCompleted())Assemble();
    }
    else if(Request&&D2>5500.*5500.&&(Idle+=dt)>3.0)Clear();
}
bool FThamesMetro::Near(int32& Id,FVector& LocalPoint)const
{
    if(!Walker||Walker->bFlying||Walker->bWaiting||Walker->bCamera||Walker->bInAir||Walker->bTour||Walker->Riding())return false;
    for(int32 i=0;i<2;++i)
    {
        if(FVector::DistSquared(Walker->Feet,Hubs[i].Gate.P)>950.*950.)continue;
        if(FMath::Abs(FRotator::NormalizeAxis(Walker->Look.Yaw-Hubs[i].Gate.A))>104.)continue;
        const auto C=Hubs[i].Gate.Project(Walker->Feet);
        if(FMath::Abs(C.Z)>.31||C.Y>-.15||C.Y< -4.2||FMath::Abs(C.X)>6.054)continue;
        Id=i;LocalPoint=C;return true;
    }
    return false;
}
bool FThamesMetro::Use()
{
    if(Active())return true;
    int32 Id=0;FVector Q;
    if(!Near(Id,Q))return false;
    if(!Ready||Q.Y< -3.36||FMath::Abs(Q.X)>2.645)
    {
        Walker->Notify(Prompt());return true;
    }
    RideSpeed=1;Plan=false;Turn=Hubs[Id].Gate.A;
    Hub=Id;Stop=0;Direction=1;Run=ERun::Off;Lane=FMath::Clamp(FMath::RoundToInt(Q.X/GateSpacing)+2,0,4);
    Seated=false;SeatLevel=0.;Other=-1;Chime=0.;GateBeep=.19;Door=Wing=Rolling=Velocity=0.;
    Rest=0.;Rate=0.;Hand=0.;
    Walker->Speed=Walker->TravelDirection=FVector::ZeroVector;
    Walker->LatchedSpeed=Walker->LandingDip=Walker->IntroTime=Walker->HintTime=0.f;
    Walker->StopJump();Walker->bStop=false;
    X=Q.X;Y=Q.Y;Z=0;GoalX=(Lane-2)*GateSpacing;
    Walker->Look.Pitch=FMath::Clamp(Walker->Look.Pitch,-32.,27.);
    Walker->Look.Yaw=FRotator::NormalizeAxis(Walker->Look.Yaw-Hubs[Hub].Gate.A);
    Walker->GoalFov=76.f;Walker->LensShift=FVector2D::ZeroVector;
    Eye=Hubs[Hub].Gate.Place(X,Y,Walker->EyeHeight*.01);
    Enter(EStep::Tap);
    return true;
}
void FThamesMetro::Control(APlayerController* PC)
{
    auto Down=[PC](const FKey& K){return PC->IsInputKeyDown(K);};
    auto Tap=[PC](const FKey& K){return PC->WasInputKeyJustPressed(K);};
    if(Tap(EKeys::T)&&!IsPaused()&&Step!=EStep::Up&&Step!=EStep::Exit)
    {
        RideSpeed=RideSpeed==1?2:RideSpeed==2?5:1;
    }
    if(Tap(EKeys::MouseScrollUp))Walker->GoalFov=FMath::Max(38.f,Walker->GoalFov-4.f);
    if(Tap(EKeys::MouseScrollDown))Walker->GoalFov=FMath::Min(97.f,Walker->GoalFov+4.f);
    if(Tap(EKeys::MiddleMouseButton))Walker->GoalFov=76.f;
    if(PC->PlayerInput)
    {
        const float Scale=Walker->Options.Sensitivity*FMath::Clamp(Walker->Fov/76.f,.27f,1.42f)*(Down(EKeys::RightMouseButton)?.42f:1.f);
        const float DX=PC->PlayerInput->GetRawKeyValue(EKeys::MouseX)*Scale;
        const float DY=PC->PlayerInput->GetRawKeyValue(EKeys::MouseY)*Scale;
        Walker->Look.Yaw=FRotator::NormalizeAxis(Walker->Look.Yaw+DX);
        Walker->Look.Pitch=FMath::Clamp(Walker->Look.Pitch+DY,-86.,86.);
    }
    MY=int(Down(EKeys::W))-int(Down(EKeys::S));
    MX=int(Down(EKeys::D))-int(Down(EKeys::A));
    Fast=Down(EKeys::LeftShift)||Down(EKeys::RightShift);
    Action=Tap(EKeys::E);
}
void FThamesMetro::View(FMinimalViewInfo& Out)const
{
    Out.Location=Eye;Out.Rotation=Walker->Look;
    Out.Rotation.Yaw+=Turn;
    Out.OffCenterProjectionOffset=FVector2D::ZeroVector;
}
double FThamesMetro::Aim()const{return FRotator::NormalizeAxis(Walker->Look.Yaw);}
void FThamesMetro::Aim(double Target,double Speed)
{
    Walker->Look.Yaw=FRotator::NormalizeAxis(Aim()+FMath::Clamp(FRotator::NormalizeAxis(Target-Aim()),-Speed,Speed));
}
FVector2D FThamesMetro::Motion(double dt)const
{
    const double a=FMath::DegreesToRadians(Aim());
    const double speed=Step==EStep::Car?1.284:(Fast?3.618:1.62);
    return FVector2D(FMath::Sin(a)*MY+FMath::Cos(a)*MX,FMath::Cos(a)*MY-FMath::Sin(a)*MX).GetSafeNormal()*(speed*dt);
}
#include "ThamesMetroService.inl"
#include "ThamesMetroRide.inl"
#include "ThamesMetroSigns.inl"
