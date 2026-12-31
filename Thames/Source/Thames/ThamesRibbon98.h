#pragma once
#include "CoreMinimal.h"

// All race data are independent of the public street services. Units are cm.
namespace ThamesCircuit96
{
    constexpr int MaxCourses98=14;
    constexpr int MaxGates98=88;
    struct FPoint98 { int X,Y,Z; FVector V() const { return FVector(X,Y,Z); } };
    struct FLine98
    {
        const FPoint98* Points=nullptr;
        int Last=0;
        double Length=0.;
        FVector Sample(double S)const;
    };
    struct FRoute98
    {
        const TCHAR* Title;
        const TCHAR* Area;
        const TCHAR* Style;
        const TCHAR* Tip;
        int Target[3];
        int Count;
        bool Sprint;
        FLine98 Road{},Cut{};
        double Fork=0.,Merge=0.,Toe=0.,Lip=0.,Rise=0.,Lift=0.,Width=0.,Roof=0.,Edge=0.,Pier=0.;
        bool Split()const{return Cut.Length>0.;}
        bool InFork(double D)const{return Split()&&D>Fork&&D<Merge;}
        double Factor()const{return Split()?(Merge-Fork)/Cut.Length:1.;}
        double Offset(double D)const{return (D-Fork)/Factor();}
        double ToArc(double D)const{return Fork+D*Factor();}
        double Wrap(double Position,double L)const
        {
            if(Sprint||L<1.)return Position;
            return Position-FMath::FloorToDouble(Position/L)*L;
        }
    };
    // Both the physical lamp lenses and the start overlay use this same optical centre.
    FVector Signal106(const FLine98& Line,int Lens);
    // Final chicanes end on narrower streets than the grid. These portal
    // setbacks were checked against local wheel/support clearances (goal106).
    inline double PortalWidth106(int Course)
    {
        return Course==3?290.:Course==4?270.:Course==5?225.:255.;
    }
    inline double FinalApproach106(int Course){return Course==7?750.:600.;}
    struct FInside99
    {
        int Course;
        uint32 Bit;
        const TCHAR* Name;
        double Start,End;
        FLine98 Path;
        double Saved()const{return End-Start-Path.Length;}
        bool Has(double D)const{return D>Start&&D<End;}
    };
    struct FSpan106
    {
        uint32 Way;
        double From,To;
        const TCHAR* Label;
        const int8* Bank;
        int Last;
        int Side;
        double Enter,Exit,OpenIn,OpenOut;
        bool Covers(double S)const{return S>=From && S<=To;}
        double Cross(double S)const
        {
            const double A=FMath::Clamp((S-From)/(To-From),0.,1.)*Last;
            const int I=FMath::Min(int(A),Last-1);
            return FMath::Lerp(double(Bank[I]),double(Bank[I+1]),A-I)/700.;
        }
        double Half(double S)const
        {
            if(Way)return 214.;
            const double D=FMath::Max(0.,FMath::Min(S-From,To-S));
            if(D<1400.)return 180.+D*.02;
            if(D<5300.)return 208.+87.*(D-1400.)/3900.;
            return 295.+33.*FMath::Min(1.,(D-5300.)/6200.);
        }
    };
    struct FFoot106 {double From,To,Z;};
    struct FBrief106
    {
        const TCHAR* Code;
        uint32 Hue;
        int Grade,Turns,Hairpins,Climb,Top,Over,Index,N,FirstFoot,FeetCount;
    };
    struct FContact106
    {
        const FSpan106* Deck=nullptr;
        FVector Centre=FVector::ZeroVector,Tangent=FVector::ForwardVector,Side=FVector::RightVector;
        double Arc=0.,Bank=0.,Lateral=0.,Height=0.,Grade=0.,Width=0.;
    };
    TConstArrayView<FSpan106> Decks106(int Course);
    TConstArrayView<FFoot106> Seats106(int Course);
    const FBrief106& Brief106(int Course);
    const FSpan106* Deck106(int Course,double Arc,uint32 Ways);
    TConstArrayView<FInside99> Inside99(int Course);
    const FRoute98& Tour98(int Index);
    int RaceCount98();
    enum class EGift98:uint8 { Strip,Gust,Wing,Grip,Cell,Pull,Echo,Wave,Wake,Spring,Guard,Combo,Cache,Ramp };
constexpr int LootCount99=int(EGift98::Ramp)-1;
static_assert(LootCount99==12);
const TCHAR* GiftTip99(EGift98 Kind);
uint32 GiftHue99(EGift98 Kind);
    const TCHAR* Gift98(EGift98 Kind);
    struct FMark98
    {
        double Arc=0.;
        EGift98 Kind=EGift98::Strip;
        FVector At=FVector::ZeroVector,Dir=FVector::ForwardVector;
        bool Cut=false,Spent=false;
    uint32 Branch=0;
    double Radius=0.,Slope=0.,Cross106=0.;
    bool Track99(const FRoute98& Route,bool Shortcut,uint32 Paths,TConstArrayView<FInside99> Inner)const{
        if(Cut!=(Shortcut&&Route.InFork(Arc)))return false;
        if(Branch)return (Branch&Paths)!=0;
        for(const auto& J:Inner)if((Paths&J.Bit)&&J.Has(Arc))return false;
        return true;
    }
    };
    struct FTurn98 { FVector At; double Arc; float Angle; bool Cut; uint32 Branch=0; };
    struct FExtras98
    {
        TArray<FMark98> Marks;
        TArray<FTurn98> Turns;
        double Bend=0.,ExitTime=0.,ReleaseTime=0.,ExitWait=0.;
        double Nitro=0.,DraftTime=0.,LaunchSpan=0.,Push=0.,Tune=0.,Pulse=0.,Miss=0.,Drift=0.,Recheck=0.,Grip=0.;
        uint32 Ways=0,Entered=0,Completed=0,Crossed99=0;
        bool Soaring=false;
    double Infinite99=0.,Magnet99=0.,Echo99=0.,EMP99=0.,Tunnel99=0.,Shield99=0.,Combo99=0.,Pop99=0.,Rebound99=0.;
    EGift98 Extra99=EGift98::Strip,Picked99=EGift98::Strip;
    FVector2D Capture99{.513,.592};
        bool bExtraPickup99=false;
    int Pads99=0,Tricks99=0;
    double Duration99(EGift98& K)const;
        EGift98 Ignite102=EGift98::Strip;
        double CueAt102=-50.,EchoAt102=-50.,ChainAt102=-50.,LastPad102=-50.;
        FVector WindStart102=FVector::ZeroVector;
        int Strips=0,Gifts=0,Spent=0,Hops=0,Roofs=0;
        EGift98 Pocket=EGift98::Strip;
        bool WantCut=false,TookOff=false,Touched=false,OnDeck=false,OnPier=false,PassedCut=false,HasFailed=false;
        void Lap();
        void Rejoin();
    };
}
