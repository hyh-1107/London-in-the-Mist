#include "ThamesCircuit96.h"
#include "ThamesEvents96.h"
#include "ThamesWalker.h"
#include "GameFramework/PlayerController.h"
#include "Misc/ConfigCacheIni.h"

namespace ThamesCircuit96
{
    static const TCHAR* const Section=TEXT("Thames.Rider96");
    FString FCircuit::RecordKey(int Track)const{
        const auto Base=FString::Printf(TEXT("Banks99_%d_%d_%d_%d"),Track,int(Style),int(bAssist),Chassis99);
        return Ratio102==1?Base:Base+FString::Printf(TEXT("_D%d"),Ratio102);
    }
    void FCircuit::Refresh(bool Test){
        for(int i=0;i<MaxCourses98;++i){Best[i]=0.;for(double& S:Splits[i])S=0.;}
        bRead=false;Read(Test);
    }
    void FCircuit::Read(bool Test)
    {
        if(bRead)return;
        bRead=true;
        if(Test)return;
        for(int I=0;I<RaceCount98();++I)
        {
            FString Value;
            if(!GConfig->GetString(Section,*RecordKey(I),Value,GGameUserSettingsIni))continue;
            TArray<FString> Values;Value.ParseIntoArray(Values,TEXT(","));
            const int32 Wanted=Tour98(I).Count;
            if(Values.Num()!=Wanted)continue;
            bool Valid=true;
            double Last=0.;
            for(int32 J=0;J<Wanted;++J)
            {
                double Instant=FCString::Atod(*Values[J]);
                if(!FMath::IsFinite(Instant)||Instant<=Last||Instant>86400.){Valid=false;break;}
                Splits[I][J]=Last=Instant;
            }
            if(Valid)Best[I]=Last;
        }
    }
    void FCircuit::Store(bool Test)
    {
        bNewBest=Best[Course]==0.||Time<Best[Course];
        if(!bNewBest)return;
        Best[Course]=Time;
        SaveTape(Test);
        FString Value;
        for(int32 I=0;I<Count;++I)
        {
            Splits[Course][I]=Current[I];
            if(I)Value+=TEXT(",");
            Value+=FString::Printf(TEXT("%.4f"),Current[I]);
        }
        if(!Test)
        {
            GConfig->SetString(Section,*RecordKey(Course),*Value,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
    }
    bool FCircuit::Choose(const FThamesLife& Life,int32 Track)
    {
        if(Track<0||Track>=RaceCount98())return false;
        Course=Track;Count=Meta().Count;
        if(Count<=0||Count>MaxGates98)return false;
        if(Track>=3)
        {
            Run=INDEX_NONE;Start=0.;
            Length=Meta().Road.Length;
            if(Meta().Road.Last<3||Length<1000.)return false;
            Pitch=Length/Meta().Road.Last;
        }
        else
        {
            // A kerb or road layout adjustment can legitimately change loop length.
            // Bind to the service identifier instead of guessing it from dimensions.
            const FName Route(Track==1?TEXT("88 / B"):TEXT("Bridge commuter"));
            Run=Life.Runs95.IndexOfByPredicate([Route](const FThamesLife::FRun95& R)
            {return R.Tag==1&&R.Service==Route&&R.Pitch>1.&&R.Loop>42000.&&R.Course.Num()>80;});
            if(Run==INDEX_NONE)return false;
            auto& Lane=Life.Runs95[Run];
            Course=Track;
            Start=Track==1?2520.:Track==0?5030.:10200.;
            Length=Track==0?42000.:Lane.Loop;
            Pitch=Lane.Pitch;
        }
        Fx=FExtras98{};
        if(Meta().Sprint&&Format>1)Format=1;
        Arc=High=Time=Feedback=Error=ReadyFor=GateTimer=DeltaPB=0.;
        Cap=2850.;Passed=0;bNewBest=false;Eligible=true;
        Lap=0;Laps=Rounds(Track);Place=1;Shelter=Distance=Peak=0.;SavedEnergy=1.;
        Tape.Reset();Playback.Reset();Cursor=0;GhostAt=0.;
        return true;
    }
    FVector FCircuit::At(const FThamesLife& Life,double Position) const
    {
        return Lane98(Life,Position,Fx.WantCut,Fx.Ways);
    }
    double FCircuit::Locate(const FThamesLife& Life,const FVector& Feet)
    {
        // Search along a narrow band of the curve, so a parallel oncoming lane
        // or cutting across the roundabout can never skip a gate.
        const double Low=FMath::Max(-550.,Arc-680.);
        const double End=FMath::Min(Gate(FMath::Min(Count,Passed+1))+720.,Arc+750.);
        double Here=Arc,BestD=1.e28;
        FVector Prev=At(Life,Low);
        for(double I=Low;I<End;I+=78.)
        {
            const FVector Next=At(Life,I+78.);
            const FVector V=Next-Prev;
            const double A=FMath::Clamp(((Feet.X-Prev.X)*V.X+(Feet.Y-Prev.Y)*V.Y)/FMath::Max(1.,V.SizeSquared2D()),0.,1.);
            const double D=FVector::DistSquared2D(Prev+V*A,Feet);
            if(D<BestD){BestD=D;Here=I+78.*A;}
            Prev=Next;
        }
        Error=FMath::Sqrt(BestD);
        Arc=Here;
        return Here;
    }
}
void AThamesWalker::OpenCircuit96()
{
    FThamesTune102 Fit;Fit.Read(Options.Tune102[Options.Bike99]);
    if(Ride96.Chassis99!=Options.Bike99||Ride96.Ratio102!=Fit.Ratio){
        Ride96.Chassis99=Options.Bike99;Ride96.Ratio102=Fit.Ratio;Ride96.Refresh(Ephemeral96());}
    else Ride96.Read(Ephemeral96());
    if(Options.bTestProfile)
        THAMES_EVENT96(Display,TEXT("THAMES_PROFILE96 times=%.4f/%.4f/%.4f"),Ride96.Best[0],Ride96.Best[1],Ride96.Best[2]);
    BeginStay96(ThamesStay96::EPanel::Ride);
    Stay96.Choice=Ride96.Selected;
}
void AThamesWalker::RideKeys96(APlayerController* PC,FKey Intent)
{
    auto Key=[PC,Intent](FKey K){return K==Intent||PC->WasInputKeyJustPressed(K);};
    auto& C=Ride96;
    using ThamesCircuit96::EPhase;
    if(C.Active()){
        auto Resume99=[&](){
            C.PauseAction99=0;EndStay96(false);Speed=C.PauseSpeed99;
            THAMES_EVENT96(Display,TEXT("R99 resume course=%d t=%.3f"),C.Course+1,C.Time);
        };
        const bool Back=Key(EKeys::Escape)||Key(EKeys::BackSpace)||Key(EKeys::N);
        if(C.PauseAction99){
            if(Back){C.PauseAction99=0;return;}
            if(Key(EKeys::Enter)){
                const int Action=C.PauseAction99;
                const int Again=C.Course;
                Resume99();
                if(Action==1){RaceRejoin98(false);return;}
                if(Action==2){StartCircuit96(Again);return;}
                StopCircuit96(true);
            }
            return;
        }
        if(Back||Key(EKeys::Enter)){Resume99();return;}
        if(Key(EKeys::R)&&C.Phase==EPhase::Run)C.PauseAction99=1;
        else if(Key(EKeys::Z))C.PauseAction99=2;
        else if(Key(EKeys::X))C.PauseAction99=3;
        if(C.PauseAction99)THAMES_EVENT96(Display,TEXT("R99 request=%d"),C.PauseAction99);
        return;
    }
    if(Key(EKeys::N)){EndStay96(false);return;}
    if(Key(EKeys::H)){C.Guide102=(C.Guide102+2)%3;return;}
    if(Key(EKeys::X)){
        C.Opening=ThamesCircuit96::EGift98(1+int(C.Opening)%ThamesCircuit96::LootCount99);return;
    }
    if(!Ride96.Active()&&Key(EKeys::Z)){
        Ride96.Style=static_cast<LondonRide::Mode>((int(Ride96.Style)+1)%3);
        Ride96.bAssist=Ride96.Style!=LondonRide::Mode::Manual;
        Ride96.Refresh(Ephemeral96());return;
    }
    if(!Ride96.Active()&&Key(EKeys::G)){Ride96.Format=(Ride96.Format+1)%(ThamesCircuit96::Tour98(Stay96.Choice).Sprint?2:3);return;}
    if(!Ride96.Active()&&Key(EKeys::T)&&Ride96.Style!=LondonRide::Mode::Manual){
        Ride96.bAssist=!Ride96.bAssist;Ride96.Refresh(Ephemeral96());return;
    }
    if(Key(EKeys::E)||Key(EKeys::Enter)||Key(EKeys::SpaceBar))
    {
        const int Selected=Stay96.Choice;
        EndStay96(true);
        StartCircuit96(Selected);return;
    }
    const int Step=int(Key(EKeys::D)||Key(EKeys::Down)||Key(EKeys::Right)||Key(EKeys::MouseScrollDown))-
                   int(Key(EKeys::A)||Key(EKeys::Up)||Key(EKeys::Left)||Key(EKeys::MouseScrollUp));
    if(Step)
    {
        const int Count=ThamesCircuit96::RaceCount98();
        Stay96.Choice=(Stay96.Choice+Step+Count)%Count;
        if(ThamesCircuit96::Tour98(Stay96.Choice).Sprint&&Ride96.Format>1)Ride96.Format=1;
    }
}
void AThamesWalker::StartCircuit96(int32 Track)
{
    using namespace ThamesCircuit96;
    if(Ride96.Active())StopCircuit96(false);
    if(!Ride96.Choose(Life,Track)){Notify(TEXT("本地图未装入这条赛道"));return;}
    const FVector Origin=Ride96.At(Life,0.);
    const double Yaw=(Ride96.At(Life,281.)-Origin).Rotation().Yaw;
    HomeTransfer96({Origin,Yaw},TEXT("正在准备起点"),-6.);
    Watching96=INDEX_NONE;
    Ride96.Selected=Track;
    Ride96.LoadTape(Ephemeral96());
    for(int i=0;i<4;++i){
        auto& A=Ride96.Pack[i];
        A.Progress=(i<2?265.+i*109.:-273.-(i-2)*156.);A.Lane=(i%2?1.:-1.)*98.;A.Pace=A.Ended=A.CacheSpeed=0.;A.LastCheck=-1;
        A.Man.Bike.Reset();A.Surge=0.;A.Air99=-1.;A.Cut=false;A.Ways=0;
        if(Track>=3){A.Lane*=.71;A.Progress*=.83;}
    }
    THAMES_EVENT96(Display,TEXT("R1 mode=%d format=%d laps=%d ghost=%d"),int(Ride96.Style),Ride96.Format,Ride96.Laps,Ride96.Playback.Num());
    Ride96.Phase=EPhase::Arrive;
    Ride96.Staging=Origin;
    Life.ClosedRoad96=Track>=3?3:Track==1?1:2;
    Ride96.SetMarks98(Life);
    Ride96.Fx.Pocket=Ride96.Opening;
    if(Ride96.Meta().Roof>0.)WarmRooftops();
    bLegends=true;
    THAMES_EVENT96(Display,TEXT("THAMES_RIDE96 start=%d %.2fm assist=%d"),Track+1,Ride96.Length*.01,Ride96.bAssist);
}
void AThamesWalker::StopCircuit96(bool Note)
{
    using namespace ThamesCircuit96;
    if(!Ride96.Active())return;
    THAMES_EVENT96(Display,TEXT("THAMES_RIDE96 release=%d gates=%d/%d %.2fm restore=%d"),Ride96.Course+1,Ride96.Passed,Ride96.Count,Ride96.Arc*.01,Life.ClosedRoad96);
    RemoveRaceKit98();
    Ride96.ClearPack();
    Ride96.Phase=EPhase::Free;
    Ride96.PauseSpeed99=FVector::ZeroVector;Ride96.PauseAction99=0;
    Ride96.Fx=FExtras98{};
    Ride96.Shelter=0.;Ride96.Cue102={};
    if(!Ride96.Eligible)Ride96.Refresh(Ephemeral96());
    Life.ClosedRoad96=0;
    if(Note)Notify(Cycling()?TEXT("已回到自由骑行    ·    N  选择赛道"):TEXT("已退出比赛    ·    N  选择赛道"),2.f);
}
void AThamesWalker::StepCircuit96(double Dt)
{
    using namespace ThamesCircuit96;
    auto& C=Ride96;
    if(Stay96.Open()||bHelp||bAtlas||LensDial>=0||UI.bTitle)return;
    if(C.Phase==EPhase::Arrive)
    {
        if(FVector::Dist2D(C.Staging,Feet)>200.||bFlying){StopCircuit96(false);Notify(TEXT("起点没有就绪，已退出计时"));return;}
        C.ReadyFor+=Dt;
        if(!Life.Rig.Bike.Ready()||!Life.TravellerReady()||RestWeight>.001f)
        {
            if(C.ReadyFor>8.){StopCircuit96(false);Notify(TEXT("单车尚未就绪，请稍后再试"));}
            return;
        }
        ToggleCycle();
        if(!Cycling()){StopCircuit96(false);return;}
        Life.Rig.Bike.Drive.reserve=C.SavedEnergy;
        C.Phase=EPhase::Line;
        CreateRaceKit98();
        RoadGuide102(0.);
        RidePackStep(0.);
        HintTime=IntroTime=0;
        THAMES_EVENT96(Display,TEXT("THAMES_RIDE96 ready=%d at %s yaw=%.2f"),C.Course+1,*Feet.ToString(),Look.Yaw);
        return;
    }
    if(!Cycling()||bFlying||RidingMetro()||bTour||Riding()||bCamera)
    {StopCircuit96(false);return;}
    if(C.Phase==EPhase::Finish)
    {
        C.Feedback-=Dt;
        if(C.Feedback<=0.)StopCircuit96(false);
        return;
    }
    const auto& Bike=Life.Rig.Bike;
    RoadGuide102(Dt);
    PickupMeshes99();
    SpawnTrail102(Dt);
    if(C.Phase==EPhase::Line)
    {
        if(!Bike.bPedal||Bike.Speed<2.){
            // Outfit loads are asynchronous. Finish mounting each waiting
            // rider here, before the first metre, with the race clock held.
            if(C.Format)RidePackStep(0.);
            return;
        }
        if(!C.Format&&C.Time==0.)C.Tape.Add(FVector4(Feet,0.));
        C.Phase=EPhase::Run;
    }
    if(C.Phase!=EPhase::Run)return;
    C.GateTimer=FMath::Max(0.,C.GateTimer-Dt);
    CheckFork98();
    const double Before=C.Arc;
    C.Locate(Life,Feet);
    C.Time+=Dt;
    C.Distance+=FMath::Max(0.,C.Miles98(C.Arc,C.Fx.WantCut,C.Fx.Ways)-C.Miles98(Before,C.Fx.WantCut,C.Fx.Ways));
    if(TrackKit98(Before,Dt))return;
    C.Peak=FMath::Max(C.Peak,Bike.Speed);
    RidePackStep(Dt);
    C.High=FMath::Max(C.High,C.Arc);
    const double Target=C.Gate(C.Passed+1);
    const FVector Gate=C.At(Life,Target);
    const double Away=FVector::DistSquared2D(Gate,Feet);
    if(C.Error>3400.||Away>FMath::Square(FMath::Max(19800.,C.Length/C.Count+3600.)))
    {RaceRejoin98(false);return;}
    if(C.Arc>=Target-4.&&C.Arc>Before&&Away<=FMath::Square(549.)&&FMath::Abs(Feet.Z-Gate.Z)<(C.Fx.TookOff&&C.Fx.WantCut&&C.Meta().InFork(Target)?362.:265.))
    {
        const int I=C.Passed++;
        const double Clock=C.Time-FMath::Clamp((C.Arc-Target)/FMath::Max(.01,C.Arc-Before),0.,1.)*Dt;
        C.Current[I]=Clock;
        C.GateTimer=1.35;
        C.DeltaPB=C.Best[C.Course]>0.?Clock-C.Splits[C.Course][I]:0.;
        THAMES_EVENT96(Display,TEXT("THAMES_RIDE96 pass %d/%d time=%.3f lateral=%.1f cm blocked=%d"),C.Passed,C.Count,Clock,C.Error,Blocked);
        if(C.Passed==C.Count)
        {
            if(C.Lap+1<C.Laps){
                ++C.Lap; C.Passed=0; C.Arc-=C.Length;C.High=C.Arc;C.Fx.Lap();
                THAMES_EVENT96(Display,TEXT("R1 lap=%d elapsed=%.3f place=%d"),C.Lap+1,Clock,C.Place);
                return;
            }
            C.Time=Clock;
            if(!C.Format&&C.Eligible)C.Store(Ephemeral96());
            THAMES_EVENT96(Display,TEXT("R1 result laps=%d place=%d peak=%.2f energy=%.3f"),C.Laps,C.Place,C.Peak*.036,Bike.Drive.reserve);
            THAMES_EVENT96(Display,TEXT("RIBBON98 result course=%d meters=%.2f boosts=%d pickups=%d used=%d jumps=%d roofs=%d competitive=%d"),C.Course+1,C.Distance*.01,C.Fx.Strips,C.Fx.Gifts,C.Fx.Spent,C.Fx.Hops,C.Fx.Roofs,C.Eligible);
            THAMES_EVENT96(Display,TEXT("R99 final course=%d ramps=%d tricks=%d routed=%u accepted=%u"),C.Course+1,C.Fx.Pads99,C.Fx.Tricks99,C.Fx.Ways,C.Fx.Completed);
            RemoveRaceKit98();
            C.ClearPack();
            C.Phase=EPhase::Finish;
            C.Feedback=7.5;
            THAMES_EVENT96(Display,TEXT("THAMES_RIDE96 complete=%d time=%.4f pb=%.4f"),C.Course+1,C.Time,C.Best[C.Course]);
        }
    }
}
double AThamesWalker::Guide96(double Manual)
{
    auto& C=Ride96;
    C.Cap=2850.;
    const bool Cut=C.Fx.WantCut;
    auto Probe=[&](double Move){return C.At(Life,C.Ahead98(C.Arc,Move,Cut,C.Fx.Ways));};
    if(!C.bAssist||FMath::Abs(Manual)>.01||bInAir){C.Fx.Bend=0.;return Manual;}
    const auto& Bike=Life.Rig.Bike;
    const double Pace=Bike.Speed;
    // Probe the curvature ahead. Only braking and steer inputs are influenced,
    // never wheel positions, floor queries or the player's charge from pedalling.
    const double Wet=FMath::Clamp((double(Life.PooledWater)-.35)/.65,0.,1.);
    const double Predict=FMath::Clamp(Pace*Pace/(2.*760.)+655.,1270.,6040.);
    const bool Magnet=C.Fx.Grip>0.;
    const double Decel=Wet>0.?788.:883.;
    // Keep the touchdown inside the measured straight. A nearby bypass
    // does not brake the rider if the takeoff belongs to another lane.
    if(C.Course==3||C.Course==5||C.Course==7){
        const auto Branches=ThamesCircuit96::Inside99(C.Course);
        for(const auto& M:C.Fx.Marks){
            if(M.Spent||M.Kind!=ThamesCircuit96::EGift98::Ramp||M.Arc<C.Arc-320.||M.Arc>C.Arc+4400.)continue;
            if(M.Track99(C.Meta(),Cut,C.Fx.Ways,Branches))
                C.Cap=FMath::Min(C.Cap,FMath::Sqrt(1260.*1260.+2.*Decel*FMath::Max(0.,M.Arc-C.Arc-192.)));
        }
    }
    if(Cut&&C.Meta().Split()&&!C.Fx.TookOff&&!C.Fx.HasFailed){
        const auto& R=C.Meta();
        const double LeadDistance99=(C.Arc<R.Fork?R.Fork-C.Arc+R.Toe:R.Toe-R.Offset(C.Arc));
        if(LeadDistance99<5800.&&LeadDistance99>=-130.)
            C.Cap=FMath::Min(C.Cap,FMath::Sqrt(930.*930.+2.*Decel*FMath::Max(0.,LeadDistance99-195.)));
    }
    C.Fx.Bend=0.;
    for(int J=0;J<=FMath::CeilToInt(Predict/139.);++J)
    {
        const double Along=J*139.;
        if(C.Meta().Sprint&&C.Ahead98(C.Arc,Along,Cut,C.Fx.Ways)>C.Length)break;
        const FVector A=Probe(Along);
        const FVector T=(A-Probe(Along-185.)).GetSafeNormal2D();
        const FVector U=(Probe(Along+185.)-A).GetSafeNormal2D();
        const double Angle=FMath::Acos(FMath::Clamp(T|U,-1.,1.));
        if(Angle>.020)
        {
            const double Grip=Bike.Drive.Corner99()*(Magnet?1.39:1.)*(1.-(Magnet?.025:.22)*Wet);
            double Safe=FMath::Clamp(FMath::Sqrt(185.*802.*Grip/Angle),211.,2850.);
            if(Angle>.095)Safe=FMath::Min(Safe,FMath::Clamp(153.*Grip/Angle,211.,2850.));
            if(Angle>.17)Safe=FMath::Min(Safe,FMath::Sqrt(185.*690.*Grip/Angle));
            C.Cap=FMath::Min(C.Cap,FMath::Sqrt(Safe*Safe+2.*Decel*FMath::Max(0.,Along-140.)));
            if(Angle>.094&&Along<1370.)C.Fx.Bend=FMath::Max(C.Fx.Bend,Angle);
        }
    }
    // Once a gate is behind us, steering farther down the course makes a
    // manual return harder. Keep braking assistance and give the bars back.
    if(C.Arc>C.Gate(C.Passed+1)+198.){C.Cap=217.;return Manual;}
    if(C.Error>196.)C.Cap=FMath::Min(C.Cap,480.);
    if(C.Fx.WantCut&&C.Meta().Roof>0.&&C.Fx.Touched)
    {
        const auto& M=C.Meta();
        const double Around=M.Offset(C.Arc)-M.Edge;
        if(Around>-1150.&&Around<400.)C.Cap=FMath::Min(C.Cap,M.Pier>0.?887.:675.);
    }
    const double Range=FMath::Clamp(153.+.307*Pace,164.,736.);
    const FVector Nose=FRotator(0.,Bike.Heading,0.).Vector();
    const FVector Offset=Probe(Range)-Feet;
    const double Off=(Nose^Offset).Z;
    const double Limit=FMath::Lerp(30.,5.5,FMath::Clamp(Pace/1160.,0.,1.));
    double Steer=FMath::RadiansToDegrees(FMath::Atan2(210.*Off,FMath::Max(1.,Offset.SizeSquared2D())));
    if((Offset|Nose)<0.)Steer=Off>=0.?Limit:-Limit;
    return FMath::Clamp(Steer/Limit,-1.,1.);
}
double AThamesWalker::SafetyPace96(double V,double Old,double Dt) const
{
    if(!Ride96.bAssist||V<=Ride96.Cap)return V;
    const double Wet=FMath::Clamp((double(Life.PooledWater)-.35)/.65,0.,1.);
    return FMath::Max(Ride96.Cap,FMath::Min(V,Old-(1260.-255.*Wet)*Dt));
}
