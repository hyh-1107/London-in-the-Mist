#include "ThamesCivic104.h"
#include "ThamesLife.h"
#include "ThamesJunction105.h"
#include "ThamesMetro.h"
#include "ThamesDistrict.h"
#include "ThamesEvents96.h"
#include "ThamesStock104.inl"
#include "Engine/AssetManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFileManager.h"
#include "Serialization/MemoryReader.h"

namespace City104
{
    namespace House
    {
        constexpr double Side=3800.;
        FIntPoint Cell(const FVector& V)
        {
            return FIntPoint(FMath::FloorToInt(V.X/Side),FMath::FloorToInt(V.Y/Side));
        }
        FSoftObjectPath Suit(int32 N)
        {
            const FString Id=FString::Printf(TEXT("SK_Local%02d"),N);
            return FSoftObjectPath(TEXT("/Game/Thames/CityLife104/")+Id+TEXT(".")+Id);
        }
        FSoftObjectPath Portrait(int32 N)
        {
            const FString Id=FString::Printf(TEXT("T_Study%s%d"),(N&1)?TEXT("F"):TEXT("M"),N/2);
            return FSoftObjectPath(TEXT("/Game/Thames/People102/")+Id+TEXT(".")+Id);
        }
        FSoftObjectPath Object(int32 N)
        {
            const FString Id(ShopStock104[N]);
            return FSoftObjectPath(TEXT("/Game/Thames/StreetThings104/")+Id+TEXT(".")+Id);
        }
        bool Load(FThamesQuarter104& Q)
        {
            FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Atlas100/Town104.bin"));
#if WITH_EDITOR
            File=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("../build/City104/Town104.bin"));
#endif
            FPaths::NormalizeFilename(File);
            TUniquePtr<IFileHandle> Stream(FPlatformFileManager::Get().GetPlatformPhysical().OpenRead(*File));
            if(!Stream||Stream->Size()<32||Stream->Size()>16*1024*1024)return false;
            TArray<uint8> Raw;Raw.SetNumUninitialized(int32(Stream->Size()));
            if(!Stream->Read(Raw.GetData(),Raw.Num()))return false;
            FMemoryReader Data(Raw);
            char Marker[4];Data.Serialize(Marker,4);
            int32 Revision=0,Parts=0,Positions=0;
            Data<<Revision<<Parts<<Positions;
            if(FMemory::Memcmp(Marker,"L104",4)!=0||Revision!=3||Parts<1||Parts>40000||
               Positions<Parts||Positions>1000000||Raw.Num()!=32+Parts*48+Positions*12)return false;
            uint8 Stamp[16];Data.Serialize(Stamp,16);
            Q.Schedule.Reserve(Parts);Q.Knots.Reserve(Positions);
            for(int32 N=0;N<Parts;N++){
                if(Data.IsError()||Data.TotalSize()-Data.Tell()<48)return false;
                FCall& C=Q.Schedule.AddDefaulted_GetRef();
                uint8 Action=0,Tag=0;
                Data<<Action<<C.Body<<Tag<<C.Rules<<C.Address<<C.Seed<<C.Period<<C.Offset<<C.Face<<C.Height<<C.Value;
                FVector3f Aim;
                Data<<Aim.X<<Aim.Y<<Aim.Z<<C.N;
                C.Aim=FVector(Aim);C.First=Q.Knots.Num();
                if(Action>=uint8(Act::Max)||C.Body>=20||Tag>=uint8(Item::Max)||C.N<1||C.N>16383||C.N+C.First>Positions||
                   C.Period<=.02f||C.Period>7200.f||C.Height<.32f||C.Height>2.1f||C.Aim.ContainsNaN()||C.Aim.SizeSquared()>1.e15||
                   !FMath::IsFinite(C.Value+C.Height+C.Period+C.Face+C.Offset)||Data.Tell()+C.N*12>Data.TotalSize())return false;
                C.Job=Act(Action);C.Object=Item(Tag);
                FIntPoint Cell0(MAX_int32,MAX_int32);
                bool MovingSite=C.Family()==Area::Deck||C.Job==Act::RideEye||C.Job==Act::Train;
                if(MovingSite)Q.Global.Add(N);
                for(int32 J=0;J<C.N;J++){
                    auto& M=Q.Knots.AddDefaulted_GetRef();
                    Data<<M.At.X<<M.At.Y<<M.At.Z;
                    if(M.At.ContainsNaN()||M.At.SizeSquared()>1.e15)return false;
                    if(J>0)C.Length+=FVector3f::Distance(M.At,Q.Knots[C.First+J-1].At);
                    M.AtCm=C.Length;
                    if(MovingSite)continue;
                    const auto V=Cell(FVector(M.At));
                    if(V!=Cell0){
                        if(J>0&&FMath::Max(FMath::Abs(Cell0.X-V.X),FMath::Abs(Cell0.Y-V.Y))>1){
                            FVector Prev(Q.Knots[C.First+J-1].At);
                            double Step=1./FMath::Max(1.,FMath::CeilToDouble(FVector::Dist2D(Prev,FVector(M.At))/(Side*.65)));
                            for(double T=Step;T<1.;T+=Step)Q.Cells.FindOrAdd(Cell(FMath::Lerp(Prev,FVector(M.At),T))).AddUnique(N);
                        }
                        Q.Cells.FindOrAdd(V).AddUnique(N);Cell0=V;
                    }
                }
            }
            if(Data.IsError()||!Data.AtEnd()||Q.Knots.Num()!=Positions)return false;
            THAMES_EVENT96(Display,TEXT("TOWN104 census=%d points=%d neighbourhoods=%d map=%02X%02X%02X%02X"),Parts,Positions,Q.Cells.Num(),Stamp[0],Stamp[1],Stamp[2],Stamp[3]);
            return true;
        }
    }
}
void FThamesQuarter104::Open(FThamesLife& Life)
{
    const TCHAR* Args=FCommandLine::Get();
    if(FParse::Param(Args,TEXT("THNoQuarter104")))return;
    bWatch=FParse::Param(Args,TEXT("THTown104"))&&ThamesEvents96::Active();
    if(bWatch)FParse::Value(Args,TEXT("THAt104="),Watch);
    bLoaded=City104::House::Load(*this);
    if(!bLoaded){
        THAMES_EVENT96(Warning,TEXT("TOWN104 missing or invalid chart, retaining established services"));
        return;
    }
    // A station, row of shops and riverside crowd share a single bounded pool.
    if(Life.Junctions105)Life.Junctions105->Populate(*this);
    Density=24;Ensemble.SetNum(Density);
    Priority.Reserve(128);List.Reserve(256);Hearing.Reserve(30);
}
void FThamesQuarter104::Stop()
{
    for(auto& Performer:Ensemble)if(Performer.bLive||Performer.Last>=0)Performer.Rest();
    Playing=0;Refresh=-1;Priority.Reset();Hearing.Reset();
}
void FThamesQuarter104::Close()
{
    if(bWatch)THAMES_EVENT96(Display,TEXT("TOWN104 finish peak=%d requests=%d outfitChanges=%d"),Flash,Started,Changes);
    for(auto& Actor:Ensemble)Actor.Destroy();
    for(auto& Handle:Uniforms)Handle.Reset();
    Skin.Reset();Goods.Reset();
    bLoaded=false;
}
bool FThamesQuarter104::Ready(int32 Index,int& NewRequests)
{
    using namespace City104::House;
    if(Suits[Index].IsValid())return true;
    auto& Load=Uniforms[Index];
    if(!Load){
        if(NewRequests<=0)return false;
        Load=UAssetManager::GetStreamableManager().RequestAsyncLoad(Suit(Index));
        --NewRequests;++Started;
    }
    if(!Load||!Load->HasLoadCompleted())return false;
    Suits[Index]=Cast<USkeletalMesh>(Suit(Index).ResolveObject());
    if(!Suits[Index].IsValid()&&!bFailure){
        bFailure=true;
        THAMES_EVENT96(Warning,TEXT("TOWN104 missing suit %d"),Index);
    }
    return Suits[Index].IsValid();
}
void FThamesQuarter104::Tick(FThamesLife& Life,const FVector& SurfaceView,double Dt)
{
    using namespace City104;
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_LocalActivities);
    if(!bLoaded)return;
    if(Life.ClosedRoad96||!Life.Settings->Shows95(0)||Life.Settings->bIsolatePeople||Life.Settings->bNoLife){
        if(Playing||Refresh>=0.)Stop();return;
    }
    if(!Skin){
        TArray<FSoftObjectPath> Pages;
        for(int32 I=0;I<6;I++)Pages.Add(House::Portrait(I));
        Skin=UAssetManager::GetStreamableManager().RequestAsyncLoad(Pages);
        Pages.Reset();
        static_assert(UE_ARRAY_COUNT(ShopStock104)==int32(Item::Max));
        for(int32 I=1;I<int32(Item::Max);I++)Pages.AddUnique(House::Object(I));
        Goods=UAssetManager::GetStreamableManager().RequestAsyncLoad(Pages);
    }
    if(Skin&&Skin->HasLoadCompleted()&&!bFigures){
        for(int32 I=0;I<6;I++)Faces[I]=Cast<UTexture2D>(House::Portrait(I).ResolveObject());
        bFigures=true;
    }
    if(Goods&&Goods->HasLoadCompleted()&&!Objects[1].IsValid()){
        for(int32 I=1;I<int32(Item::Max);I++)Objects[I]=Cast<UStaticMesh>(House::Object(I).ResolveObject());
    }
    // The walking camera remains at the entry while Metro::View owns the actual POV.
    // Follow the live passenger for local actors only, preserving surface streaming.
    const auto Subway=Life.Metro104.Pin();
    const FVector& View=Subway&&Subway->Active()&&Subway->Ready?Subway->Eye:SurfaceView;
    const bool Cut=LastScene<0.||FVector::DistSquared(LastEye,View)>1600.*1600.||Life.Seconds+1.<LastScene;
    Previous=Time;
    if(LastScene<0.)Time=Life.Seconds;
    else Time+=FMath::Clamp(Dt,0.,.14);
    LastScene=Life.Seconds;
    if(Cut){Stop();LastEye=View;}
    if(Cut||Refresh<0.||Time>=Refresh||FVector::DistSquared(LastEye,View)>FMath::Square(460.)){
        Scan(Life,View);
        Refresh=Time+(Priority.IsEmpty()?.24:.137);LastEye=View;
    }
    Show(Life,View,FMath::Clamp(Dt,0.,.14));
}
void FThamesQuarter104::Scan(FThamesLife& Life,const FVector& Eye)
{
    using namespace City104;
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_ActivityScan);
    List.Reset();Priority.Reset();
    ++Stamp;
    if(Stamp>1000000000){Stamp=1;for(auto& Call:Schedule)Call.Seen=0;}
    FIntPoint Mid=House::Cell(Eye);
    for(int32 X=Mid.X-2;X<=Mid.X+2;X++)for(int32 Y=Mid.Y-2;Y<=Mid.Y+2;Y++){
        if(auto* Lot=Cells.Find({X,Y}))for(int32 N:*Lot){
            if(Schedule[N].Seen!=Stamp){List.Add(N);Schedule[N].Seen=Stamp;}
        }
    }
    List.Append(Global);
    const bool Rain=Life.Settings->Weather==5;
    const bool Night=Rain||Life.Settings->Weather==4;
    const auto Rail=Life.Metro104.Pin();
    const bool Tube=Rail&&Rail->Active()&&Rail->Ready;
    const bool Below=Tube&&Rail->Below&&Rail->Step!=FThamesMetro::EStep::Tap&&Rail->Step!=FThamesMetro::EStep::Paid;
    for(int32 Id:List){
        const auto& C=Schedule[Id];const bool Indoor=C.Inside();
        const bool Playground=C.Family()==Area::Play;
        const bool Folding=Playground||C.Family()==Area::Green;
        if(C.Family()==Area::Train){
            if(!Tube||C.Number()/1000!=Rail->Hub)continue;
            if(C.Job==Act::Platform&&!Rail->Track((C.Number()%1000)/100))continue;
        }else if(Below)continue;
        if(Playground&&Night)continue;
        const bool Key=(C.Rules&Focus)!=0;
        const bool Seat=C.Family()==Area::Seat;
        const bool Lane=C.Family()==Area::Lane;
        const bool Waiting=C.Family()==Area::Bus||C.Family()==Area::Pier||C.Family()==Area::Train;
        const double Range=Indoor?3110.:Playground?5260.:Seat?3010.:Lane?6510.:Waiting?5650.:4360.;
        const bool FixedFrame=(C.Family()==Area::Deck||C.Job==Act::RideEye||C.Job==Act::Train);
        if(C.Job==Act::RideEye&&FVector::DistSquared(Eye,Life.EyeCentre)>FMath::Square(12700.))continue;
        if(C.Family()==Area::Deck&&(!Life.bAlongside||FVector::DistSquared(Eye,Life.Deck.GetLocation())>FMath::Square(9300.)))continue;
        if(!FixedFrame){
            const FVector& At=FVector(Knots[C.First].At);
            if(FMath::Abs(At.Z-Eye.Z)>C.Length+1740.||FVector::DistSquared(At,Eye)>FMath::Square(C.Length+Range+375.))continue;
        }
        // Supply activity at every address, not every chair at once. Couples, reading
        // and feeding the birds take turns with unoccupied benches. A free seat always
        // remains usable: the sitter gets up at the beginning of the player's approach.
        if(Seat){
            const int32 Fraction=Rain?5:Night?13:38;
            // Scatter changes of occupancy across the minutes, never reset a
            // sitter in view just because the clock crossed a common boundary.
            const int32 Window=int32((Time+double(C.Seed%267))/267.);
            const bool Here=Ensemble.ContainsByPredicate([Id](const FWalker& A){return A.Last==Id;});
            if(!Here&&(C.Seed/17+Window*43)%100>=Fraction)continue;
        }
        if((Lane&&Night&&C.Seed%4<2)||(Folding&&Night&&!Key&&C.Seed%4!=1))continue;
        if(Rain&&!Key&&!Indoor&&!Waiting&&!(C.Rules&Shelter)&&!Seat&&C.Seed%5<2)continue;
        FSpot Shot;Shot.Key=Id;
        Sample(C,Shot.Frame,Life,Time);
        const FVector& Pos=Shot.Frame.Origin;
        const double Vertical=FMath::Abs(Pos.Z-Eye.Z);
        Shot.Range=FVector::Distance(Pos,Eye);
        if(!Shot.Frame.bShow||Shot.Range>Range+200.||Vertical>(Indoor?781.:1940.))continue;
        const bool Kept=Ensemble.ContainsByPredicate([Id](const FWalker& P){return P.Last==Id;});
        if(!Kept&&Shot.Range>Range)continue;
        // A back room cannot evict movement on the pavement. The actual open
        // threshold and distance to its usable centre both count.
        double HiddenRoom=0.;
        if(C.Family()==Area::Shop&&Life.Shops.IsValidIndex(C.Number())){
            const auto& Door=Life.Shops[C.Number()];
            const FVector Here=Door.Threshold.InverseTransformPositionNoScale(Eye);
            const double Sep=FMath::Abs(Here.Y);
            const double Radius=FMath::Min(565.,Door.Depth*.61);
            const bool InRoom=Here.X>=-13.&&Here.X<Door.Depth+110.&&Sep<Radius&&Vertical<310.;
            const bool Peering=Here.X<0.&&Sep<(143.+FMath::Abs(Here.X)*.74)&&Vertical<340.;
            if(!Peering&&!InRoom&&Shot.Range>(Kept?1680.:1290.))continue;
            HiddenRoom=InRoom?-910.:Peering?(Door.bOpen?-400.:356.):1290.;
        }
        if(C.Family()==Area::Train&&(Vertical>519.||(!FixedFrame&&FVector::Dist2D(Eye,Pos)<61.)))continue;
        Shot.Score=Shot.Range+FMath::Max(0.,Vertical-235.)*.74+HiddenRoom-(Kept?358.:0.)-(Key?451.:0.)-(Playground?500.:0.)+(Seat?265.:0.)+(Lane?425.:0.);
        if(C.Signal105>=0)Shot.Score-=Shot.Frame.Velocity>0.?1200.:535.;
        Priority.Add(MoveTemp(Shot));
    }
    Priority.Sort([](const FSpot& A,const FSpot& B){return A.Score==B.Score?A.Key<B.Key:A.Score<B.Score;});
    int32 Count=0;
    for(int32 I=0;I<Priority.Num()&&Count<Density;I++)
    {
        auto& Slot=Priority[I];const auto& C=Schedule[Slot.Key];
        const FVector& A=Slot.Frame.Origin;
        bool Free=true;
        for(int32 J=0;J<Count;J++){
            const FVector& B=Priority[J].Frame.Origin;
            if(FMath::Abs(A.Z-B.Z)<133.&&FVector::DistSquared2D(A,B)<FMath::Square((C.Rules&Junior)?61.:73.)){Free=false;break;}
        }
        if(!Free)continue;
        if(Count!=I)Priority[Count]=MoveTemp(Slot);
        Count++;
    }
    Priority.SetNum(Count,EAllowShrinking::No);
    for(auto& Person:Ensemble){
        if(Person.Last<0)continue;
        const bool Active=Priority.ContainsByPredicate([&](const FSpot& A){return A.Key==Person.Last;});
        if(!Active)Person.Rest();
    }
}
void FThamesQuarter104::Dress(City104::FWalker& Person,AThamesBindings* Owner)
{
    auto Attach=[this,Owner](TWeakObjectPtr<UStaticMeshComponent>& Mount,City104::Item Kind,const FTransform& Transform)
    {
        UStaticMeshComponent* M=Mount.Get();
        auto* Object=Objects[int32(Kind)].Get();
        if(Kind==City104::Item::None||!Object){
            if(M&&M->IsVisible())M->SetVisibility(false);
            return;
        }
        if(!M){
            M=NewObject<UStaticMeshComponent>(Owner,NAME_None,RF_Transient);
            M->SetCanEverAffectNavigation(false);M->SetMobility(EComponentMobility::Movable);
            M->SetupAttachment(Owner->GetRootComponent());M->SetCastShadow(false);
            M->SetGenerateOverlapEvents(false);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetVisibility(false);M->SetStaticMesh(Object);M->SetWorldTransform(Transform);
            M->RegisterComponent();M->SetComponentTickEnabled(false);Mount=M;
        }
        if(M->GetStaticMesh()!=Object)M->SetStaticMesh(Object);
        M->SetWorldTransform(Transform);
        if(!M->IsVisible())M->SetVisibility(true);
    };
    Attach(Person.Hand,Person.Prop,Person.Socket);
    Attach(Person.Second,Person.Accessory,Person.Other);
}
void FThamesQuarter104::Show(FThamesLife& Life,const FVector& Eye,double Dt)
{
    using namespace City104;
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_ActivityPoses);
    int Requests=Dt>.022?1:2,StartBudget=Dt>.022?1:2;
    Playing=0;Hearing.Reset();
    const bool Probe=bWatch&&(Time>=NextProbe||Time<NextProbe-1.);
    if(Probe)NextProbe=Time+.47;
    TArray<FVector,TInlineAllocator<32>> Present;
    for(auto& Selected:Priority){
        const int32 N=Selected.Key;
        const auto& C=Schedule[N];
        const int SkinId=2*((C.Seed>>4)%3)+(C.Body&1);
        if(!Ready(C.Body,Requests)||!bFigures||!Faces[SkinId].IsValid())continue;
        auto* Person=Ensemble.FindByPredicate([N](const FWalker& W){return W.Last==N;});
        const bool Fresh=!Person;
        if(Fresh&&StartBudget<=0)continue;
        FPlay V;
        Sample(C,V,Life,Time);
        if(!V.bShow||FVector::DistSquared(Eye,V.Origin)>FMath::Square(6990.)){if(Person)Person->Rest();continue;}
        const bool OnFoot=Life.bVisitor&&FMath::Abs(Life.Visitor.Z-V.Origin.Z)<148.;
        const double PlayerD=OnFoot?FVector::Dist2D(V.Origin,Life.VisitorPoint104(V.Origin)):1.e5;
        if(Fresh&&PlayerD<(C.Family()==Area::Seat?188.:109.))continue;
        if(Fresh){
            Person=Ensemble.FindByPredicate([&](const FWalker& W){return W.Last<0&&W.Model==C.Body;});
            if(!Person)Person=Ensemble.FindByPredicate([](const FWalker& W){return W.Last<0;});
            if(!Person)continue;
            StartBudget--;
            if(!Person->Prepare(Life.Host.Get(),Suits[C.Body].Get(),Faces[SkinId].Get(),C)){
                if(!bFailure){THAMES_EVENT96(Warning,TEXT("TOWN104 rig rejected %d"),C.Body);bFailure=true;}
                continue;
            }
            Person->Last=N;Person->Due=-1;Person->Position=V.Origin;Person->Yaw=V.Face;
            Person->LastShown=V.Origin;Person->bLive=true;Person->WasSeen=Time;
            Person->Scale=C.Height*((C.Rules&Junior)?.759f:1.f);++Changes;
        }
        const double D=FVector::Distance(Eye,V.Origin);
        auto* SkinMesh=Person->Mesh.Get();
        if(!SkinMesh){Person->Rest();continue;}
        const bool Seat=C.Family()==Area::Seat,Contact=PlayerD<(Life.BikeHere104()?1810.:144.);
        FVector StopAt=V.Origin;
        if(Seat&&PlayerD<163.&&!Life.BikeHere104()){
            const FVector Forward=FRotator(0,C.Face,0).Vector();
            Person->Wait=FMath::Min(1.,Person->Wait+Dt*2.16);
            const double Rise=FMath::SmoothStep(.0,.74,Person->Wait);
            V.Sit=1.-Rise;V.Lean+=17.*FMath::Sin(Rise*UE_DOUBLE_PI);
            StopAt+=Forward*(127.*Person->Wait);
            V.Face+=FMath::SmoothStep(.33,.99,Person->Wait)*66.;
        }else Person->Wait=FMath::Max(0.,Person->Wait-Dt*1.46);
        if(Seat&&Person->Wait>.96){Person->Rest();continue;}
        if(OnFoot&&!Seat&&(Contact||!Person->Motion.IsNearlyZero(.6))&&!V.bInAir&&C.Family()!=Area::Deck&&C.Job!=Act::RideEye){
            const FVector Heading=FRotator(0.,V.Face,0.).Vector();
            if(Selected.Range<2400.&&V.Sit<.24)
                Life.MakeRoom(StopAt,Heading,Person->Motion,float(Dt));
            StopAt+=Person->Motion;
            V.Yield=FMath::Clamp(Person->Motion.Size()*.017,0.,1.);
        }
        if(!Fresh&&OnFoot&&Life.BikeHere104()&&!V.bInAir&&V.Sit<.66&&C.Family()!=Area::Deck&&C.Job!=Act::RideEye){
            Life.GuardPed104(StopAt,Person->LastShown,Dt,24.5*Person->Scale);
        }else if(PlayerD<42.&&FVector::Dist2D(StopAt,Life.Visitor)<43.&&V.Sit<.66){Person->Rest();continue;}
        if(FVector::DistSquared(StopAt,Eye)>FMath::Square(7100.)){Person->Rest();continue;}
        if(C.Job==Act::Clerk||C.Job==Act::Host||C.Job==Act::Barista||C.Job==Act::Greet){
            if(OnFoot&&PlayerD<231.&&FMath::Abs(Life.Visitor.Z-V.Origin.Z)<80.){
                V.Aim=Life.Visitor+FVector(0,0,154.);V.Focus=1.;V.Chat=FMath::Max(.61,V.Chat);
            }
        }
        bool Blocked=false;
        for(const FVector& P:Present){
            if(FMath::Abs(P.Z-StopAt.Z)<117.&&FVector::DistSquared2D(P,StopAt)<56.*56.){Blocked=true;break;}
        }
        if(Blocked){Person->Rest();continue;}
        Present.Add(StopAt);
        const double Spin=FMath::FindDeltaAngleDegrees(Person->Yaw,V.Face);
        Person->Yaw+=FMath::Clamp(Spin,-280.*Dt,280.*Dt);
        Person->Position=StopAt;
        if(C.Signal105>=0&&Life.Junctions105&&Life.Junctions105->bAudit&&Life.Seconds>=Life.Junctions105->Audit)
            THAMES_EVENT96(Display,TEXT("FOOT105 t=%.3f site=%d seed=%d x=%.1f y=%.1f speed=%.2f"),
                Life.Seconds,C.Signal105,C.Seed,StopAt.X,StopAt.Y,V.Velocity);
        const bool Close=D<1240.,Action=C.Family()==Area::Play||C.Family()==Area::Deck||C.Job==Act::RideEye||C.Job==Act::Train;
        if(Fresh||Time>=Person->Due||FVector::DistSquared(StopAt,Person->LastShown)>FMath::Square(Close?2.:15.)){
            const int32 Old=SkinMesh->GetForcedLOD();
            const int32 Set=D<(Old==1?1060.:851.)?1:D<(Old==3?2090.:2510.)?2:3;
            const bool Casts=D<(Person->Shade?2810.:2410.);
            if(Old!=Set){SkinMesh->SetForcedLOD(Set);SkinMesh->UpdateLODStatus();}
            if(Casts!=Person->Shade){SkinMesh->SetCastShadow(Casts);Person->Shade=Casts;}
            const FTransform Root(FRotator(0.,Person->Yaw-90.,0.).Quaternion(),StopAt,FVector(Person->Scale));
            Person->Perform(C,V,Root,D);Dress(*Person,Life.Host.Get());
            Person->LastShown=StopAt;
            Person->Due=Time+(Close||(Action&&D<1960.)?0.:D<2200.?.024:D<3280.?.044:.077);
        }
        if(Life.bRange104)Life.RoleMax104=FMath::Max(Life.RoleMax104,FVector::DistSquared(Eye,Person->LastShown));
        Life.RegisterStreet104(Person->LastShown,24.5*Person->Scale,(V.Sit>.6?126.:178.)*Person->Scale,2000000+N);
        ++Playing;
        if(D<1750.){
            FVoice& A=Hearing.AddDefaulted_GetRef();A.Pos=StopAt;A.ID=uint16(N);A.Kind=uint8(C.Job);
            A.Weight=V.Chat>.22?2:V.Velocity>26.?1:0;A.Cue=C.Address;
        }
        if(Probe&&(D<1700.||C.Address==Watch))
            THAMES_EVENT96(Display,TEXT("LOCAL104 t=%.3f address=%d who=%d role=%s item=%s body=%d pose=%d lod=%d at=%.1f,%.1f,%.1f face=%.1f phase=%.3f work=%.3f walk=%.2f sit=%.2f hands=%.1f,%.1f,%.1f"),
                Time,C.Address,N,ActName[uint8(C.Job)],ItemName[uint8(Person->Prop)],C.Body,SkinMesh->BoneSpaceTransforms.Num(),SkinMesh->GetForcedLOD(),StopAt.X,StopAt.Y,StopAt.Z,Person->Yaw,V.Phase,V.Work,V.Velocity,V.Sit,Person->Socket.GetLocation().X,Person->Socket.GetLocation().Y,Person->Socket.GetLocation().Z);
    }
    Flash=FMath::Max(Playing,Flash);
}
