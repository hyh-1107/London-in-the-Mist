// Local street services. The old metropolitan replay bank remains off. Only the selected
// vehicle bodies, rolling axles, animated coats and roosts own soft mesh references.
#include "ThamesLife.h"
#include "ThamesJunction105.h"
#include "ThamesDistrict.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "ThamesEvents96.h"
#include "ThamesData.h"
#include "Engine/StaticMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

namespace ThamesStreets
{
using Run=FThamesLife::FRun95;
static FVector Sample(const Run& R,double Distance)
{
    if(R.bLimited104&&!R.bClosed104){
        if(Distance<=0.)return FVector(R.Course[0]);
        if(Distance>=R.Loop-.001)return FVector(R.Course.Last());
    }
    const double At=Distance/R.Pitch;
    const double A=FMath::FloorToDouble(At);
    const int32 N=R.Course.Num();
    const int32 I=(int64(A)%N+N)%N;
    return FMath::Lerp(FVector(R.Course[I]),FVector(R.Course[I+1==N?0:I+1]),At-A);
}
static FTransform Pose(const Run& R,double Distance,double Stamp)
{
    const double Look=FMath::Clamp(.507*R.Length,69.,648.);
    const FVector Before=Sample(R,Distance-Look),After=Sample(R,Distance+Look);
    FVector C=Sample(R,Distance);
    FQuat Q=FRotationMatrix::MakeFromYZ(After-Before,FVector::UpVector).ToQuat();
    if(R.Tag==3)
    {
        C.Z+=2.41*FMath::Sin(Stamp*1.475);
        Q=Q*FQuat(FVector::RightVector,.007*FMath::Sin(Stamp*1.733));
    }
    else
    {
        // Average axle contact, not the centre of the chassis, on the bridge crown.
        C.Z=.44*C.Z+.28*(Before.Z+After.Z);
    }
    return FTransform(Q.GetNormalized(),C);
}
struct FDeparture104
{
    double Distance=0.,NextStop=0.,Speed=0.,Pause=0.;
};
static FDeparture104 Depart104(const Run& R,double Stamp)
{
    FDeparture104 Out;
    if(R.bLimited104)
    {
        const double Turn=FMath::Fmod(R.Start+R.Phase104+Stamp*R.Nominal,R.Loop);
        Out.Distance=Turn<0.?Turn+R.Loop:Turn;
    }
    else
    {
        Out.Distance=R.Start;Out.NextStop=R.Stop*R.Pitch;
        if(Out.NextStop<R.Start)Out.NextStop+=R.Loop;
        Out.Speed=R.Nominal;Out.Pause=0.;
        // Seek a deterministic departure and station hold for frozen stills, maps and late starts.
        if(R.Stop>=0)
        {
            const double Brake=R.Nominal/198.,Period=R.Loop/R.Nominal+13.+Brake;
            const double Entry=(Out.NextStop-R.Start)/R.Nominal+Brake*.5;
            const double Phase=FMath::Fmod(Stamp,Period);
            if(Phase<Entry-Brake)Out.Distance+=Phase*R.Nominal;
            else if(Phase<Entry)
            {
                Out.Speed=(Entry-Phase)*198.;
                Out.Distance=Out.NextStop-.5*Out.Speed*(Entry-Phase);
            }
            else if(Phase<Entry+13.)
            {
                Out.Distance=Out.NextStop;Out.Speed=0.;Out.Pause=Entry+13.-Phase;Out.NextStop+=R.Loop;
            }
            else
            {
                const double T=Phase-Entry-13.;
                Out.Speed=FMath::Min(T*198.,R.Nominal);
                Out.Distance=Out.NextStop+(T<Brake?.5*Out.Speed*T:(T-.5*Brake)*R.Nominal);
                Out.NextStop+=R.Loop;
            }
        }
        else Out.Distance+=R.Nominal*Stamp;
    }
    return Out;
}
#include "ThamesCrossings104.inl"
static void Advance(Run& R,double Dt,double Stamp,FThamesLife& World)
{
    if(R.bLimited104){Move104(R,Dt,Stamp,World);return;}
    const bool First=R.LastClock<0. || Stamp<R.LastClock-.01 || Stamp-R.LastClock>Dt+.84;
    if(First)
    {
        const auto Gate=Depart104(R,Stamp);
        R.Distance=Gate.Distance;R.NextStop=Gate.NextStop;R.Speed=Gate.Speed;R.Pause=Gate.Pause;
        if(World.Junctions105)World.Junctions105->Start(R,Stamp);
        R.Body=Pose(R,R.Distance,Stamp);
    }
    R.LastClock=Stamp;
    if(First||Dt<=0.)return;
    if(R.Pause>0.){R.Pause=FMath::Max(0.,R.Pause-Dt);return;}
    double Room=R.Stop>=0?R.NextStop-R.Distance:1.e8;
    if(World.Junctions105)Room=FMath::Min(Room,World.Junctions105->Allow(R,Stamp));
    R.bWaiting=false;
    if(R.Tag==1&&!R.bPendingClear96)
    {
        const FVector Here=R.Body.GetLocation();
        auto Yield=[&](const FVector& P,double Shoulder,double Back)
        {
            const FVector L=R.Body.InverseTransformPositionNoScale(P);
            if(L.Z< -136.||L.Z>R.Height||L.Y<0.||L.Y>R.Length+Back+2024.)return;
            // Check the centreline around bends, including the displacement of the front corner.
            const double Along=FMath::Max(0.,L.Y-Back);
            const FVector Nose=Sample(R,R.Distance+Along);
            const double Limit=R.Width+Shoulder;
            if(FMath::Abs(L.X)>Limit&&FVector::DistSquared2D(Nose,P)>FMath::Square(Limit+Back))return;
            Room=FMath::Min(Room,FMath::Max(0.,Along-R.Length-84.));
            R.bWaiting=true;
        };
        if(World.bVisitor&&(!World.Runs95.IsValidIndex(World.Support100)||&R!=&World.Runs95[World.Support100])&&FVector::DistSquared2D(Here,World.Visitor)<FMath::Square(2700.))Yield(World.Visitor,World.BikeHere104()?144.:64.,World.BikeHere104()?84.:0.);
        for(int32 J:World.Motors104)
        {
            const auto& Other=World.Runs95[J];
            if(Other.bDepart104)continue;
            if(&Other==&R||!Other.bLive||Other.bPendingClear96||Other.Tag!=1)continue;
            if(FVector::DistSquared2D(Here,Other.Body.GetLocation())>FMath::Square(3100.))continue;
            const double Alignment=FVector::DotProduct(R.Body.GetUnitAxis(EAxis::Y),Other.Body.GetUnitAxis(EAxis::Y));
            if(Alignment>.66)Yield(Other.Body.GetLocation(),Other.Width+12.,Other.Length);
        }
    }
    const double Aim=FMath::Min(R.Nominal,FMath::Sqrt(2.*198.*Room));
    const double Old=R.Speed;
    R.Speed=FMath::Clamp(Aim,FMath::Max(0.,Old-431.*Dt),Old+198.*Dt);
    const double Shift=FMath::Min(Room,(R.Speed+Old)*.5*Dt);
    if(Shift<.01&&Room<1.)R.Speed=0.;
    R.Distance+=Shift;
    if(R.Stop>=0&&R.Distance>=R.NextStop-.23)
    {
        R.Distance=R.NextStop;R.NextStop+=R.Loop;R.Pause=13.;R.Speed=0.;
    }
    R.Body=Pose(R,R.Distance,Stamp);
}
// Re-enabling a service, fast travel and jumping the scene clock may place
// an entire moving vehicle over the visitor. Keep its real schedule running
// without rendering or collision until the tail has cleared the landing zone.
static bool Occupied96(const Run& R,const FVector& Visitor,bool Rebase)
{
    const FVector P=R.Body.InverseTransformPositionNoScale(Visitor);
    if(P.Z< -142.||P.Z>R.Height+14.)return false;
    const double Margin=R.bPendingClear96?837.:Rebase||!R.bShowing?111.:-9.;
    return FMath::Abs(P.X)<R.Width+Margin&&FMath::Abs(P.Y)<R.Length+Margin;
}
}
#include "ThamesCatchment104.inl"
bool FThamesLife::OpenStreet95(const TSharedPtr<FJsonObject>& Data,const TMap<FString,TSoftObjectPtr<UStaticMesh>>& Catalogue)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_CommunityOpen);
    using FS=FThamesSurvey;
    TSharedPtr<FJsonObject> Local;
    const TSharedPtr<FJsonObject>* Section=nullptr;
    if(Data->TryGetObjectField(TEXT("street95"),Section))Local=*Section;
    bool Preview=false;
#if WITH_EDITOR
    if(!Local&&FParse::Param(FCommandLine::Get(),TEXT("THLayers96"))&&FParse::Param(FCommandLine::Get(),TEXT("SurveyTest")))
    {
        FString Text;
        if(FFileHelper::LoadFileToString(Text,*(FPaths::ProjectDir()/TEXT("../build/Review96/streets.json"))))
        {
            Preview=true;
            if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Local))return false;
        }
    }
#endif
    if(!Local)return true;
    if(!bArchitectureOnly||!Walkers.IsEmpty()||Local->GetIntegerField(TEXT("edition"))!=95)return false;
    bStreet95=true;bWatch95=FParse::Param(FCommandLine::Get(),TEXT("THCensus95"));
    const int32 First=Companies.Num();
    for(const auto& Key:Local->GetArrayField(TEXT("models")))
    {
        FCompany& C=Companies.AddDefaulted_GetRef();
        C.Id=Key->AsString();
        C.Model=Catalogue.FindRef(C.Id);
#if WITH_EDITOR
        if(Preview)
        {
            const FString Object=FString(TEXT("/Game/Thames/Mesh/"))+C.Id.Mid(2,2)+TEXT("/")+C.Id+TEXT(".")+C.Id;
            C.Model=TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Object));
        }
#endif
        if(C.Model.IsNull()){THAMES_EVENT96(Error,TEXT("THAMES_STREET95 uncooked asset %s"),*C.Id);return false;}
    }
    auto Good=[&](int I){return I>=First&&Companies.IsValidIndex(I);};
    if(!FParse::Param(FCommandLine::Get(),TEXT("THNoPavements")))
    for(const auto& Value:Local->GetArrayField(TEXT("walks")))
    {
        const auto& Row=Value->AsObject();
        const auto& V=Row->GetArrayField(TEXT("p"));
        if(V.Num()<24||V.Num()%3!=0)return false;
        FWalkLane L{};
        L.First=Footfalls.Num();L.Steps=V.Num()/3;L.Hz=1.f/float(Row->GetNumberField(TEXT("t")));
        FBox Bounds(ForceInit);
        for(int J=0;J<V.Num();J+=3)
        {
            const FVector P=FS::V(V,J);
            Bounds+=P;Footfalls.Add(FVector3f(P));
        }
        L.X=float(Bounds.GetCenter().X);L.Y=float(Bounds.GetCenter().Y);L.Radius=float(Bounds.GetExtent().Size2D());
        if(L.Hz<=0.f||L.Hz>.4f||L.Radius>4800.f)return false;
        L.Member=Walkers.Num();
        for(const auto& Actor:Row->GetArrayField(TEXT("people")))
        {
            const auto& Args=Actor->AsArray();if(Args.Num()!=3&&Args.Num()!=8)return false;
            auto& J=Walkers.AddDefaulted_GetRef();
            J.Company=First+int32(Args[0]->AsNumber());if(!Good(J.Company))return false;
            Companies[J.Company].bCrowd=true;
            if(Args.Num()==8)
            {
                const int Dry=J.Company;
                J.Company=First+int32(Args[3]->AsNumber());
                J.Umbrella=First+int32(Args[4]->AsNumber());
                if(!Good(J.Company)||!Good(J.Umbrella))return false;
                auto& Coat=Companies[J.Company];
                Coat.bCrowd=true;Coat.Dry=Dry;Coat.Hand=FS::V(Args,5);
            }
            J.Start=float(Args[1]->AsNumber());J.Scale=float(Args[2]->AsNumber());
            ++L.Count;
        }
        WalkGrid.FindOrAdd(FIntPoint(FMath::FloorToInt(L.X/6400.f),FMath::FloorToInt(L.Y/6400.f))).Add(WalkLanes.Add(L));
    }
    for(const auto& Value:Local->GetArrayField(TEXT("roosts")))
    {
        const auto& Row=Value->AsObject();
        const auto& Bag=Row->GetArrayField(TEXT("ids"));
        if(Bag.Num()!=4||Flock.Num()>=100)return false;
        const int Id=Flock.Num();
        const FVector A=FS::V(Row->GetArrayField(TEXT("a"))),B=FS::V(Row->GetArrayField(TEXT("b")));
        for(int J=0;J<4;++J)
        {
            const int I=First+int32(Bag[J]->AsNumber());if(!Good(I))return false;
            auto& M=Companies[I].Members.AddDefaulted_GetRef();
            M.Local=100+Id*4+J;M.Far=4470.;M.Pivot=B;
            M.At=FTransform((B-A).GetSafeNormal2D().Rotation(),A,FVector(1.031+.032*((Id*7)%5)));
            IndexLocal(M);
        }
    }
    for(const auto& Value:Local->GetArrayField(TEXT("rides")))
    {
        auto& R=Runs95.AddDefaulted_GetRef();
        const auto& Row=Value->AsObject();
        R.Service=FName(*Row->GetStringField(TEXT("key")));
        R.Tag=Row->GetIntegerField(TEXT("tag"));
        R.Length=Row->GetNumberField(TEXT("half"));R.Width=Row->GetNumberField(TEXT("width"));
        R.Height=R.Length>500.?449.:R.Length>200.?187.:165.;
        R.Nominal=Row->GetNumberField(TEXT("speed"));R.Start=Row->GetNumberField(TEXT("start"))*100.;
        R.Stop=Row->GetIntegerField(TEXT("stop"));
        const auto& V=Row->GetArrayField(TEXT("p"));if(V.Num()<12||V.Num()%3)return false;
        R.Loop=0.;
        for(int J=0;J<V.Num();J+=3)
        {
            const FVector P=FS::V(V,J);
            const double Gap=FVector::Dist(P,FS::V(V,(J+3)%V.Num()));
            if(!FMath::IsFinite(Gap)||Gap>184.||Gap<.01)return false;
            R.Loop+=Gap;R.Course.Add(FVector3f(P));
        }
        if((R.Tag!=1&&R.Tag!=3)||R.Start>R.Loop||R.Nominal<22.||R.Stop>=R.Course.Num())return false;
        R.Pitch=R.Loop/R.Course.Num();R.Number104=Runs95.Num()-1;
        for(const auto& K:Row->GetArrayField(TEXT("kit")))
        {
            const auto& Bits=K->AsArray();if(Bits.Num()!=9)return false;
            FKit95& M=R.Parts.AddDefaulted_GetRef();
            M.Company=First+int32(Bits[0]->AsNumber());if(!Good(M.Company))return false;
            M.Rest=FTransform(FS::Q(Bits,4),FS::V(Bits,1));M.Radius=float(Bits[8]->AsNumber());
            Companies[M.Company].bVehicle=R.Tag==1;Companies[M.Company].bWater=R.Tag==3;
        }
        if(R.Stop>=0)
        {
            const auto& Strip=Row->GetObjectField(TEXT("strip"));
            R.Panel=FTransform(FRotator(0.,Strip->GetNumberField(TEXT("yaw")),0.),FS::V(Strip->GetArrayField(TEXT("place"))));
            R.Frame=First+Strip->GetIntegerField(TEXT("frame"));if(!Good(R.Frame))return false;
            for(const auto& Digit:Strip->GetArrayField(TEXT("times")))
            {
                const int I=First+int32(Digit->AsNumber());if(!Good(I))return false;
                R.Times.Add(I);
            }
            if(R.Times.Num()!=5)return false;
        }
    }
    if(!OpenRoad104()){THAMES_EVENT96(Error,TEXT("ROAD104 cannot read vehicle schedule"));return false;}
    THAMES_EVENT96(Display,TEXT("THAMES_STREET95 assets=%d paths=%d pedestrians=%d roosts=%d runs=%d preview=%d activity=%d"),
        Companies.Num()-First,WalkLanes.Num(),Walkers.Num(),Flock.Num(),Runs95.Num(),int(Preview),Settings->Activity95);
    return true;
}

void FThamesLife::StepStreet95(const FVector& Eye,double Delta)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_ActiveStreets);
    Road95=River95=0;
    Dispatch104(Eye,Delta);
    int32 Nearby=0,Queued=0,Arrivals=0,NearId=INDEX_NONE;
    double Closest104=1.e27;
    auto Send=[this](int32 Slot,int32 Identity,const FTransform& Pose,double D)
    {
        auto& C=Companies[Slot];
        C.bPavement=true;C.PavementNearest=FMath::Min(C.PavementNearest,D);
        C.Current.Add(Pose);C.Selection.Add(Identity);
    };
    for(const int32 Slot104:Active104)
    {
        auto& R=Runs95[Slot104];
        const int32 N=Slot104+1;
        R.bLive=true;
        {
            const bool Dwell=R.Pause>0.;
            const double Dt=FMath::Clamp(Delta,0.,.15);
            const bool Reset=R.LastClock<0.||Seconds<R.LastClock-.01||Seconds-R.LastClock>Dt+.84;
            ThamesStreets::Advance(R,Dt,Seconds,*this);
            if(FVector::DistSquared(Eye,R.Body.GetLocation())>FMath::Square(R.Limit104())){
                R.Sleep104(Seconds);continue;
            }
            if(R.bDepart104){R.bShowing=false;continue;}
            if(R.Tag==1)
            {
                // Keep only a *visible* moving roof that was positively traced under
                // descending soles. Respawns and unproven overlaps still defer.
                const bool Landing100=!Reset&&R.bShowing&&(Support100==N-1||Approach100==N-1);
                const bool Hold=!Landing100&&ThamesStreets::Occupied96(R,Visitor,Reset||!bVisitor);
                if(Hold!=R.bPendingClear96&&bWatch95)
                    THAMES_EVENT96(Display,TEXT("THAMES_ROAD96 service=%d deferred=%d clock=%.3f distance=%.1f"),
                        N,int(Hold),Seconds,FVector::Dist2D(Visitor,R.Body.GetLocation()));
                R.bPendingClear96=Hold;
                if(Hold){R.bShowing=false;R.bWaiting=false;}
            }
            if(!Dwell&&R.Pause>0.&&!R.bLimited104)++Calls95;
        }
        if(!R.bLive||R.bPendingClear96)continue;
        const double D=FVector::DistSquared(Eye,R.Body.GetLocation());
        const double Far=R.Horizon104();
        const bool Visible=D<FMath::Square(Far+(R.bShowing?2710.:0.));
        R.bShowing=false;
        if(D>FMath::Square(Far+7490.))continue;
        bool Ready=true;
        for(const auto& Piece:R.Parts)
        {
            auto& C=Companies[Piece.Company];
            C.bPavement=true;Ready&=C.Model.IsValid();
        }
        // One visibility decision per service. No windows, plates or axles floating on their own.
        if(!Visible||!Ready)continue;
        if(R.bLimited104&&D<4200.*4200.&&R.Number104!=Support100&&R.Number104!=Approach100){
            // If a stopped approach had no safe gap, suppress it outside
            // the field of view instead of ever drawing two intersecting shells.
            if(ThamesStreets::OffView104(*this,R.Body.GetLocation())&&ThamesStreets::Parked104(R,*this)){
                R.bDepart104=true;++StartDefers104;continue;
            }
        }
        R.bShowing=true;
        TrafficView104.Add(N-1);
        if(R.Tag==1){
            ++Nearby;
            if(R.bWaiting||R.Pause>0.)++Queued;
            if(R.bWrapped104)++Arrivals;
            if(D<Closest104){Closest104=D;NearId=N-1;}
        }
        if(R.Tag==3)++River95;else ++Road95;
        int32 PieceId=N*64;
        for(const auto& Piece:R.Parts)
        {
            FTransform T=Piece.Rest;
            if(Piece.Radius>0.f)
            {
                const double Angle=FMath::Fmod(-R.Distance/Piece.Radius,UE_DOUBLE_TWO_PI);
                T.SetRotation((FQuat(FVector::ForwardVector,Angle)*T.GetRotation()).GetNormalized());
            }
            Send(Piece.Company,3000000+PieceId++,T*R.Body,D);
        }
    }
    for(int32 Sign104:Signs104){
        const auto& R=Runs95[Sign104];
        if(R.Frame>=0)
        {
            const double D=FVector::DistSquared(Eye,R.Panel.GetLocation());
            if(D<FMath::Square(13500.))
            {
                for(int K:R.Times)Companies[K].bPavement=true;
                Companies[R.Frame].bPavement=true;
                if(D<FMath::Square(8830.))
                {
                    // The display may be close even when the bus is asleep.
                    const auto At=ThamesStreets::Depart104(R,Seconds);
                    const double ETA=R.bLive?(R.NextStop-R.Distance)/R.Nominal:(At.NextStop-At.Distance)/R.Nominal;
                    const int Time=!ThamesStreets::Available104(*this,R)?4:(R.bLive?R.Pause:At.Pause)>0.||ETA<18.?0:ETA<=60.?1:ETA<=120.?2:3;
                    Send(R.Frame,3010001,R.Panel,D);
                    Send(R.Times[Time],3010002,R.Panel,D);
                }
            }
        }
    }
    if(bDetail104&&Elapsed>=NextCars104){
        NextCars104=Elapsed+.49;
        const auto* Closest=Runs95.IsValidIndex(NearId)?&Runs95[NearId]:nullptr;
        const FVector Here=Closest?Closest->Body.GetLocation():FVector::ZeroVector;
        int32 Overlap=0;
        for(int32 I:TrafficView104)for(int32 J:TrafficView104){
            if(J<=I||Runs95[I].Tag!=1||Runs95[J].Tag!=1)continue;
            if(ThamesStreets::Blocks104(Runs95[I],Runs95[J],-28.)){
                ++Overlap;
                THAMES_EVENT96(Display,TEXT("ROAD104 close t=%.3f a=%d b=%d da=%.1f db=%.1f"),Seconds,I,J,Runs95[I].Distance,Runs95[J].Distance);
            }
        }
        THAMES_EVENT96(Display,TEXT("ROAD104 t=%.3f time=%.3f cars=%d queued=%d standing=%d view=%d active=%d near=%d line=%d deck=%d speed=%.2f yaw=%.2f xyz=%.2f,%.2f,%.2f holds=%d yield=%d ends=%d defer=%d overlaps=%d"),
            Seconds,Elapsed,Nearby,Queued,Arrivals,TrafficView104.Num(),Motors104.Num(),NearId,Closest?Closest->Line104:-1,Closest?Closest->DeckKey104:-1,Closest?Closest->Speed:0.,Closest?Closest->Body.GetUnitAxis(EAxis::Y).Rotation().Yaw:0.,Here.X,Here.Y,Here.Z,Rules104,Yields104,ParkCount104,StartDefers104,Overlap);
    }
    if(bWatch95&&!Runs95.IsEmpty()&&Elapsed>=Census95)
    {
        Census95=Elapsed+.81;
        const FRun95& B=Runs95[0];
        THAMES_EVENT96(Display,TEXT("THAMES_CENSUS95 clock=%.2f active=%d walkers=%d traffic=%d water=%d pigeons=%d calls=%d bus=%.1f,%.1f speed=%.1f dwell=%.2f wait=%d"),
            Seconds,Settings->Activity95,OnPavement,Road95,River95,Startled,Calls95,
            B.Body.GetLocation().X,B.Body.GetLocation().Y,B.Speed,B.Pause,int(B.bWaiting));
    }
}
bool FThamesLife::Traffic95(const FVector& Q,const FVector& From,double Shoulder) const
{
    if(!Settings||!Settings->Shows95(1))return false;
    for(int32 Moving:TrafficView104)
    {
        const auto& R=Runs95[Moving];
        if((Runs95.IsValidIndex(Support100)&& &R==&Runs95[Support100])||!R.bShowing||R.Tag!=1||FVector::DistSquared2D(Q,R.Body.GetLocation())>FMath::Square(871.))continue;
        auto Margin=[&R](const FVector& P)
        {
            const FVector L=R.Body.InverseTransformPositionNoScale(P);
            if(L.Z< -122.||L.Z>R.Height-17.)return 1.e4;
            return FMath::Max(FMath::Abs(L.X)-R.Width,FMath::Abs(L.Y)-R.Length);
        };
        const double Now=Margin(Q);
        if(Now<Shoulder&&(Q==From||Now<Margin(From)+.0001))return true;
    }
    return false;
}
void FThamesLife::CloseStreet95()
{
    if(!bStreet95)return;
    if(bDetail104)THAMES_EVENT96(Display,TEXT("ROAD104 finish routes=%d yields=%d stops=%d arrivals=%d release=%d"),Lanes104,Yields104,Rules104,ParkCount104,Releases104);
    Active104.Reset();RouteCells104.Reset();Seen104.Reset();Signs104.Reset();Consider104.Reset();Bodies104.Reset();
    TrafficView104.Reset();Motors104.Reset();Runs95.Reset();Flock.Reset();Walkers.Reset();WalkGrid.Reset();NearbyLanes.Reset();WalkLanes.Reset();Footfalls.Reset();PavementLevels104.Reset();PavementTick104=0;
    WalkerCell=FIntPoint(MAX_int32,MAX_int32);
    bStreet95=false;bWatch95=false;Road95=River95=Calls95=0;Census95=0.;
}
