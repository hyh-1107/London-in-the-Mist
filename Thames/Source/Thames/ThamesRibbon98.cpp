#include "ThamesRibbon98.h"
#include "ThamesCircuit96.h"
#include "ThamesLife.h"

namespace ThamesCircuit96
{
#include "ThamesRibbon98.inl"
#include "ThamesInside99.inl"
#include "ThamesSpans106.inl"
const FBrief106& Brief106(int Course){return Briefs106[FMath::Clamp(Course,0,int(UE_ARRAY_COUNT(Briefs106))-1)];}
TConstArrayView<FSpan106> Decks106(int Course)
{
    const auto& A=Brief106(Course);
    return TConstArrayView<FSpan106>(Spans106+A.Index,A.N);
}
TConstArrayView<FFoot106> Seats106(int Course)
{
    const auto& A=Brief106(Course);
    return TConstArrayView<FFoot106>(Feet106+A.FirstFoot,A.FeetCount);
}
const FSpan106* Deck106(int Course,double Arc,uint32 Ways)
{
    const FSpan106* Deck=nullptr;
    for(const auto& Span:Decks106(Course))
    {
        if(!Span.Covers(Arc))continue;
        if(!Span.Way){Deck=&Span;if(!Ways)return Deck;}
        else if((Span.Way&Ways)&&Arc>Span.From&&Arc<Span.To)return &Span;
    }
    return Deck;
}
TConstArrayView<FInside99> Inside99(int Course)
{
    int Begin=0,Count=0;
    for(const auto& J:Inner99){
        if(J.Course<Course)++Begin;
        else if(J.Course==Course)++Count;
        else break;
    }
    return TConstArrayView<FInside99>(Inner99+Begin,Count);
}
const FInside99* FCircuit::InsideAt99(double S,bool Chosen)const
{
    for(const auto& J:Inside99(Course))if((!Chosen||(Fx.Ways&J.Bit))&&J.Has(S))return &J;
    return nullptr;
}
const FInside99* FCircuit::NextInside99()const
{
    for(const auto& J:Inside99(Course))
        if(Arc<=J.Start+80.)return &J;
    return nullptr;
}
double FCircuit::Saving99()const
{
    double Saving=Meta().Split()?Meta().Merge-Meta().Fork-Meta().Cut.Length:0.;
    for(const auto& J:Inside99(Course))Saving+=FMath::Max(0.,J.Saved());
    return Saving;
}
    int RaceCount98(){return int(UE_ARRAY_COUNT(Tours98));}
    const FRoute98& Tour98(int Index){return Tours98[FMath::Clamp(Index,0,RaceCount98()-1)];}

    const TCHAR* Gift98(EGift98 Kind)
{
    switch(Kind){
    case EGift98::Gust:return TEXT("超级冲刺");
    case EGift98::Wing:return TEXT("河风飞翼");
    case EGift98::Grip:return TEXT("磁力压弯");
    case EGift98::Cell:return TEXT("闪电蓄电池");
    case EGift98::Pull:return TEXT("引力线圈");
    case EGift98::Echo:return TEXT("双响推进器");
    case EGift98::Wave:return TEXT("大本钟脉冲");
    case EGift98::Wake:return TEXT("移动风洞");
    case EGift98::Spring:return TEXT("弹射踏板");
    case EGift98::Guard:return TEXT("回弹护盾");
    case EGift98::Combo:return TEXT("极光连招");
    case EGift98::Cache:return TEXT("双生补给箱");
    case EGift98::Ramp:return TEXT("弹跳板");
    default:return TEXT("加速带");
    }
}
const TCHAR* GiftTip99(EGift98 Kind)
{
    switch(Kind){
    case EGift98::Gust:return TEXT("一脚推到 100 km/h，S 可中断");
    case EGift98::Wing:return TEXT("25 km/h 后滑翔，A D 转向，S 收翼");
    case EGift98::Grip:return TEXT("7.5 秒加强抓地，补充三成体力");
    case EGift98::Cell:return TEXT("瞬间回满，10 秒冲刺不耗体力");
    case EGift98::Pull:return TEXT("12 秒吸附同路道具，可多存一件");
    case EGift98::Echo:return TEXT("两段爆发，隔两秒自动再推一次");
    case EGift98::Wave:return TEXT("震慢附近对手，借冲击波弹出");
    case EGift98::Wake:return TEXT("8 秒持续破风，即使没有领骑者");
    case EGift98::Spring:return TEXT("平地弹射，空中做特技赚落地加速");
    case EGift98::Guard:return TEXT("12 秒内撞墙可自动退开并蓄力");
    case EGift98::Combo:return TEXT("10 秒内特技和加速带奖励翻倍");
    case EGift98::Cache:return TEXT("抽出两件不同的道具，按 X 依次使用");
    default:return TEXT("靠近胶囊可拾取");
    }
}
uint32 GiftHue99(EGift98 Kind)
{
    switch(Kind){
    case EGift98::Gust:return 0xFF8851;
    case EGift98::Wing:return 0x72DFE7;
    case EGift98::Grip:return 0xD4A0FF;
    case EGift98::Cell:return 0xC0EB62;
    case EGift98::Pull:return 0xFF76AE;
    case EGift98::Echo:return 0xFFA859;
    case EGift98::Wave:return 0xFFF283;
    case EGift98::Wake:return 0x63B9F8;
    case EGift98::Spring:return 0x89E8AD;
    case EGift98::Guard:return 0x9FADFF;
    case EGift98::Combo:return 0xF9A2DD;
    case EGift98::Cache:return 0xF7CE78;
    default:return 0x7CDFCA;
    }
}
double FExtras98::Duration99(EGift98& K)const{
    double Remaining=0.;
    auto Check=[&](double T,EGift98 Key){if(T>0.&&(Remaining<=0.||T<Remaining)){K=Key;Remaining=T;}};
    Check(Infinite99,EGift98::Cell);Check(Magnet99,EGift98::Pull);Check(Echo99,EGift98::Echo);
    Check(EMP99,EGift98::Wave);Check(Tunnel99,EGift98::Wake);Check(Shield99,EGift98::Guard);Check(Combo99,EGift98::Combo);
    Check(Grip,EGift98::Grip);Check(Nitro,EGift98::Gust);
    return Remaining;
}
FVector Signal106(const FLine98& Line,int Lens)
{
    const FVector A=Line.Sample(0.);
    const FVector X=(Line.Sample(250.)-A).GetSafeNormal2D();
    const FVector Y=FVector::UpVector^X;
    FVector P=A+X*961.+Y*(81.*(Lens-1));
    P.Z=Line.Sample(1015.).Z+402.;
    return P;
}
FVector FLine98::Sample(double S)const
    {
        if(!Points||Last<1||Length<1.)return FVector::ZeroVector;
        const double F=S*Last/Length;
        const int A=FMath::Clamp(FMath::FloorToInt(F),0,Last-1);
        return FMath::Lerp(Points[A].V(),Points[A+1].V(),F-A);
    }
    FVector FCircuit::Lane98(const FThamesLife& Life,double Position,bool Shortcut,uint32 Paths)const
    {
        const auto& R=Meta();
    const double D=R.Wrap(Position,Length);
    if(Paths)for(const auto& J:Inside99(Course))
        if((Paths&J.Bit)&&J.Has(D))return J.Path.Sample((D-J.Start)*J.Path.Length/(J.End-J.Start));
    return R.Road.Sample(D);
    }
    // The two lines compare on a shared arc for gates/rank only. Steering,
    // distance and AI speed operate in metres actually travelled, including
    // the two transitions between lines. The fork never spans a lap join.
    double FCircuit::Miles98(double D,bool Shortcut,uint32 Paths)const
{
    const auto& R=Meta();
    if(!Shortcut&&!Paths)return D;
    const double Local=R.Wrap(D,Length);
    const double LapsBefore=R.Sprint?0.:FMath::FloorToDouble(D/Length);
    double Total=D;
    auto Subtract=[&](double Start99,double End99,double Saving){
        Total-=Saving*(LapsBefore+FMath::Clamp((Local-Start99)/(End99-Start99),0.,1.));
    };
    if(Shortcut&&R.Split())Subtract(R.Fork,R.Merge,R.Merge-R.Fork-R.Cut.Length);
    for(const auto& J:Inside99(Course))if(Paths&J.Bit)Subtract(J.Start,J.End,J.Saved());
    return Total;
}
double FCircuit::Ahead98(double D,double Travel,bool Shortcut,uint32 Paths)const
{
    const auto& R=Meta();
    if(!Shortcut&&!Paths)return D+Travel;
    // Integrate real wheel distance in order. Add back only the saving of
    // each partial/finished branch, including when two choices share a lap.
    const double JumpSaving=Shortcut?R.Merge-R.Fork-R.Cut.Length:0.;
    const auto Ways=Inside99(Course);
    const double Len=Miles98(Length,Shortcut,Paths);
    const double M=Miles98(D,Shortcut,Paths)+Travel;
    const double Lap0=R.Sprint?0.:FMath::FloorToDouble(M/Len);
    double Answer=M-Lap0*Len;
    auto Add=[&](double Start99,double Span,double Saving){
        Answer+=Saving*FMath::Clamp((Answer-Start99)/Span,0.,1.);
    };
    for(const auto& J:Ways)if((Paths&J.Bit)&&J.Start<R.Fork)Add(J.Start,J.Path.Length,J.Saved());
    if(Shortcut)Add(R.Fork,R.Cut.Length,JumpSaving);
    for(const auto& J:Ways)if((Paths&J.Bit)&&J.Start>R.Merge)Add(J.Start,J.Path.Length,J.Saved());
    return Lap0*Length+Answer;
}
void FExtras98::Rejoin()
    {
        WantCut=TookOff=Touched=OnDeck=OnPier=PassedCut=HasFailed=false;
        Soaring=false;
    Infinite99=Magnet99=Echo99=EMP99=Tunnel99=Shield99=Combo99=Pop99=Rebound99=0.;
    CueAt102=EchoAt102=ChainAt102=LastPad102=-50.;
    Ignite102=EGift98::Strip;
    Bend=ExitTime=ReleaseTime=ExitWait=0.;
    Nitro=DraftTime=LaunchSpan=Grip=Push=Tune=Miss=Drift=Recheck=0.;
    }
    void FExtras98::Lap()
    {
        Ways=Entered=Completed=Crossed99=0;
    Rejoin();
        for(auto& M:Marks)M.Spent=false;
    }
    void FCircuit::SetMarks98(const FThamesLife& Life)
    {
        const auto& R=Meta();
        Fx.Marks.Reset();
        if(!Items107())return;
        auto Mark=[&](double S,EGift98 Kind,bool Cut=false,uint32 Branch=0u){
        auto& P=Fx.Marks.AddDefaulted_GetRef();
        P.Arc=S;P.At=Lane98(Life,S,Cut,Branch);P.Cut=Cut;P.Kind=Kind;P.Branch=Branch;
        const FVector Delta=Lane98(Life,S+98.,Cut,Branch)-Lane98(Life,S-98.,Cut,Branch);
        P.Dir=Delta.GetSafeNormal2D();
        P.Slope=Delta.Z/FMath::Max(1.,Delta.Size2D());
        if(const auto* Span=Deck106(Course,S,Branch))P.Cross106=Span->Cross(S);
        P.Radius=Kind==EGift98::Strip?(Cut?309.:Branch?396.:568.):Kind==EGift98::Ramp?255.:118.;
    };
    auto Straight=[&](double S,double A,double B,uint32 Mask=0u){
        FVector Start99=Lane98(Life,S-A,false,Mask);
        const FVector Dir=(Lane98(Life,S+B,false,Mask)-Start99).GetSafeNormal2D();
        double Worst=0.;
        for(double Test=S-A;Test<S+B+1.;Test+=124.){
            const FVector Point=Lane98(Life,Test,false,Mask);
            Worst=FMath::Max(Worst,FMath::Abs(((Point-Start99)^Dir).Z));
        }
        return Worst;
    };
    auto Space=[&](double D,double Margin){
        if(D<1240.||D>Length-1640.)return false;
        if(R.Split()&&(FMath::Abs(D-R.Fork)<Margin+560.||FMath::Abs(D-R.Merge)<Margin+510.))return false;
        for(const auto& P:Fx.Marks)if(FMath::Abs(P.Arc-D)<Margin+P.Radius)return false;
        return true;
    };
    // Broad landing corridors and free headroom are required again at takeoff.
    // Never place a kicker on a roof or in the middle of a fork decision.
    const bool Technical=true;
    const int BoardSteps99=Technical?57:22;
    const int Boards=FMath::Clamp(FMath::RoundToInt(Length/17300.),2,19);
    for(int I=0;I<Boards;++I){
        const double Goal=(I+.57)*Length/Boards;
        double Best99=1.e8,Spot99=-1.;
        for(int M=-BoardSteps99;M<=BoardSteps99;++M){
            const double D=Goal+M*(Technical?138.:351.);
            if(!Space(D,2800.)||D>Length-3400.)continue;
            bool Approach106=false;
            for(const auto& Span:Decks106(Course))
                if(!Span.Way&&D>=Span.From-4600.&&D<=Span.To+1250.){Approach106=true;break;}
            if(Approach106)continue;
            if(R.Split()&&(FMath::Abs(D-R.Fork)<2300.||FMath::Abs(D-R.Merge)<1200.))continue;
            const double Gap=Straight(D,525.,Technical?1700.:2670.);
            const double Rank=Gap+FMath::Abs(M)*1.15;
            if(Gap<(Technical?72.:45.)&&Rank<Best99){Best99=Rank;Spot99=D;}
        }
        if(Spot99>0.)Mark(Spot99,EGift98::Ramp);
    }
    const int N=FMath::Clamp(FMath::RoundToInt(Length/10100.),3,43);
    for(int I=0;I<N;++I){
        const double Goal=(I+.32)*Length/N;
        double Best99=1.e8,Spot99=-1.;
        for(int M=-8;M<=8;++M){
            const double D=Goal+M*346.;
            if(!Space(D,1220.))continue;
            const double Gap=Straight(D,600.,600.);
            const double Rank=Gap+FMath::Abs(M)*3.6;
            if(Gap<45.&&Rank<Best99){Spot99=D;Best99=Rank;}
        }
        if(Spot99>0.)Mark(Spot99,EGift98::Strip);
    }
    // Do not put rewards in exactly the same spot on the two lines.
    for(int I=0;I<N+1;++I){
        const double Goal=(I+.59)*Length/(N+1);
        for(int M=0;M<=12;++M){
            double D=Goal+((M%2)?1.:-1.)*double((M+1)/2)*392.;
            if(!Space(D,948.))continue;
            Mark(D,EGift98(1+(I*5+Course*7)%LootCount99));break;
        }
    }
    if(R.Split())Mark(R.ToArc(R.Toe-480.),EGift98::Strip,true);
    int Order=0;
    for(const auto& J:Inside99(Course)){
        const double D=(J.Start+J.End)*.5;
        const bool LaneBoost=(Order%2==0)&&Straight(D,396.,396.,J.Bit)<95.;
        Mark(D,LaneBoost?EGift98::Strip:EGift98(1+(Order*7+Course+4)%LootCount99),false,J.Bit);
        if(J.Path.Length>7540.){
            const double Gift=J.Start+(J.End-J.Start)*.236;
            Mark(Gift,EGift98(1+(Order*5+Course+1)%LootCount99),false,J.Bit);
        }
        ++Order;
    }
    // Anchor the lights to bend apices, not to a moving point in front of
        // the rider. The arrows stay still in the city even as the camera moves.
        Fx.Turns.Reset();
        auto SignLine99=[&](bool Cut,const FInside99* Path99)
        {
            const double End=Path99?Path99->Path.Length:Cut?R.Cut.Length:Length;
            auto Position99=[&](double D){
                if(Path99)return Path99->Start+(Path99->End-Path99->Start)*D/End;
                return Cut?R.ToArc(D):D;
            };
            auto Sample=[&](double D){
                if(Path99&&D<0.)return Lane98(Life,Path99->Start+D,false);
                if(Path99&&D>End)return Lane98(Life,Path99->End+D-End,false);
                return Lane98(Life,Position99(D),Cut,Path99?Path99->Bit:0u);
            };
            auto Turn=[&](double D)
            {
                const FVector A=Sample(D)-Sample(D-560.),B=Sample(D+560.)-Sample(D);
                return FRotator::NormalizeAxis(B.Rotation().Yaw-A.Rotation().Yaw);
            };
            double Prior=-1900.;
            for(double S=110.;S<End;S+=164.)
            {
                if(S-Prior<1180.||(R.Sprint&&!Path99&&!Cut&&S>End-610.))continue;
                const double Delta=Turn(S);
                if(FMath::Abs(Delta)<18.||FMath::Abs(Delta)<FMath::Abs(Turn(S-164.))||FMath::Abs(Delta)<FMath::Abs(Turn(S+164.)))continue;
                const FVector Side=(FVector::UpVector^(Sample(S+135.)-Sample(S-135.))).GetSafeNormal2D();
                const FVector Mid=Sample(S)-Side*(Delta>0.?228.:-228.)+FVector(0,0,163.);
                // The short chord detects the apex. Read the approach and exit
                // tangents to distinguish a 90 degree turn from a shallow fork.
                auto Read=[&](double U){return Sample(R.Sprint&&!Cut&&!Path99?FMath::Clamp(U,0.,End):U);};
                const FVector In=Read(S-544.)-Read(S-1110.);
                const FVector Out=Read(S+1110.)-Read(S+544.);
                const auto Full=FRotator::NormalizeAxis(Out.Rotation().Yaw-In.Rotation().Yaw);
                const double Signed=Full*Delta>0.&&FMath::Abs(Full)>FMath::Abs(Delta)?Full:Delta;
                Fx.Turns.Add(FTurn98{Mid,Position99(S),float(Signed),Cut,Path99?Path99->Bit:0u});
                Prior=S;
            }
        };
        SignLine99(false,nullptr);
        if(R.Split())SignLine99(true,nullptr);
        for(const auto& Detour:Inside99(Course))SignLine99(false,&Detour);
    }
}