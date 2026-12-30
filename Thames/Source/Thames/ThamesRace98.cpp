#include "ThamesWalker.h"
#include "ThamesEvents96.h"
#include "GameFramework/PlayerController.h"

void AThamesWalker::ForkKey98()
{
    auto& C=Ride96;
    if(!C.InMotion())return;
    const auto& R=C.Meta();
    const auto* Next99=C.NextInside99();
    if(Next99&&(!R.Split()||C.Arc>R.Fork+125.||Next99->Start<R.Fork)){
        C.Fx.Ways^=Next99->Bit;
        const bool Active99=(C.Fx.Ways&Next99->Bit)!=0;
        const FString Path99=Next99->Saved()>80.?FString::Printf(TEXT("%s    /    近道缩短 %.1f 米"),Next99->Name,Next99->Saved()*.01):
            FString::Printf(TEXT("%s    /    奖励支路"),Next99->Name);
        Notify(Active99?Path99:FString(TEXT("沿主路    /    经过补给点")),1.8f);
        THAMES_EVENT96(Display,TEXT("R99 select=%u route=%d bit=%u at=%.1f"),C.Fx.Ways,C.Course+1,Next99->Bit,C.Arc*.01);
        return;
    }
    if(!R.Split()||C.Arc>R.Fork+125.||C.Fx.OnDeck||C.Fx.TookOff)
    {
        Notify(C.Lap+1<C.Laps?TEXT("已进弯    ·    下一圈可提前选线"):TEXT("已过岔口    ·    跟随前方路标"),1.6f);return;
    }
    C.Fx.WantCut=!C.Fx.WantCut;
    Notify(C.Fx.WantCut?TEXT("跳台支路    /    对正坡道，保持踩踏"):TEXT("主路    /    沿街过弯"),1.9f);
    THAMES_EVENT96(Display,TEXT("RIBBON98 fork=%d race=%d at=%.1f"),C.Fx.WantCut,C.Course+1,C.Arc*.01);
}

void AThamesWalker::GiftKey98()
{
    using ThamesCircuit96::EGift98;
    if(!Ride96.InMotion())return;
    auto& F=Ride96.Fx;
    switch(F.Pocket)
    {
    case EGift98::Gust:
        if(bInAir||F.OnDeck||F.Nitro>0.){Notify(TEXT("落地或冲刺结束后再用"),1.f);return;}
        F.Nitro=2.85;
        Notify(TEXT("超级冲刺    /    S 可提前制动"),1.35f);break;
    case EGift98::Wing:
        {
            const auto& R=Ride96.Meta();
            auto& B=Life.Rig.Bike;
            if(Ride96.Phase!=ThamesCircuit96::EPhase::Run||B.Speed<670.){
                Notify(TEXT("飞翼    /    先加速至 25 km/h"),1.4f);return;
            }
            if(bInAir||bRoofWalk||F.OnDeck||F.OnPier||
                (R.Split()&&F.WantCut&&Ride96.Arc>=R.Fork-5200.&&Ride96.Arc<R.Merge+310.)){
                Notify(TEXT("回到开阔的地面后再起飞"),1.2f);return;
            }
            // Check the current canopy. Full head, wall and sole sweeps remain enabled in flight.
            FHitResult Ceiling;
            const FVector Crown=Feet+FVector(0,0,174.);
            if(Ray(Crown,Crown+FVector(0,0,262.),Ceiling)){
                Notify(TEXT("上方遮挡    /    保留飞翼"),1.35f);return;
            }
            RequestHop();
            if(!bInAir){Notify(TEXT("请在平坦路面起飞"),1.25f);return;}
            F.Soaring=true;Lift=456.;F.LaunchSpan=Ride96.Arc;
            B.Speed=FMath::Clamp(B.Speed+444.,1360.,2240.);
            Speed=FRotator(0.,B.Heading,0.).Vector()*B.Speed;
            THAMES_EVENT96(Display,TEXT("R99 glide_start route=%d s=%.2f speed=%.1f"),Ride96.Course+1,Ride96.Arc*.01,B.Speed*.036);
            Notify(TEXT("河风飞翼    /    A D 转向    S 收翼"),1.5f);break;
        }
    case EGift98::Grip:
        F.Grip=7.5;
        Life.Rig.Bike.Drive.reserve=FMath::Min(1.,Life.Rig.Bike.Drive.reserve+.32);
        Life.Rig.Bike.Drive.spent=false;
        Notify(TEXT("磁力压弯    /    弯中抓地增强，补充体力"),1.5f);break;
    case EGift98::Cell:
        F.Infinite99=10.;Life.Rig.Bike.Drive.spent=false;Life.Rig.Bike.Drive.reserve=1.;
        Notify(TEXT("蓄电池充满    /    10 秒无限体力"),1.3f);break;
    case EGift98::Pull:
        F.Magnet99=12.;Notify(TEXT("引力线圈    /    自动吸附，双格收纳"),1.6f);break;
    case EGift98::Echo:
        if(bInAir||F.OnDeck||F.Nitro>0.||F.Echo99>0.){Notify(TEXT("落地或推进结束后再用"),1.1f);return;}
        F.Nitro=1.45;F.Echo99=2.12;
        Notify(TEXT("双响    /    2 秒后第二段推进"),1.65f);break;
    case EGift98::Wave:
        F.EMP99=4.4;F.Push=FMath::Max(2.3,F.Push);
        Notify(Ride96.Format?TEXT("钟声脉冲    /    30 米内对手减速"):TEXT("钟声脉冲    /    借冲击波起速"),1.4f);break;
    case EGift98::Wake:
        F.Tunnel99=8.;Notify(TEXT("移动风洞    /    加速并减少风阻"),1.42f);break;
    case EGift98::Spring:
        if(Ride96.Phase!=ThamesCircuit96::EPhase::Run||Life.Rig.Bike.Speed<440.||bRoofWalk||bInAir||
            (F.WantCut&&Ride96.Arc>Ride96.Meta().Fork-3800.&&Ride96.Arc<Ride96.Meta().Merge)){
            Notify(TEXT("在开阔平地加速至 16 km/h"),1.4f);return;
        }
        {FHitResult RoofHit;
         if(Ray(Feet+FVector(0,0,158.),Feet+FVector(0,0,405.),RoofHit)){Notify(TEXT("上方有遮挡    /    保留弹射"),1.2f);return;}}
        RequestHop();if(!bInAir)return;
        Lift=614.;++F.Hops;Notify(TEXT("弹射    /    A D 修正落点    Z 侧摆    Ctrl 展翼"),1.3f);break;
    case EGift98::Guard:
        F.Shield99=12.;Notify(TEXT("回弹护盾    /    首次撞墙自动脱困"),1.4f);break;
    case EGift98::Combo:
        F.Combo99=10.;Notify(TEXT("极光连招    /    10 秒双倍特技和加速带"),1.4f);break;
    case EGift98::Cache:{
        const int Draw=(Ride96.Course*7+Ride96.Lap*3+F.Spent*5+Ride96.Passed)%11;
        F.Pocket=EGift98(1+Draw);F.Extra99=EGift98(1+(Draw+5)%11);
        ++F.Spent;F.Pulse=.98;
        F.Ignite102=EGift98::Cache;F.CueAt102=Ride96.Time;F.WindStart102=Feet;
        Notify(FString::Printf(TEXT("双生补给    /    %s  +  %s"),ThamesCircuit96::Gift98(F.Pocket),ThamesCircuit96::Gift98(F.Extra99)),2.f);
        THAMES_EVENT96(Display,TEXT("RIBBON98 item_used=12 time=%.2f pair=%d,%d"),Ride96.Time,int(F.Pocket),int(F.Extra99));
        return;
    }
    default:Notify(TEXT("骑过带图标的补给标记即可拾取"),1.34f);return;
    }
    THAMES_EVENT96(Display,TEXT("RIBBON98 item_used=%d time=%.2f"),int(F.Pocket),Ride96.Time);
    F.Ignite102=F.Pocket;F.CueAt102=Ride96.Time;F.WindStart102=Feet;
    F.Pocket=F.Extra99;F.Extra99=EGift98::Strip;++F.Spent;F.Pulse=.86;
}

void AThamesWalker::CheckFork98()
{
    auto& C=Ride96;auto& F=C.Fx;
    const auto& R=C.Meta();
    if(!bInAir&&(!C.bAssist||C.Error>95.)){
        for(const auto& J:ThamesCircuit96::Inside99(C.Course)){
            if(C.Arc<J.Start||C.Arc>J.Start+FMath::Min(2400.,(J.End-J.Start)*.47))continue;
            const double Arc0=C.Arc,Error0=C.Error;
            F.Ways^=J.Bit;
            C.Locate(Life,Feet);
            if(C.Error>175.||C.Error+60.>=Error0||C.Arc>C.Gate(C.Passed+1)+81.||C.Arc<C.Gate(C.Passed)-35.||FMath::Abs(C.Arc-Arc0)>460.){
                F.Ways^=J.Bit;C.Arc=Arc0;C.Error=Error0;
            }else{
                if(F.Ways&J.Bit)F.Entered|=J.Bit;
                THAMES_EVENT96(Display,TEXT("R99 physical route=%d bit=%u path=%u arc=%.1f"),C.Course+1,J.Bit,F.Ways,C.Arc*.01);
            }
            break;
        }
    }
    if(!R.Split()||F.TookOff||F.OnDeck||F.PassedCut||bInAir||F.HasFailed)return;
    // A manual turn into either lane wins over the navigator. Never attract
    // a neighbouring street, never teleport the bike and never award a gate.
    if(C.Arc<R.Fork-180.||C.Arc>R.ToArc(R.Toe)+350.)return;
    if(C.bAssist&&C.Error<69.)return;
    const double Old=C.Arc,Prior=C.Error;
    F.WantCut=!F.WantCut;
    C.Locate(Life,Feet);
    if(C.Error>204.||C.Error+48.>=Prior||C.Arc>C.Gate(C.Passed+1)+84.||C.Arc<C.Gate(C.Passed)-15.)
    {
        F.WantCut=!F.WantCut;C.Arc=Old;C.Error=Prior;
    }
    else THAMES_EVENT96(Display,TEXT("RIBBON98 manual_line=%d arc=%.2f"),F.WantCut,C.Arc*.01);
}

void AThamesWalker::RaceRejoin98(bool Missed)
{
    using namespace ThamesCircuit96;
    auto& C=Ride96;
    if(C.Phase!=EPhase::Run)return;
    const auto& R=C.Meta();
    if(R.Split()&&C.Fx.WantCut&&!C.Fx.PassedCut)
    {
        // A provisional split on the jump lane is not a safe respawn point.
        while(C.Passed>0&&C.Gate(C.Passed)>R.Fork-250.)--C.Passed;
    }
    const double Saved=C.Gate(C.Passed);
    const double Reserve=Life.Rig.Bike.Drive.reserve;
    const int OldLap=C.Lap;
    const double OldTime=C.Time;
    const FVector Stop=C.Lane98(Life,Saved,false,C.Fx.Ways);
    const double Yaw=(C.Lane98(Life,Saved+95.,false,C.Fx.Ways)-C.Lane98(Life,Saved-95.,false)).Rotation().Yaw;
    C.Eligible=false;
    // This is a same-race recovery. Preload normally ends a race when
    // travelling to another district. Keep the pack, ghost and current lap.
    const bool Merged99=C.Fx.PassedCut&&Saved>=R.Merge;
    C.Phase=EPhase::Free;
    HomeTransfer96({Stop,Yaw},Missed?TEXT("落点未稳    /    返回岔口前    +3 秒"):TEXT("检查点恢复    /    练习    +3 秒"),-6.);
    C.Fx.Rejoin();
    if(Merged99)C.Fx.WantCut=C.Fx.TookOff=C.Fx.Touched=C.Fx.PassedCut=true;
    C.Staging=Stop;C.SavedEnergy=Reserve;
    C.Lap=OldLap;C.Time=OldTime+3.;C.Phase=EPhase::Arrive;
    C.Arc=C.High=Saved;C.Error=C.GateTimer=C.ReadyFor=0.;C.Cap=2850.;
    Life.ClosedRoad96=C.Course>=3?3:C.Course==1?1:2;
    THAMES_EVENT96(Display,TEXT("THAMES_RIDE96 rejoin=%d gate=%d time=%.4f missed=%d"),C.Course+1,C.Passed,C.Time,Missed);
}

bool AThamesWalker::TrackKit98(double Before,double Dt)
{
    using namespace ThamesCircuit96;
    auto& C=Ride96;auto& F=C.Fx;
    const auto& R=C.Meta();
    const bool Again99=F.Echo99>0.;
    for(double* Timer:{&F.Infinite99,&F.Magnet99,&F.Echo99,&F.EMP99,&F.Tunnel99,&F.Shield99,&F.Combo99,&F.Pop99,&F.Rebound99,
                      &F.ExitWait,&F.ReleaseTime,&F.ExitTime,&F.Nitro,&F.Grip,&F.Push,&F.Pulse,&F.Tune})*Timer=FMath::Max(0.,*Timer-Dt);
    if(Again99&&F.Echo99<=0.&&!Life.Rig.Bike.bBrake){F.Nitro=1.76;F.Pulse=.98;F.EchoAt102=C.Time;
        THAMES_EVENT96(Display,TEXT("R99 second boost=%.2f"),F.Nitro);}
    for(const auto& J:Inside99(C.Course))if(F.Ways&J.Bit){
        if(Before<=J.Start+85.&&J.Has(C.Arc)&&!(F.Entered&J.Bit)){
            F.Entered|=J.Bit;
            THAMES_EVENT96(Display,TEXT("R99 inner_start route=%d bit=%u gap=%.1f"),C.Course+1,J.Bit,C.Error);
        }
        const double Mid99=(J.Start+J.End)*.5;
        if(Before<Mid99&&C.Arc>=Mid99&&C.Error<148.)F.Crossed99|=J.Bit;
        if((F.Entered&J.Bit)&&!(F.Completed&J.Bit)&&Before<J.End&&C.Arc>=J.End&&C.Error<260.){
            F.Completed|=J.Bit;
            THAMES_EVENT96(Display,TEXT("R99 inner_end route=%d bit=%u gap=%.1f saving=%.2f"),C.Course+1,J.Bit,C.Error,J.Saved()*.01);
            if(J.Saved()<=80.&&(F.Crossed99&J.Bit)&&!Life.Rig.Bike.bBrake){
                F.Push=FMath::Max(F.Push,2.65);F.Pulse=.73;
                auto& Drive99=Life.Rig.Bike.Drive;
                Drive99.reserve=FMath::Min(1.,Drive99.reserve+.070);
                Notify(FString::Printf(TEXT("%s    /    汇合加速  +7%% 体力"),J.Name),1.26f);
                THAMES_EVENT96(Display,TEXT("R99 branch_bonus route=%d bit=%u"),C.Course+1,J.Bit);
            }else Notify(FString::Printf(TEXT("%s    /    已汇合"),J.Name),.98f);
        }
    }
    const auto& Bike99=Life.Rig.Bike;
    // No reward for simply holding the sprint key through automatic braking.
    if(C.Arc>Before&&!bInAir&&F.ExitWait<=0.&&!F.OnDeck&&!F.OnPier){
        if(Bike99.bBrake&&Bike99.Speed>410.&&
            (F.Bend>.094||FMath::Abs(Bike99.Roll)>12.))F.ExitTime=2.1;
        F.DraftTime=FMath::Clamp(F.DraftTime+Dt*(C.Shelter>.14?1.:-1.65),0.,2.3);
        if(F.DraftTime>=1.35)F.ReleaseTime=1.5;
        const bool Slip=F.ReleaseTime>0.&&C.Shelter<.12&&Bike99.bBoost;
        const bool Apex=F.ExitTime>0.&&Bike99.bBoost&&F.Bend<.08&&FMath::Abs(Bike99.Roll)<13.;
        if((Slip||Apex)&&C.Error<172.){
            F.Push=FMath::Max(F.Push,Slip?1.66:1.28);
            F.DraftTime=F.ReleaseTime=F.ExitTime=0.;F.ExitWait=3.9;F.Pulse=.65;
            Notify(Slip?TEXT("出尾流    /    借势超车"):TEXT("出弯冲刺    /    抓住节奏"),1.1f);
            THAMES_EVENT96(Display,TEXT("R99 attack=%s t=%.2f"),Slip?TEXT("draft"):TEXT("exit"),C.Time);
        }
    }
    auto& Player99=Life.Rig.Bike;
    Player99.Rise99=0.;
    if(!bInAir){
        const auto Branches=Inside99(C.Course);
        for(auto& P:F.Marks){
            if(P.Spent||!P.Track99(R,F.WantCut,F.Ways,Branches))continue;
            const bool Strip=P.Kind==EGift98::Strip;
            const bool Ramp=P.Kind==EGift98::Ramp;
            const bool Magnet=F.Magnet99>0.&&!Ramp&&!Strip;
            if(FMath::Abs(C.Arc-P.Arc)>(Magnet?1500.:P.Cut?1350.:P.Radius+583.))continue;
            const FVector Delta=Feet-P.At;
            const double Forward=Delta|P.Dir,Across=FMath::Abs((Delta^P.Dir).Z);
            if(FMath::Abs(Delta.Z-P.Slope*Forward)>(Magnet?153.:68.))continue;
            if(Ramp){
                if(Across>124.||Forward< -P.Radius||Forward>P.Radius+305.)continue;
                const double Z=31.*FMath::Clamp(.5+.5*Forward/P.Radius,0.,1.);
                Player99.Rise99=Z;
                if(Forward<P.Radius-20.||C.Arc<=Before)continue;
                P.Spent=true;Player99.Rise99=0.;
                FHitResult Roof99;
                if(Player99.Speed<395.||Player99.bBrake||Ray(Feet+FVector(0,0,160.),Feet+FVector(0,0,345.),Roof99))continue;
                RequestHop();
                if(bInAir){
                    // RequestHop stores the real road contact as the recovery point.
                    // The ramp lip is visual geometry. Raise the live wheels only.
                    Feet.Z+=Z;Lift=448.;F.Pulse=.63;++F.Hops;++F.Pads99;
                    THAMES_EVENT96(Display,TEXT("R99 board route=%d arc=%.2f speed=%.2f"),C.Course+1,C.Arc*.01,Player99.Speed*.036);
                    break;
                }
                continue;
            }
            if(C.Arc<=Before)continue;
            if(!Strip&&F.Pocket!=EGift98::Strip&&(!Magnet||F.Extra99!=EGift98::Strip))continue;
            const double Reach=Magnet?1320.:P.Radius;
            // Crossings are swept even at low FPS. A bonus inside another lane
            // cannot be harvested through a wall or the back of a wicket.
            if((FMath::Abs(Forward)>Reach&&!(Before<P.Arc&&C.Arc>=P.Arc&&Forward>0.&&Forward<423.))
                ||Across>(Magnet?467.:Strip?132.:150.))continue;
            if(Magnet){FHitResult Block99;if(Ray(Feet+FVector(0,0,93.),P.At+FVector(0,0,110.),Block99))continue;}
            P.Spent=true;
            if(Strip){
                if(P.Cut)F.Tune=3.86;
                else F.Push=FMath::Max(F.Push,(P.Branch?2.24:1.79)*(F.Combo99>0.?2.:1.));
                ++F.Strips;F.LastPad102=C.Time;
            }else{
                F.bExtraPickup99=F.Pocket!=EGift98::Strip;
                if(F.bExtraPickup99)F.Extra99=P.Kind;else F.Pocket=P.Kind;
                ++F.Gifts;
                F.Picked99=P.Kind;F.Pop99=.84;
                F.Capture99=FVector2D(.513,.592);
                // Persist a normalised screen point so the catch does not jump
                // behind the camera when the rider passes it at full speed.
                if(const auto* PC99=Cast<APlayerController>(Controller)){
                    int32 W99=0,H99=0;FVector2D Screen99;
                    PC99->GetViewportSize(W99,H99);
                    const FVector Hold99=FMath::Lerp(P.At,Feet,.21)+FVector(0,0,113.);
                    if(W99>1&&H99>1&&PC99->ProjectWorldLocationToScreen(Hold99,Screen99,true)){
                        F.Capture99.X=FMath::Clamp(Screen99.X/W99,.11,.89);
                        F.Capture99.Y=FMath::Clamp(Screen99.Y/H99,.25,.79);
                    }
                }
                Notify(FString::Printf(TEXT("已拾取    %s     ·     X  使用"),Gift98(P.Kind)),1.33f);
            }
            F.Pulse=Strip?.46:1.25;
            THAMES_EVENT96(Display,TEXT("RIBBON98 pickup=%d arc=%.2f cut=%d"),int(P.Kind),C.Arc*.01,P.Cut);
        }
    }
    if(F.WantCut&&R.Split()&&!F.PassedCut)
    {
        const double Pos=R.Offset(C.Arc);
        if(F.TookOff&&!bInAir&&!F.Touched)
        {
            if(!R.Roof||F.OnPier||(bRoofWalk&&FMath::Abs(Feet.Z-R.Roof)<54.))
            {
                F.Touched=true;if(R.Roof)++F.Roofs;
                THAMES_EVENT96(Display,TEXT("RIBBON98 touch route=%d roof=%d z=%.1f at=%.1f error=%.1f"),C.Course+1,R.Roof>0.,Feet.Z,Pos,C.Error);
            }
            else F.HasFailed=true;
        }
        if(!F.TookOff&&Pos>R.Toe+326.&&!F.OnDeck)F.HasFailed=true;
        if(F.OnDeck&&Life.Rig.Bike.Speed<13.)F.Drift+=Dt;else F.Drift=0.;
        if(F.Drift>2.8)F.HasFailed=true;
        if(F.Touched&&C.Arc>=R.Merge-275.&&C.Error<420.&&!bInAir&&(!R.Roof||Feet.Z<R.Roof-155.))
        {
            F.PassedCut=true;
            THAMES_EVENT96(Display,TEXT("RIBBON98 merge route=%d delta=%.2f"),C.Course+1,((R.Merge-R.Fork)-R.Cut.Length)*.01);
        }
        if(!F.PassedCut&&C.Arc>R.Merge+475.)F.HasFailed=true;
        const bool Bad=F.HasFailed||((F.TookOff||Pos>200.)&&C.Error>875.);
        F.Miss=Bad?F.Miss+Dt:0.;
        if(F.Miss>.77&&!bInAir)
        {
            THAMES_EVENT96(Display,TEXT("RIBBON98 fallback course=%d s=%.2f p=%s started=%d contact=%d"),C.Course+1,Pos,*Feet.ToString(),F.TookOff,F.Touched);
            RaceRejoin98(true);return true;
        }
    }
    return false;
}

double AThamesWalker::SpeedKit98(double SpeedCm,double Old,double Dt,bool Brake,bool Pedal)const
{
    const auto& F=Ride96.Fx;
    if(Brake)return SpeedCm;
    const auto& R=Ride96.Meta();
    if((F.OnDeck||(F.Tune>0.&&!F.TookOff))&&Pedal)
    {
        // Accelerate on the grip mat, not in mid-air. On a rooftop takeoff the
        // gearing limits the maximum launch range to the actual landing site.
        const double Target=R.Roof?(R.Pier?968.:927.):957.;
        const double Reach=F.Tune>0.?537.:271.;
        return FMath::Clamp(Target,FMath::Min(SpeedCm,Old-435.*Dt),FMath::Max(SpeedCm,Old+Reach*Dt));
    }
    if(F.Nitro>0.&&!F.OnDeck&&(!F.WantCut||!R.InFork(Ride96.Arc))){
        // Single push builds hard then sustains. Echo primes the second
        // acceleration separately so it can be timed across a corner.
        const bool Pulse=F.Echo99>0.;
        const bool Encore=Ride96.Time-F.EchoAt102<1.77&&F.Ignite102==ThamesCircuit96::EGift98::Echo;
        const double Max=Pulse?2495.:Encore?2845.:2780.;
        const double Torque=Pulse?1430.:Encore?2320.:F.Nitro>2.26?2140.:1490.;
        return FMath::Max(SpeedCm,FMath::Min(Max,Old+Torque*Dt));
    }
    if(!Pedal)return SpeedCm;
    if(F.Tunnel99>0.&&(!F.WantCut||!R.InFork(Ride96.Arc))){
        // Sustain the slipstream without consuming the stronger pad boost.
        const auto Tow=FMath::Max(SpeedCm,FMath::Min(2610.,Old+FMath::Lerp(400.,760.,FMath::Clamp(Old/2040.,0.,1.))*Dt));
        if(F.Push<=0.)return Tow;
        SpeedCm=Tow;
    }
    if(F.Push>0.&&(!F.WantCut||!R.InFork(Ride96.Arc)))
        return FMath::Max(SpeedCm,FMath::Min(2680.,Old+925.*Dt));
    return SpeedCm;
}