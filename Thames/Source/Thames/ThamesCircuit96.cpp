#include "ThamesCircuit96.h"
#include "ThamesEvents96.h"
#include "ThamesWalker.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "ThamesSound.h"
#include "Misc/ConfigCacheIni.h"

namespace ThamesCircuit96
{
    static const TCHAR* const Section=TEXT("Thames.Rider96");
    FString FCircuit::RecordKey(int Track)const{
        const auto Base=FString::Printf(TEXT("%s_%d_%d_%d_%d"),bKit107?TEXT("Regent107B"):TEXT("Regent107A"),Track,int(Style),int(bAssist),Chassis99);
        const FString ClassKey=Ratio102==1?Base:Base+FString::Printf(TEXT("_D%d"),Ratio102);
        return (!Items107()||Opening==EGift98::Gust)?ClassKey:ClassKey+FString::Printf(TEXT("_K%d"),int(Opening));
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
        const double Started106=FPlatformTime::Seconds();
        SaveTape(Test);
        FString Value;
        Value.Reserve(Count*15);
        for(int32 I=0;I<Count;++I)
        {
            Splits[Course][I]=Current[I];
            if(I)Value+=TEXT(",");
            Value+=FString::Printf(TEXT("%.4f"),Current[I]);
        }
        if(!Test)
        {
            const double Index106=FPlatformTime::Seconds();
            GConfig->SetString(Section,*RecordKey(Course),*Value,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
            const double Completed106=FPlatformTime::Seconds();
            THAMES_EVENT96(Display,TEXT("R106 PB course=%d enqueueMs=%.3f configMs=%.3f"),Course+1,
                1000.*(Index106-Started106),1000.*(Completed106-Index106));
        }
    }
    bool FCircuit::Choose(const FThamesLife& Life,int32 Track)
    {
        if(Track<0||Track>=RaceCount98())return false;
        Course=Track;Count=Meta().Count;
        if(Count<=0||Count>MaxGates98)return false;
        Run=INDEX_NONE;Start=0.;Length=Meta().Road.Length;
        if(Meta().Road.Last<3||Length<1000.)return false;
        Pitch=Length/Meta().Road.Last;
        if(Meta().Sprint&&Format>1)Format=1;
        Arc=High=Time=Feedback=Error=ReadyFor=GateTimer=DeltaPB=0.;
        Presentation106=Wait106=Pulse106=Edge106=WallCooldown106=0.;Cue106=LastSpan106=-1;EdgeHits106=0;
        Cap=2850.;Kick107=0.;Passed=0;bNewBest=false;Eligible=true;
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
    Stay96.Bike106=Ride96.Chassis99;
    THAMES_EVENT96(Display,TEXT("R106 sheet=1 track=%d bike=%d"),Stay96.Choice+1,Stay96.Bike106);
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
    // The track index remains live until the final confirmation. No transfer or
    // preference write happens while browsing or stepping back through the grid.
    using namespace ThamesCircuit96;
    auto& St=Stay96;
    auto& G=Garage102;
    auto StepPage=[&](int To){
        const bool WasBike=St.BikeSheet106();
        if(WasBike)G.Release();
        St.Back106=To<St.Sheet106;St.Sheet106=To;St.Time=0.f;
        if(Ambience)Ambience->ChangeSheet106(St.Back106);
        UI.Begin();UI.Deferred=0;
        if(St.BikeSheet106()){
            G.Release();
            for(int I=0;I<ThamesCycles102::Count;++I)G.Slots[I].Read(Options.Tune102[I]);
            for(int I=0;I<6;++I)G.Exhibit.Assets[I]=Life.Rig.Bike.Assets[I];
            G.Row=0;G.bClean=G.bDrag=false;G.ResetView();
            G.Angle=UI.bReduced100?10.:31.;G.Aim=10.;
            G.Base=FVector(Feet.X,Feet.Y,-5590.);
            G.Exhibit.Drive.model99=St.Bike106;
            G.Exhibit.Active=true;G.Exhibit.CrankAngle=1.05;
            G.Stage(this);
            C.Chassis99=St.Bike106;C.Ratio102=G.Slots[St.Bike106].Ratio;
            C.Refresh(Ephemeral96());
        }
        if((WasBike||St.BikeSheet106())&&PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        THAMES_EVENT96(Display,TEXT("R106 sheet=%d track=%d format=%d style=%d assist=%d guide=%d gift=%d bike=%d back=%d"),
            St.Sheet106+1,St.Choice+1,C.Format,int(C.Style),int(C.bAssist),C.Guide102,int(C.Opening),St.Bike106,int(St.Back106));
    };
    if(Key(EKeys::Escape)||Key(EKeys::BackSpace)||Key(EKeys::N)){
        if(St.Sheet106&&!Key(EKeys::N))StepPage(St.Sheet106-1);
        else {
            THAMES_EVENT96(Display,TEXT("R106 browse exit selected=%d equipped=%d"),St.Bike106,Options.Bike99);
            EndStay96(false);
        }
        return;
    }
    if(Key(EKeys::E)||Key(EKeys::Enter)||Key(EKeys::SpaceBar)){
        if(St.Sheet106<3){StepPage(St.Sheet106+1);return;}
        const int Selected=St.Choice;
        C.Chassis99=St.Bike106;C.Ratio102=G.Slots[C.Chassis99].Ratio;
        C.Refresh(Ephemeral96());
        if(Options.Bike99!=C.Chassis99){Options.Bike99=C.Chassis99;Options.Write();}
        EndStay96(true);
        StartCircuit96(Selected);return;
    }
    const int Across=int(Key(EKeys::D)||Key(EKeys::Right))-int(Key(EKeys::A)||Key(EKeys::Left));
    const int Down=int(Key(EKeys::S)||Key(EKeys::Down)||Key(EKeys::Tab)||Key(EKeys::MouseScrollDown))-
                   int(Key(EKeys::W)||Key(EKeys::Up)||Key(EKeys::MouseScrollUp));
    const int Step=Across?Across:Down;
    if(St.Sheet106==0){
        const int Count=RaceCount98();
        St.Choice=(St.Choice+Step+Count)%Count;
        if(Tour98(St.Choice).Sprint&&C.Format>1)C.Format=1;
    }else if(St.Sheet106==1){
        const int Count=Tour98(St.Choice).Sprint?2:3;
        C.Format=(C.Format+Count+(Key(EKeys::G)?1:Step))%Count;
    }else if(St.Sheet106==2){
        const int Rows107=C.bKit107?5:4;
        St.Row106=FMath::Min(St.Row106,Rows107-1);
        if(Down)St.Row106=(St.Row106+Down+Rows107)%Rows107;
        if(Key(EKeys::Z))St.Row106=0;
        else if(Key(EKeys::T))St.Row106=1;
        else if(Key(EKeys::H))St.Row106=2;
        else if(Key(EKeys::Y))St.Row106=3;
        else if(Key(EKeys::X)){
            if(!C.Items107())return;
            St.Row106=Rows107-1;
        }
        const int Change=Across?Across:(Key(EKeys::Z)||Key(EKeys::T)||Key(EKeys::H)||Key(EKeys::X)||(Key(EKeys::Y))?1:0);
        if(Change){
            if(St.Row106==0){
                C.Style=LondonRide::Mode((int(C.Style)+3+Change)%3);
                C.bAssist=C.Style!=LondonRide::Mode::Manual;
            }else if(St.Row106==1){
                if(C.Style!=LondonRide::Mode::Manual)C.bAssist=!C.bAssist;
            }else if(St.Row106==2)C.Guide102=(C.Guide102+3-Change)%3;
            else if(St.Row106==3)C.bKit107=!C.bKit107;
            else if(C.Items107())C.Opening=EGift98(1+(int(C.Opening)-1+Change+LootCount99)%LootCount99);
        }
    }else if(Step){
        St.Bike106=(St.Bike106+Step+ThamesCycles102::Count)%ThamesCycles102::Count;
        C.Chassis99=St.Bike106;C.Ratio102=G.Slots[St.Bike106].Ratio;
        C.Refresh(Ephemeral96());
        G.bDrag=false;
    }
}
void AThamesWalker::StartCircuit96(int32 Track)
{
    using namespace ThamesCircuit96;
    if(Ride96.Active())StopCircuit96(false);
    if(!Ride96.Choose(Life,Track)){Notify(TEXT("本地图未装入这条赛道"));return;}
    const FVector Origin=Ride96.At(Life,0.);
    const double Yaw=(Ride96.At(Life,281.)-Origin).Rotation().Yaw;
    RaceContacts107(uint8(1u<<Track));
    HomeTransfer96({Origin,Yaw},TEXT("正在准备起点"),-6.);
    Watching96=INDEX_NONE;
    Ride96.Selected=Track;
    Ride96.LoadTape(Ephemeral96());
    for(int i=0;i<4;++i){
        auto& A=Ride96.Pack[i];
        A.Pace=A.Ended=A.CacheSpeed=A.Owed104=0.;A.LastCheck=-1;
        A.Man.Bike.Reset();A.Surge=0.;A.Air99=-1.;A.Cut=false;A.Ways=0;
        A.Lane=(i%2?1.:-1.)*136.;A.Progress=(i<2?296.:-303.)+((i%2)?.5:-.5)*103.;
    }
    THAMES_EVENT96(Display,TEXT("R1 mode=%d format=%d laps=%d ghost=%d"),int(Ride96.Style),Ride96.Format,Ride96.Laps,Ride96.Playback.Num());
    Ride96.Track107=Ride96.Order107.Shuffle(Ride96.Heard107);
    Ride96.bMusic107=true;
    const auto& Shuffle107=Ride96.Order107.Tracks;
    THAMES_EVENT96(Display,TEXT("R107 queue=%d%d%d%d%d%d%d%d"),Shuffle107[0]+1,Shuffle107[1]+1,
      Shuffle107[2]+1,Shuffle107[3]+1,Shuffle107[4]+1,Shuffle107[5]+1,Shuffle107[6]+1,Shuffle107[7]+1);
    ++Ride96.RadioRev107;
    Ride96.Heard107=-1;Ride96.Caption107=0.;
    Ride96.Phase=EPhase::Arrive;
    Ride96.Staging=Origin;
    Life.ClosedRoad96=3;
    Ride96.SetMarks98(Life);
    Ride96.Fx.Pocket=Ride96.Items107()?Ride96.Opening:ThamesCircuit96::EGift98::Strip;
    THAMES_EVENT96(Display,TEXT("R107 start items=%d marks=%d pocket=%d"),int(Ride96.bKit107),Ride96.Fx.Marks.Num(),int(Ride96.Fx.Pocket));
    if(Ride96.Meta().Roof>0.)WarmRooftops();
    bLegends=true;
    THAMES_EVENT96(Display,TEXT("THAMES_RIDE96 start=%d %.2fm assist=%d"),Track+1,Ride96.Length*.01,Ride96.bAssist);
}
void AThamesWalker::StopCircuit96(bool Note)
{
    using namespace ThamesCircuit96;
    if(!Ride96.Active())return;
    THAMES_EVENT96(Display,TEXT("THAMES_RIDE96 release=%d gates=%d/%d %.2fm restore=%d"),Ride96.Course+1,Ride96.Passed,Ride96.Count,Ride96.Arc*.01,Life.ClosedRoad96);
    const auto* Exit106=Note&&Ride96.InMotion()?Deck106(Ride96.Course,Ride96.Arc,0):nullptr;
    RemoveRaceKit98();
    Ride96.ClearPack();
    Ride96.Phase=EPhase::Free;
    Ride96.PauseSpeed99=FVector::ZeroVector;Ride96.PauseAction99=0;
    Ride96.Fx=FExtras98{};
    Ride96.Shelter=0.;Ride96.Cue102={};
    if(!Ride96.Eligible)Ride96.Refresh(Ephemeral96());
    Life.ClosedRoad96=0;
    RaceContacts107(0);
    if(Exit106){
        const double D=Ride96.Arc-Exit106->From<Exit106->To-Ride96.Arc?Exit106->From-1460.:Exit106->To+1460.;
        const FVector Return=Ride96.Meta().Road.Sample(D);
        const double Bearing=(Ride96.Meta().Road.Sample(D+86.)-Return).Rotation().Yaw;
        HomeTransfer96({Return,Bearing},TEXT("已退出高架    /    回到引道路面"),-7.);
        Ride96.ReturnBike106=true;
        return;
    }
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
        THAMES_EVENT96(Display,TEXT("R106 grid track=%d format=%d rider=%d ratio=%d pack=%d,%d,%d,%d gearing=%d,%d,%d,%d opening=%d style=%d assist=%d guide=%d"),
            C.Course+1,C.Format,Life.Rig.Bike.Drive.model99,Life.Rig.Bike.Drive.Ratio102,
            C.Pack[0].Man.Bike.Drive.model99,C.Pack[1].Man.Bike.Drive.model99,C.Pack[2].Man.Bike.Drive.model99,C.Pack[3].Man.Bike.Drive.model99,
            C.Pack[0].Man.Bike.Drive.Ratio102,C.Pack[1].Man.Bike.Drive.Ratio102,C.Pack[2].Man.Bike.Drive.Ratio102,C.Pack[3].Man.Bike.Drive.Ratio102,
            int(C.Fx.Pocket),int(C.Style),int(C.bAssist),C.Guide102);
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
        if(C.Format)RidePackStep(0.);
        if(C.Time>0.){
            // A checkpoint recovery already paid its time penalty. No new grid.
            C.Presentation106=FCircuit::Go106;C.Phase=EPhase::Run;
        }else Countdown106(Dt);
        return;
    }
    if(C.Phase!=EPhase::Run)return;
    C.Caption107=FMath::Max(0.,C.Caption107-Dt);
    C.WallCooldown106=FMath::Max(0.,C.WallCooldown106-Dt);
    C.Pulse106=FMath::Max(0.,C.Pulse106-Dt);
    C.GateTimer=FMath::Max(0.,C.GateTimer-Dt);
    CheckFork98();
    const double Before=C.Arc;
    C.Locate(Life,Feet);
    const auto* Elevated106=Deck106(C.Course,C.Arc,0);
    const int Span106=Elevated106?int(Elevated106-Decks106(C.Course).GetData()):-1;
    if(C.LastSpan106!=Span106){
        C.LastSpan106=Span106;
        if(Span106>=0)++C.Fx.Roofs;
        THAMES_EVENT96(Display,TEXT("R106 link route=%d deck=%d meters=%.2f z=%.2f"),C.Course+1,Span106,C.Arc*.01,Feet.Z*.01);
    }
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
    // A jump can clear the timing plane on an exposed downhill. Keep the
    // directional crossing and adjacent arc strict even when the deck falls
    // faster than the bike. A rider on a different layer cannot trigger it.
    const bool Street107=!Deck106(C.Course,Target,C.Fx.Ways);
    const bool Jumped106=bInAir&&Before<=Target&&C.Arc>=Target-4.&&AirAge<6.5&&
        Feet.Z>=Gate.Z-68.&&C.Error<(Street107?1170.:442.)&&C.Arc-Target<396.;
    if(C.Arc>=Target-4.&&C.Arc>Before&&Away<=FMath::Square(Street107?1350.:549.)&&
       (Jumped106||FMath::Abs(Feet.Z-Gate.Z)<(C.Fx.TookOff&&C.Fx.WantCut&&C.Meta().InFork(Target)?362.:265.)))
    {
        const int I=C.Passed++;
        const double Clock=C.Time-FMath::Clamp((C.Arc-Target)/FMath::Max(.01,C.Arc-Before),0.,1.)*Dt;
        C.Current[I]=Clock;
        if(C.Format&&ThamesEvents96::Active()&&(I%5==0||C.Passed==C.Count)){
            const double Ours106=C.Lap*C.Length+Target;
            for(int J=0;J<4;++J){
                const auto& Paced=C.Pack[J];
                THAMES_EVENT96(Display,TEXT("R106 gap course=%d lap=%d gate=%d t=%.3f id=%d delta=%.2f kph=%.1f reserve=%.3f model=%d line=%u"),
                    C.Course+1,C.Lap+1,C.Passed,Clock,J,(Paced.Progress-Ours106)*.01,Paced.Pace*.036,Paced.Man.Bike.Drive.reserve,Paced.Man.Bike.Drive.model99,Paced.Ways);
            }
        }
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
            // The scoreboard has its own short roll-out. Probe the actual bike envelope once
            // after the clock has stopped. Keep 2.4 m clear for the front wheel and residual steer.
            const FVector Heading106=FRotator(0.,Bike.Heading,0.).Vector();
            constexpr double LookAhead106=1900.;
            double Clear106=1.;
            const int32 Type106=LaneContact104(Feet,Heading106,Heading106*LookAhead106,Bike.Grade,false,Clear106);
            const double Room106=FMath::Clamp(LookAhead106*Clear106-240.,145.,1340.);
            Life.Rig.Bike.RunoutBrake106=FMath::Max(1100.,FMath::Square(Bike.Speed)/(2.*Room106));
            THAMES_EVENT96(Display,TEXT("R106 runout course=%d t=%.4f speed=%.2f type=%d clear=%.2f target=%.2f brake=%.2f"),
                C.Course+1,double(CueAge),Bike.Speed,Type106,LookAhead106*Clear106,Room106,Bike.RunoutBrake106);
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
    if(!C.Fx.Marks.IsEmpty()){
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
