#pragma once
#include "ThamesCycles102.h"
#include "ThamesRails107.h"
#include "ThamesRadio107.h"
#include "CoreMinimal.h"
#include "ThamesRig.h"
#include "ThamesRibbon98.h"
#include "Async/Future.h"

struct FThamesLife;

namespace ThamesCircuit96
{
    enum class EPhase : uint8 { Free,Arrive,Line,Run,Finish };
    struct FPacer {
        FThamesRig Man;
        double Progress=0.,Pace=0.,Lane=0.,Energy=1.,Ended=0.,CacheSpeed=0.,Heading=0.;
        FVector Location=FVector::ZeroVector;
        bool Visible=false;
        int LastCheck=-1;
        uint32 Ways=0;
        bool Cut=false;
        double Surge=0.,Air99=-1.,Owed104=0.;
    };
    struct FCircuit
    {
        EPhase Phase=EPhase::Free;
        LondonRide::Mode Style=LondonRide::Mode::Sport;
        const TCHAR* StyleLabel()const{return Style==LondonRide::Mode::Leisure?TEXT("休闲"):Style==LondonRide::Mode::Sport?TEXT("运动"):TEXT("专业");}
        int Format=1,Laps=1,Lap=0,Place=1;
    int PauseAction99=0,Chassis99=0,Ratio102=1;
    // Independent of steering assistance. O = no paint, 1 = turns, 2 = full course.
    int Guide102=2;
    const TCHAR* GuideName102() const {return Guide102==2?TEXT("动态路线"):Guide102==1?TEXT("仅弯道"):TEXT("关闭");}
    struct FRead102 {
        double Turn=1.e8,Angle=0.,Next=1.e8,NextAngle=0.,Brake=0.,Limit=0.;
        bool bTurn=false;
    } Cue102;
    const TCHAR* Model99()const{return ThamesCycles102::Item(Chassis99).Name;}
    const TCHAR* Specs99()const{return Chassis99>=4?ThamesCycles102::Item(Chassis99).Class:Chassis99==3?TEXT("计时车   90 km/h  ·  长直道"):Chassis99==2?TEXT("公路车   82 km/h  ·  均衡"):Chassis99==1?TEXT("砾石车   74 km/h  ·  弯道"):TEXT("通勤车   70 km/h  ·  易上手");}
    FVector PauseSpeed99=FVector::ZeroVector;
        double Shelter=0.,Distance=0.,Peak=0.,SavedEnergy=1.,GhostAt=0.;
        bool Eligible=true;
        FPacer Pack[4];
        TArray<FVector4> Tape,Playback;
        int Cursor=0;
        int Rounds(int Track)const{
            if(!Format||Tour98(Track).Sprint)return 1;
            return Format==1?1:2;
        }
        FExtras98 Fx;
        EGift98 Opening=EGift98::Gust;
        FRails107 Rails107;
        bool bMusic107=true;
        int32 Track107=0,Heard107=-1,RadioRev107=0;
        ThamesRadio107::FOrder Order107;
        double Caption107=0.;
        bool bKit107=false;
        double Kick107=0.;
        bool Items107() const {return bKit107;}
        const FRoute98& Meta()const{return Tour98(Course);}
        FVector Lane98(const FThamesLife& Life,double Position,bool Shortcut,uint32 Paths=0)const;
        double Ahead98(double D,double Travel,bool Shortcut,uint32 Paths=0)const;
        double Miles98(double D,bool Shortcut,uint32 Paths=0)const;
        const FInside99* InsideAt99(double S,bool Chosen)const;
        const FInside99* NextInside99()const;
        double Saving99()const;
        void SetMarks98(const FThamesLife& Life);
        FString RecordKey(int Track)const;
        void Refresh(bool Test);
        void ClearPack();
        void LoadTape(bool Test);
        void SaveTape(bool Test);
        // Only the game thread touches this handle. A worker owns the immutable replay.
        struct FTrailResult106 { double TextMs=0.,FileMs=0.;int32 Points=0;bool bSaved=false; };
        TFuture<FTrailResult106> PendingTrail106;
        void FinishTrail106(bool Wait);
        bool bAssist=true,bNewBest=false,bRead=false;
        static constexpr double OrbitSeconds106=5.25,Countdown106=3.32,Go106=OrbitSeconds106+Countdown106;
        double Presentation106=0.,Wait106=0.,Pulse106=0.,Edge106=0.,WallCooldown106=0.;
        int Cue106=-1,EdgeHits106=0,LastSpan106=-1;
        bool ReturnBike106=false;
        bool Holding106()const{return Phase==EPhase::Line&&Presentation106<Go106;}
        bool Touring106()const{return Holding106()&&Presentation106<OrbitSeconds106;}
        FContact106 Contact106(const FThamesLife& Life,const FVector& P,double Hint,uint32 Ways)const;
        int32 Selected=0,Course=0,Passed=0,Count=0,Run=INDEX_NONE;
        double Start=0.,Length=0.,Arc=0.,High=0.,Pitch=1.,Error=0.;
        double Time=0.,GateTimer=0.,Feedback=0.,ReadyFor=0.,Cap=2850.,DeltaPB=0.;
        double Best[MaxCourses98]={},Splits[MaxCourses98][MaxGates98]={},Current[MaxGates98]={};
        FVector Staging=FVector::ZeroVector;
        bool Active() const { return Phase!=EPhase::Free; }
        bool InMotion() const {return Phase==EPhase::Line||Phase==EPhase::Run;}
        bool Choose(const FThamesLife& Life,int32 Track);
        void Read(bool Test);
        void Store(bool Test);
        FVector At(const FThamesLife& Life,double Position)const;
        double Gate(int32 Number)const{return Number*Length/FMath::Max(1,Count);}
        double Locate(const FThamesLife& Life,const FVector& Feet);
    };
}
