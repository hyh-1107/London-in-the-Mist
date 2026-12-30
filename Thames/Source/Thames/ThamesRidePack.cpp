#include "ThamesWalker.h"
#include "ThamesEvents96.h"
#include "Components/PoseableMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace ThamesCircuit96 {
static FString TapePath(const FCircuit& C){
    return FPaths::ProjectSavedDir()/TEXT("CityRide")/(C.RecordKey(C.Course)+TEXT(".trail"));
}
void FCircuit::SaveTape(bool Test){
    if(Test||Tape.Num()<2||Tape.Num()>=18000)return;
    FString S=FString::Printf(TEXT("R1 %.4f\n"),Time);
    for(const FVector4& Q:Tape) S+=FString::Printf(TEXT("%.2f %.2f %.2f %.4f\n"),Q.X,Q.Y,Q.Z,Q.W);
    const FString Path=TapePath(*this);
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
    if(FFileHelper::SaveStringToFile(S,*(Path+TEXT(".tmp")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        IFileManager::Get().Move(*Path,*(Path+TEXT(".tmp")),true,false);
}
void FCircuit::LoadTape(bool Test){
    if(Test||Format||Best[Course]<=0.)return;
    const FString Path=TapePath(*this);
    const int64 Size=IFileManager::Get().FileSize(*Path);
    if(Size<20||Size>1800000)return;
    TArray<FString> Lines;
    if(!FFileHelper::LoadFileToStringArray(Lines,*Path)||Lines.Num()<3||Lines.Num()>18001)return;
    if(!Lines[0].StartsWith(TEXT("R1 "))||FMath::Abs(FCString::Atod(*Lines[0].Mid(3))-Best[Course])>.0002)return;
    TArray<FVector4> Result;
    for(int i=1;i<Lines.Num();++i){
        TArray<FString> Fields;
        if(Lines[i].ParseIntoArrayWS(Fields)!=4)return;
        FVector4 V(0.,0.,0.,0.);
        for(int j=0;j<4;++j){
            if(!LexTryParseString(V[j],*Fields[j])||!FMath::IsFinite(V[j])||FMath::Abs(V[j])>1000000.)return;
        }
        if(V.W<0.||V.W>Best[Course]+.1||(i==1&&V.W>.001))return;
        if(i>1&&(V.W<=Result.Last().W||FVector::DistSquared(FVector(V),FVector(Result.Last()))>FMath::Square(650.)))return;
        Result.Add(V);
    }
    if(FMath::Abs(Result.Last().W-Best[Course])<=.35)Playback=MoveTemp(Result);
}
void FCircuit::ClearPack(){
    for(auto& A:Pack){
        A.Man.Bike.Hide(true);
        A.Man.Release();
        A.Man.Body.Reset();A.Visible=false;A.Man.bWasVisible=false;A.Owed104=0.;
    }
    Shelter=0.;Tape.Reset();Playback.Reset();
}
static void SetPacer(AThamesWalker* Owner,FThamesLife& Life,FPacer& A,int Id,bool Ghost){
    if(A.Man.Whole.Ready())return;
    FThamesSitter102 Look;Look.Street(Ghost?3:Id);
    if(Ghost){Look[ThamesAtelier102::OuterDye]=10;Look[ThamesAtelier102::StrandDye]=12;}
    if(!A.Man.Whole.Fit(Owner,Look,false,true))return;
    A.Man.Whole.Shade(false);
    A.Man.Body=A.Man.Whole.Leader();
    A.Man.WalkKey=1.92f*float(Id+1);
    THAMES_EVENT96(Display,TEXT("C102 pack id=%d look=%08X sex=%d face=%d hair=%d outfit=%d ghost=%d"),Id,Look.Key(),int(Look.Female()),Look[ThamesAtelier102::Face],Look[ThamesAtelier102::Hair],Look[ThamesAtelier102::Wardrobe],int(Ghost));
    auto& B=A.Man.Bike;
    for(int i=0;i<6;++i)B.Assets[i]=Life.Rig.Bike.Assets[i];
    B.Active=true;B.Support=0.;
}
}
void AThamesWalker::RidePackStep(double TimeStep104){
    using namespace ThamesCircuit96;
    auto& C=Ride96;
    const double Ours=C.Lap*C.Length+C.Arc,End=C.Laps*C.Length;
    const double PriorDraft=C.Shelter;
    const auto& Meta=C.Meta();
    if(ThamesEvents96::Active()&&TimeStep104>0.&&FMath::FloorToInt(C.Time*2.)>FMath::FloorToInt((C.Time-TimeStep104)*2.)){
        const auto& Bike=Life.Rig.Bike;
        int Seen=0;for(const auto& Rider:C.Pack)if(Rider.Visible)++Seen;
        if(C.Course>=3&&FMath::FloorToInt(C.Time)>FMath::FloorToInt(C.Time-TimeStep104))
            THAMES_EVENT96(Display,TEXT("RIBBON98 point t=%.2f arc=%.2f error=%.2f pos=%s v=%.1f dir=%.1f air=%d blocked=%d"),C.Time,C.Arc*.01,C.Error,*Feet.ToString(),Bike.Speed,Bike.Heading,int(bInAir),Blocked);
        THAMES_EVENT96(Display,TEXT("R1 sample t=%.2f lap=%d place=%d visible=%d speed=%.2f reserve=%.3f gear=%d rpm=%.2f draft=%.2f"),C.Time,C.Lap+1,C.Place,Seen,Bike.Speed*.036,Bike.Drive.reserve,Bike.Drive.gear,Bike.Drive.cadence,PriorDraft);
    }
    C.Place=1; C.Shelter=0.;
    if(!C.Format){
        if(C.Eligible&&TimeStep104>0.&&C.Tape.Num()<18000&&(!C.Tape.Num()||C.Time-C.Tape.Last().W>=.15))
            C.Tape.Add(FVector4(Feet,C.Time));
        if(C.Playback.Num()<2)return;
    }
    const double Wet=FMath::Clamp((double(Life.PooledWater)-.35)/.65,0.,1.);
    for(int I=0;I<(C.Format?4:1);++I){
        auto& A=C.Pack[I];
        double Dt=TimeStep104;
        auto& B=A.Man.Bike;
        auto Hide=[&](){if(A.Visible){A.Man.Hide();B.Hide();A.Visible=false;}};
        FVector Loc,Dir;
        const bool Ghost=!C.Format;
        bool DynamicZ=Ghost;
        B.Rise99=0.;
        if(Ghost){
            B.Drive.model99=C.Chassis99;B.Drive.Ratio102=C.Ratio102;B.Livery102=Life.Rig.Bike.Livery102;
            if(C.Time>C.Playback.Last().W){Hide();continue;}
            while(C.Cursor+2<C.Playback.Num()&&C.Playback[C.Cursor+1].W<C.Time)++C.Cursor;
            const auto& P=C.Playback[C.Cursor];
            const auto& Q=C.Playback[C.Cursor+1];
            const double Span=Q.W-P.W;
            Loc=FMath::Lerp(FVector(P),FVector(Q),FMath::Clamp((C.Time-P.W)/Span,0.,1.));
            Dir=FVector(Q)-FVector(P);
            A.Pace=FMath::Min(2850.,Dir.Size()/Span);
            B.bPedal=A.Pace>12.;
        }else{
            if(C.Phase==EPhase::Line){
                A.Owed104=0.;
                // Freeze only the distance integrator. A nearest camera cull
                // still applies when the player looks round on the start grid.
                const FVector Start=C.Lane98(Life,0.,false);
                Dir=C.Lane98(Life,168.,false)-Start;
                if(A.Progress<0.&&Meta.Sprint){
                    Loc=Start+Dir.GetSafeNormal2D()*A.Progress;
                }else{
                    Loc=C.Lane98(Life,A.Progress,false);
                    Dir=C.Lane98(Life,A.Progress+45.,false)-C.Lane98(Life,A.Progress-45.,false);
                }
                Loc+=(FVector::UpVector^Dir).GetSafeNormal()*A.Lane;
                B.bPedal=B.bBoost=false;A.Pace=0.;
                if(A.Progress>0.)++C.Place;
            }else{
            // Fixed racing lines with a passing lane and individual surge timing.
            // Every opponent integrates the same grade, reserve and drag model.
            if(A.Ended>0.){++C.Place;Hide();continue;}
            // Beyond the visible course band opponents only retain a clock and
            // scalar race state. Do not deform, floor-scan or place an actor.
            // Use normal route and effort rules at 8 Hz so the score survives
            // waiting for another rider. The final approach keeps full timing.
            const bool TimingOnly104=FMath::Abs(A.Progress-Ours)>8410.&&A.Progress<End-1400.;
            if(TimingOnly104&&Dt>0.&&Dt<=.1&&A.Owed104+Dt<.125){
                A.Owed104+=Dt;
                if(A.Progress>Ours)++C.Place;
                Hide();continue;
            }
            if((Dt>0.&&A.Owed104>0.)||C.Phase!=EPhase::Run){Dt+=A.Owed104;A.Owed104=0.;}
            // Rival lines are independent of player navigation. Only change
            // the decision at the start of a lap, on the common approach.
            const double Here=Meta.Wrap(A.Progress,C.Length);
            const int LapId=FMath::Max(0,FMath::FloorToInt(A.Progress/C.Length));
            if(Here<Meta.Fork-900.||A.Progress<0.)
                A.Cut=Meta.Split()&&((I+LapId*3)%4==1||(I==3&&LapId==2));
            if(Here<900.||A.Progress<0.){
                A.Ways=0;
                int Sequence=0;
                for(const auto& J:Inside99(C.Course)){
                    if(((Sequence++ + I + LapId)%3)==1)A.Ways|=J.Bit;
                }
            }
            auto Ahead=[&](double OffsetCm){return C.Lane98(Life,C.Ahead98(A.Progress,OffsetCm,A.Cut,A.Ways),A.Cut,A.Ways);};
            const double Focus=FMath::Min(470.,.4*A.Pace);
            const FVector F=Ahead(Focus)-Ahead(Focus-172.);
            const FVector G=Ahead(Focus+172.)-Ahead(Focus);
            const double Curve=FMath::Acos(FMath::Clamp(F.GetSafeNormal2D()|G.GetSafeNormal2D(),-1.,1.));
            const double Friction=1.-.22*Wet;
            double Safe=FMath::Min(FMath::Clamp(149.*Friction/FMath::Max(Curve,.01),217.,2490.),
                FMath::Sqrt(172.*790.*Friction/FMath::Max(.018,Curve)));
            for(double S=480.;S<A.Pace*A.Pace*.00058+480.;S+=326.){
                const FVector V=Ahead(S);
                const FVector In99=(V-Ahead(S-185.)).GetSafeNormal2D(),Out99=(Ahead(S+185.)-V).GetSafeNormal2D();
                const double Theta=FMath::Acos(FMath::Clamp(In99|Out99,-1.,1.));
                if(Theta>.04)Safe=FMath::Min(Safe,FMath::Sqrt(185.*790.*Friction/Theta+2.*860.*FMath::Max(0.,S-164.)));
            }
            const auto Branches99=Inside99(C.Course);
            const FMark98* Ramp99=nullptr;
            const FMark98* Strip99=nullptr;
            for(const auto& M:C.Fx.Marks){
                if(M.Arc<Here-520.||M.Arc>Here+4400.)continue;
                if(M.Kind!=EGift98::Ramp&&M.Kind!=EGift98::Strip)continue;
                if(!M.Track99(Meta,A.Cut,A.Ways,Branches99))continue;
                if(M.Kind==EGift98::Ramp&&M.Arc>=Here-M.Radius){
                    if(!Ramp99||M.Arc<Ramp99->Arc)Ramp99=&M;
                }
                if(M.Kind==EGift98::Strip&&M.Arc-M.Radius>=Here-1.&&(!Strip99||M.Arc<Strip99->Arc))Strip99=&M;
            }
            if(Ramp99&&(C.Course==3||C.Course==5||C.Course==7))
                Safe=FMath::Min(Safe,FMath::Sqrt(1260.*1260.+2.*883.*FMath::Max(0.,Ramp99->Arc-Here-192.)));
            const double Gap=Ours-A.Progress;
            double Tow=(Gap>190.&&Gap<795.&&FMath::Abs(A.Lane)<122.)?.83:0.;
            bool Close=false;
            for(const auto& Other:C.Pack){
                if(&Other==&A||Other.Ended>0.)continue;
                const double Gap2=Other.Progress-A.Progress;
                if(FMath::Abs(Other.Lane-A.Lane)<65.&&Gap2>0.&&Gap2<675.){
                    if(Gap2>198.)Tow=1.;
                    if(Gap2<310.)Close=true;
                }
            }
            const bool Final=End-A.Progress<7500.+I*1875.;
            // Different preferred efforts, with no warping or changes to player speed.
            const bool Closing=Gap>425.&&Gap<1900.;
            const bool Attack=Final||Closing||Close||Gap>=1900.||FMath::Fmod(C.Time+I*5.4,16.+I*1.2)<(I==0?11.:8.7);
            const bool Narrow=A.Cut&&Meta.InFork(Here);
            const bool Thin99=Ramp99&&Ramp99->Arc-Here<2240.;
            const double Offset=(I%2?1.:-1.)*(Close?176.:(I<2?94.:122.))*(Narrow?.21:Thin99?.48:C.Course>=3?.58:1.);
            A.Lane+=FMath::Clamp(Offset-A.Lane,-128.*Dt,128.*Dt);
            LondonRide::Input In;
            In.sprint=Attack; In.pedal=A.Pace<Safe+15.;In.brake=A.Pace>Safe+45.;
            In.gradeDegrees=F.Rotation().Pitch;In.wet=Wet;In.draft=Tow;
            B.Drive.model99=((C.Chassis99+I+1)%ThamesCycles102::Count);
            B.Livery102=I%4;
            const double GroupPace=FMath::Lerp(1.,Life.Rig.Bike.Drive.SpeedScale99(),.9);
            const double Target102=(Attack?(18.88+.35*I+(Closing?.54:0.)):(13.8+.41*I))*GroupPace;
            In.target=FMath::Min(Target102,19.4*B.Drive.SpeedScale99());
            if(A.Man.Bike.Drive.reserve<.18&&!Final&&!Closing)In.sprint=false;
            if(!In.sprint&&Attack)In.target=14.5+.27*I;
            const double Previous=A.Pace;
            A.Pace=B.Drive.Advance(A.Pace*.01,Dt,In)*100.;
            if(A.Pace>Safe)A.Pace=FMath::Max(Safe,A.Pace-280.*Dt);
            B.bPedal=In.pedal;B.bBoost=In.sprint&&B.Drive.surge>.1;
            if(A.Surge>0.){
                A.Surge-=Dt;
                if(!In.brake&&!Narrow&&A.Air99<0.)A.Pace=FMath::Max(A.Pace,FMath::Min3(2680.,Safe,Previous+925.*Dt));
            }
            if(Narrow)
            {
                const double S=Meta.Offset(Here);
                if(S>=Meta.Toe-168.&&S<Meta.Lip)A.Pace=FMath::Min(1000.,Previous+348.*Dt);
                if(S>=Meta.Lip&&S<(Meta.Roof?Meta.Edge+910.:Meta.Lip+1000.))A.Pace=1000.;
                DynamicZ=S>=Meta.Toe-7.&&S<(Meta.Roof?Meta.Edge+1010.:Meta.Lip+1070.);
                if(DynamicZ&&S>=Meta.Lip)B.bPedal=false;
            }
            if(C.Fx.EMP99>0.&&!Narrow&&FMath::Abs(A.Progress-Ours)<3000.&&FVector::DistSquared2D(Feet,Ahead(0.))<FMath::Square(3000.))
                A.Pace=FMath::Min(A.Pace,FMath::Max(503.,Previous-1160.*Dt));
            const double Before99=A.Progress;
            A.Progress=C.Ahead98(A.Progress,.5*(Previous+A.Pace)*Dt,A.Cut,A.Ways);
            const double Step99=A.Progress-Before99;
            if(Strip99&&A.Air99<0.&&Here+Step99>=Strip99->Arc-Strip99->Radius)
                A.Surge=FMath::Max(A.Surge,Strip99->Branch?2.24:1.79);
            // Rivals crest the same ramp rather than riding through its deck.
            if(A.Air99>=0.)A.Air99+=Dt;
            if(Ramp99&&!Narrow&&A.Air99<0.&&Step99>0.){
                const double Offset99=Here+Step99-Ramp99->Arc;
                if(Offset99> -Ramp99->Radius){
                    B.Rise99=31.*FMath::Clamp(.5+.5*Offset99/Ramp99->Radius,0.,1.);
                    if(Here<Ramp99->Arc+Ramp99->Radius-20.&&Offset99>=Ramp99->Radius-20.&&A.Pace>=395.&&!In.brake){
                        FHitResult Cover99;
                        const auto Toe99=Ramp99->At+Ramp99->Dir*Ramp99->Radius;
                        if(TimingOnly104||!Ray(Toe99+FVector(0.,0.,160.),Toe99+FVector(0.,0.,345.),Cover99)){
                            A.Air99=Dt*FMath::Clamp((Offset99-Ramp99->Radius+20.)/Step99,0.,1.);
                            THAMES_EVENT96(Display,TEXT("R99 rival_jump id=%d course=%d arc=%.1f"),I,C.Course+1,Here*.01);
                        }
                    }
                }
            }
            if(A.Air99>=0.){
                B.Rise99=FMath::Max(0.,31.+448.*A.Air99-490.5*FMath::Square(A.Air99));
                if(B.Rise99<=0.)A.Air99=-1.;
                else B.bPedal=B.bBoost=false;
            }
            if(A.Progress>Ours)++C.Place;
            if(A.Progress>=End){A.Ended=C.Time;Hide();continue;}
            if(FMath::Abs(A.Progress-Ours)>7300.){Hide();continue;}
            Dir=Ahead(55.)-Ahead(-55.);
            const FVector Right=(FVector::UpVector^Dir).GetSafeNormal();
            Loc=Ahead(0.)+Right*A.Lane;
            if(A.Progress>Ours+172.&&A.Progress<Ours+840.&&FVector::Dist2D(Feet,Loc)<855.
                && FMath::Abs(Feet.Z-Loc.Z)<120.&& FMath::Abs((Feet-Loc)|Right)<150. && FMath::Abs(FRotator::NormalizeAxis(Dir.Rotation().Yaw-Life.Rig.Bike.Heading))<30.)
                C.Shelter=FMath::Max(C.Shelter,1.-(A.Progress-Ours-172.)/750.);
        }
        }
        const double Dist=FVector::DistSquared(Feet,Loc);
        if(Dist>FMath::Square(7000.)||Dist<FMath::Square(Ghost?175.:80.)||FVector::DistSquared2D(CameraPosition,Loc)<FMath::Square(253.)){
            Hide();continue;
        }
        FVector Ground=Loc;
        if(!DynamicZ)
        {
            if(!Floor(Loc,Ground)||FMath::Abs(Ground.Z-Loc.Z)>93.){Hide();continue;}
            double Slope=0.;
            if(!CycleClear(Ground,Dir.GetSafeNormal2D(),Slope,false))
            {
                // A narrow lane has priority over a cosmetic passing offset.
                Ground=C.Lane98(Life,A.Progress,A.Cut,A.Ways);
                FVector Centre;
                if(!Floor(Ground,Centre)||!CycleClear(Centre,Dir.GetSafeNormal2D(),Slope,false)){Hide();continue;}
                Ground=Centre;
            }
        }
        SetPacer(this,Life,A,I,Ghost);
        if(!A.Man.Body.IsValid()){Hide();continue;}
        A.Location=Ground;
        const FRotator Heading=Dir.Rotation();
        const double Swing=FMath::FindDeltaAngleDegrees(B.Heading,double(Heading.Yaw));
        B.Grade=Heading.Pitch;B.Heading=Heading.Yaw;B.Speed=A.Pace;
        const double Nose99=A.Air99>=0.?FMath::Clamp((448.-981.*A.Air99)*.021,-9.,10.):0.;
        B.Nose+=(Nose99-B.Nose)*(1.-FMath::Exp(-14.*Dt));
        B.Roll=FMath::Lerp(B.Roll,FMath::Clamp(Swing/FMath::Max(.005,Dt)*.38,-27.,27.),.16);
        B.Wheel=FMath::Fmod(B.Wheel+A.Pace*Dt/34.,1485.*2.*UE_DOUBLE_PI);
        if(B.bPedal)B.CrankAngle=FMath::Fmod(B.CrankAngle+A.Pace*Dt*.01*2.*UE_DOUBLE_PI/B.Drive.Development(),2.*UE_DOUBLE_PI);
        B.Support=A.Pace<9.?1.:0.;B.Effort=B.bPedal?1.:0.;
        if(auto* CameraPC=Cast<APlayerController>(GetController()))if(const auto* Cam=CameraPC->PlayerCameraManager.Get())
        {
            const double Angle=FMath::Clamp(double(Cam->GetFOVAngle()),14.,134.)*.5;
            const double Range=FVector::Distance(Cam->GetCameraLocation(),Ground+FVector(0,0,97.));
            A.Man.Whole.ProjectedDetail102(static_cast<float>(Range*FMath::Tan(FMath::DegreesToRadians(Angle))/.809784));
        }
        A.Visible=A.Man.Present(A.Man.Whole,Ground,float(B.Heading),float(A.Pace),float(Dt),0,0,false);
        B.Draw(this,Ground,true,A.Visible);
        static const bool Audit102=FParse::Param(FCommandLine::Get(),TEXT("THMeasure102"));
        if(Audit102&&A.Visible&&GFrameCounter%30==0){
            const auto& Outfit=A.Man.Whole;
            THAMES_EVENT96(Display,TEXT("TRICOT102 frame=%llu rider=%d preset=%d key=%08X match=%d cm=%.2f level=%d triangles=%d"),static_cast<unsigned long long>(GFrameCounter),I,Outfit.Last.Cast(),Outfit.Last.Key(),int(Outfit.WardrobeMatches()),FVector::Distance(Feet,Ground),A.Man.Body->GetPredictedLODLevel(),Outfit.Triangles());
        }
    }
}