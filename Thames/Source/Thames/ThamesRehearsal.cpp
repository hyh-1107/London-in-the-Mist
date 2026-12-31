#include "ThamesWalker.h"
#include "ThamesEvents96.h"
#include "ThamesHabitat104.h"
#include "ThamesPace99.h"
#include "ThamesMetro.h"
#include "ThamesBanks.h"
#include "ThamesReachAtlas.h"
#include "ThamesLocalGuide.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "Components/PoseableMeshComponent.h"
#include "ThamesStudioBind102.h"

namespace ThamesRehearsal102
{
    // Observations from the evaluated component, not just requested IK offsets.
    // In-memory for isolated checks only. No per-frame file IO in play.
    struct FContactRun
    {
        FString Log;
        bool bActive=false,bSurvey=false;
        TArray<uint8> Sample;
        void Open(){
            bSurvey=FParse::Param(FCommandLine::Get(),TEXT("THSeatCheck102"));
            Sample.Reset();
            if(bSurvey)Sample.Reserve(4800000);
            bActive=FParse::Param(FCommandLine::Get(),TEXT("THMeasure102"));
            if(!bActive)return;
            Log=TEXT("sec,frame,stage,pending,keyShown,keySelected,female,meshOk,visible,eye,preset,bike,mode,px,py,pz,yaw,phase,pace,run,shift,pitch,lean,seat,lift,contactErr,pinDrift,gripTarget,pedalTarget,crank,speed,support,handL,handR,cleatL,cleatR,onL,onR,ankleLx,ankleLy,ankleLz,ankleRx,ankleRy,ankleRz,headHeight,hipHeight,close,lips,emote,arm,op,air,hop,land,recovery,matching\n");
            Log.Reserve(1800000);
        }
        void Observe(double Sec,const FThamesFolio102& F,const FThamesSitter102& Selection,const FThamesRig& Player,const FVector& Feet,float Velocity,bool Air,int Hop,int Land,int Recovered){
            namespace J=ThamesStudio102;
            if(!bActive)return;
            const bool Studio=F.Open;
            const auto& R=Studio?F.Preview:Player;
            const auto& B=R.Bike;
            const auto& M=Studio?F.Model:R.bEye?R.Hands:R.Whole;
            auto* C=R.Body.Get();
            const auto& Goal=Studio?F.Look:Selection;
            const bool Ok=C&&C==M.Leader()&&C->GetNumComponentSpaceTransforms()==J::Count;
            const bool Ready=Ok&&C->IsVisible()&&M.Ready()&&C->GetNumBones()==J::Count;
            const bool Pedal=Ready&&B.Active&&(!Studio||F.Pose==3);
            FVector K[2]={};
            double Grip[2]={},Shoes[2]={},Hz=0.,Pz=0.;
            if(Ready){
                const auto& T=C->GetComponentSpaceTransforms();
                const auto* Bind=J::Rest(M.Last.Female());
                Hz=T[J::Head].GetLocation().Z;Pz=T[J::Pelvis].GetLocation().Z;
                if(bSurvey&&(GFrameCounter%4)==0&&Sample.Num()<40*1024*1024){
                    // This trace is local and opt-in. Capture the evaluated skin
                    // transforms, not intended targets or requested poses.
                    float Header[16+ThamesAtelier102::Fields]{
                        float(GFrameCounter),float(Sec),float(B.Drive.model99),float(B.Size102().SeatRise),
                        float(B.Drive.stand),float(B.Support),float(B.CrankAngle),float(B.Speed),
                        float(R.bEye),float(Pedal),float(Studio),float(F.Pose),float(M.Triangles()),
                        float(C->GetPredictedLODLevel()),float(R.Seat),float(B.Effort)};
                    for(int Jt=0;Jt<ThamesAtelier102::Fields;Jt++)Header[16+Jt]=float(M.Last[Jt]);
                    Sample.Append(reinterpret_cast<const uint8*>(Header),sizeof(Header));
                    for(int N=0;N<J::Count;N++){
                        const FVector O=T[N].TransformPosition(-Bind[N]);
                        const FVector X=T[N].TransformVector(FVector::ForwardVector);
                        const FVector Y=T[N].TransformVector(FVector::RightVector);
                        const FVector Z=T[N].TransformVector(FVector::UpVector);
                        const float C0[12]={float(X.X),float(X.Y),float(X.Z),float(Y.X),float(Y.Y),float(Y.Z),float(Z.X),float(Z.Y),float(Z.Z),float(O.X),float(O.Y),float(O.Z)};
                        Sample.Append(reinterpret_cast<const uint8*>(C0),sizeof(C0));
                    }
                }
                for(int i=0;i<2;i++){
                    const int Ankle=i?J::AnkleR:J::AnkleL, Palm=i?J::PalmR:J::PalmL, Sign=i?-1:1;
                    K[i]=C->GetComponentTransform().TransformPosition(T[Ankle].GetLocation());
                    if(Pedal){
                        const FVector Insole=T[Ankle].TransformPosition(FVector(0.,R.bWoman?10.51:11.38,-Bind[Ankle].Z-.86));
                        const FVector Handle=T[Palm].GetLocation();
                        Shoes[i]=FVector::Distance(Insole,B.Sole102(Sign));
                        Grip[i]=FVector::Distance(Handle,B.Bar102(Sign,R.bWoman,R.bEye).GetLocation());
                    }
                }
            }
            Log.Appendf(TEXT("%.5f,%llu,%d,%d,%08X,%08X,%d,%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,"),
                Sec,static_cast<unsigned long long>(GFrameCounter),int(Studio),int(Goal!=M.Last),M.Last.Key(),Goal.Key(),int(R.bWoman),int(Ok),int(Ready),int(R.bEye),M.Last.Cast(),int(Pedal),int(B.Drive.model99),Feet.X,Feet.Y,Feet.Z,double(R.LastYaw));
            Log.Appendf(TEXT("%.6f,%.3f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.5f,%.3f,%.4f,"),
                R.Phase,R.Drive,R.Run,R.Direction,R.TiltHead,R.Lean,R.Seat,R.Lift,R.FootGap,R.FootSlip,R.GripGap,R.CrankGap,B.CrankAngle,Pedal?B.Speed:double(Velocity),B.Support);
            Log.Appendf(TEXT("%.4f,%.4f,%.4f,%.4f,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%d,%d,%d\n"),
                Grip[0],Grip[1],Shoes[0],Shoes[1],int(R.Pinned[0]),int(R.Pinned[1]),K[0].X,K[0].Y,K[0].Z,K[1].X,K[1].Y,K[1].Z,Hz,Pz,R.Shut,R.OpenLip,R.Smile,R.Phone100,R.Opening,int(Air),Hop,Land,Recovered,!Ready?-1:int(M.WardrobeMatches()&&R.bEye==M.bView&&R.bWoman==M.Last.Female()));
        }
        bool Close(const FString& Dir){
            if(!bActive)return true;
            bActive=false;
            bool Saved=FFileHelper::SaveStringToFile(Log,*(Dir/TEXT("kinematic102.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            if(bSurvey)Saved=FFileHelper::SaveArrayToFile(Sample,*(Dir/TEXT("pose102.bin")))&&Saved;
            Sample.Empty();Log.Empty();return Saved;
        }
    };
    static FContactRun Contact;
}


// Development QA in the local game controller only. Files contain named keys,
// route points, observations and screenshot indices, never console commands.
bool AThamesWalker::BeginRehearsal()
{
    FString Path;
    if(!bBatch||!FParse::Value(FCommandLine::Get(),TEXT("THRehearse="),Path))return false;
    bRehearsal=true;bWaiting=false;
    bCamera=bFlying=bTour=bHelp=bAtlas=bStop=false;
    bKeyTest=bPanelTest=false;
    bInputBlocked=true;
    RunSeconds=900;
    // Most capture recipes expect a first-person starting frame. First-launch
    // acceptance must inspect the preference loaded before the title opens.
    if(!FParse::Param(FCommandLine::Get(),TEXT("THReadView104")))Options.bThird=false;
    if(!FFileHelper::LoadFileToStringArray(Cues,*Path)||Cues.IsEmpty())
    {
        UE_LOG(LogTemp,Error,TEXT("THAMES_CUE missing %s"),*Path);FinishTest(false);return true;
    }
    ThamesRehearsal102::Contact.Open();
    Rehearse(0);
    return true;
}
void AThamesWalker::Rehearse(float Delta)
{
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC||bWaiting)return;
    ThamesRehearsal102::Contact.Observe(CueAge,Folio102,Options.Profile102.Person,Life.Rig,Feet,LatchedSpeed,bInAir,Hops,Landings,Recoveries);
    CueAge+=Delta;
    while(Cue<Cues.Num())
    {
        TArray<FString> V;
        Cues[Cue].ParseIntoArrayWS(V);
        if(V.Num()<2||V[0].StartsWith(TEXT("#"))){++Cue;continue;}
        if(CueAge<FCString::Atod(*V[0]))break;
        const FString& Op=V[1];
        auto Read=[&](int I)->double{return V.IsValidIndex(I)?FCString::Atod(*V[I]):0.;};
        ++Cue;
        // Opt-in test driver. Walk the actual ground using the normal key path. No position,
        // speed, clipping or collision overrides. Failed gates are retained for later inspection.
        if(Op==TEXT("walk103")&&V.Num()>=10&&ThamesEvents96::Active()&&bBatch)
        {
            // name, local east / north / Z (m), radius (m), time limit, sprint, pitch
            struct FWalkTrial103
            {
                int32 Step=-1,Hit=0,Miss=0,Reset=0,Poll=0;
                double Age=0.,Near=1.e10,Travel=0.,High=-1.e10,Low=1.e10;
                FVector Start=FVector::ZeroVector,Last=FVector::ZeroVector;
                bool Key=false,Run=false;
            };
            static FWalkTrial103 Test;
            if(Test.Step!=Cue)
            {
                Test=FWalkTrial103{};
                Test.Step=Cue;Test.Start=Test.Last=Feet;
                Test.Miss=GroundMiss;Test.Hit=Blocked;Test.Reset=Recoveries;Test.Poll=GroundChecks;
            }
            const FVector Goal103(Read(4)*100.,Read(3)*100.,Read(5)*100.);
            const FVector Line103=Goal103-Feet;
            const double Dist=Line103.Size2D(),Radius=FMath::Clamp(Read(6)*100.,6.,186.);
            Test.Age+=Delta;
            Test.Travel+=FVector::Dist2D(Test.Last,Feet);
            Test.Last=Feet;Test.Near=FMath::Min(Test.Near,Dist);
            Test.High=FMath::Max(Test.High,Feet.Z);Test.Low=FMath::Min(Test.Low,Feet.Z);
            const bool Reached=Dist<=Radius,Timed=Test.Age>=Read(7);
            auto Control103=[&](const FKey& Key,bool Wanted,bool& Was){
                if(Wanted==Was)return;
                PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,Wanted?IE_Pressed:IE_Released,Wanted?1.f:0.f));
                Was=Wanted;
            };
            const double Aim=Line103.Rotation().Yaw;
            const double Err=FMath::Abs(FMath::FindDeltaAngleDegrees(Look.Yaw,Aim));
            const bool Go=!Reached&&!Timed&&!bInAir&&!Cycling()&&!bFlying&&Err<(Test.Key?59.:22.);
            Control103(EKeys::LeftShift,Go&&Read(8)>0.&&Dist>144.&&Err<25.,Test.Run);
            Control103(EKeys::W,Go,Test.Key);
            if(!Reached&&!Timed)
            {
                const double Step103=double(Delta);
                Look=FRotator(Look.Pitch+FMath::Clamp(Read(9)-Look.Pitch,-125.*Step103,125.*Step103),
                    FRotator::NormalizeAxis(Look.Yaw+FMath::Clamp(FMath::FindDeltaAngleDegrees(Look.Yaw,Aim),-224.*Step103,224.*Step103)),0.);
                --Cue;CueAge-=Delta;return;
            }
            const FString Record=FString::Printf(TEXT("%s,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f\n"),
                *V[2],int(Reached&&FMath::Abs(Line103.Z)<33.),Test.Age,Test.Start.Y*.01,Test.Start.X*.01,Test.Start.Z*.01,
                Feet.Y*.01,Feet.X*.01,Feet.Z*.01,Test.Travel*.01,Dist*.01,Test.Low*.01,Test.High*.01,Blocked-Test.Hit,GroundMiss-Test.Miss,
                Recoveries-Test.Reset,GroundChecks-Test.Poll,int(Timed),Read(3),Read(4),Read(5),Test.Near*.01);
            if(!FFileHelper::SaveStringToFile(Record,*(RecordPath/TEXT("walk103.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
                &IFileManager::Get(),FILEWRITE_Append)){FinishTest(false);return;}
        }
        else if(Op==TEXT("sty102")&&ThamesRehearsal102::Contact.bActive){
            if(!Folio102.Open||V.Num()<4||(V.Num()%2)!=0){FinishTest(false);return;}
            for(int I=2;I<V.Num();I+=2){
                const int Fld=int(Read(I)),Choice=int(Read(I+1));
                if(Fld<0||Fld>=ThamesAtelier102::Fields||Choice<ThamesAtelier102::Min(Fld)||Choice>ThamesAtelier102::Max(Fld)){
                    THAMES_EVENT96(Warning,TEXT("C102 invalid dial %d, value %d"),Fld,Choice);
                    FinishTest(false);return;
                }
                Folio102.Apply(Fld,Choice);
            }
            THAMES_EVENT96(Display,TEXT("C102 applied dials key=%08X sex=%d first=%d last=%d"),Folio102.Look.Key(),int(Folio102.Look.Female()),int(Read(2)),int(Read(V.Num()-1)));
        }
        else if(Op==TEXT("race")&&V.Num()>=4&&ThamesEvents96::Active())
        {
            // Only an observation point. Input, terrain, streaming and the race
            // clock continue as normal while the cue clock waits for a gate.
            const auto& C=Ride96;
            const int Stage=int(Read(2));
            const double Dist=Read(3);
            const int Mask=V.Num()>4?int(Read(4)):0;
            const int Flags=int(C.Fx.OnDeck)+int(C.Fx.TookOff)*2+int(C.Fx.Touched)*4+int(C.Fx.PassedCut)*8+int(bInAir)*16+int(C.Fx.Pocket!=ThamesCircuit96::EGift98::Strip)*32;
            const double Deadline=V.Num()>5?FMath::Clamp(Read(5),2.,875.):125.;
            const bool Match=(Stage<0||int(C.Phase)==Stage)&&(Dist<0.||(C.Arc+C.Lap*C.Length)*.01>=Dist)&&((Mask&Flags)==Mask);
            if(!Match)
            {
                RailAwait+=Delta;
                if(RailAwait>Deadline||(!C.Active()&&RailAwait>3.))
                {
                    THAMES_EVENT96(Error,TEXT("RIBBON98 timeout cue=%d phase=%d s=%.2f pass=%d flags=%d feet=%s"),Cue,int(C.Phase),C.Arc*.01,C.Passed,Flags,*Feet.ToString());
                    FinishTest(false);return;
                }
                --Cue;CueAge-=Delta;return;
            }
            THAMES_EVENT96(Display,TEXT("RIBBON98 observed cue=%d course=%d t=%.3f s=%.2f phase=%d gate=%d lap=%d flags=%d feet=%s blocked=%d"),Cue,C.Course+1,C.Time,C.Arc*.01,int(C.Phase),C.Passed,C.Lap+1,Flags,*Feet.ToString(),Blocked);
            RailAwait=0.;
        }
        else if(Op==TEXT("train")&&V.Num()>=4)
        {
            // Rehearsals only. Observe the actual service state without advancing its clock.
            bool Matched=Metro.IsValid()&&Metro->Ready;
            if(Matched)
            {
                const int32 State[]={int32(Metro->Step),int32(Metro->Run),Metro->Hub,Metro->Stop,Metro->Direction+1,int32(Metro->Seated)};
                for(int i=2;i<8&&i<V.Num();++i)if(Read(i)>=0.&&int32(Read(i))!=State[i-2])Matched=false;
            }
            if(!Matched)
            {
                RailAwait+=Delta;
                if(RailAwait>110.||!Metro||Metro->Failed)
                {
                    THAMES_EVENT96(Error,TEXT("THAMES_METRO timeout cue=%d %s"),Cue,Metro?*Metro->Data():TEXT("no driver"));
                    FinishTest(false);return;
                }
                --Cue;CueAge-=Delta;return;
            }
            RailAwait=0.;
        }
        else if((Op==TEXT("benchload")||Op==TEXT("benchcheck"))&&V.Num()==3&&FParse::Param(FCommandLine::Get(),TEXT("THTravellerCheck")))
        {
            const bool Relocate=Op==TEXT("benchload");
            AuditBench(int32(Read(2)),Relocate);
            if(Relocate)return;
        }
        else if(Op==TEXT("service100")&&V.Num()==4&&FParse::Param(FCommandLine::Get(),TEXT("THAir100")))
        {
            // Only place the observation point, while in flight. Never edit service
            // position, velocity, visibility, contact flags or the jump clock.
            int32 S=int32(Read(2));
            if(!Life.Runs95.IsValidIndex(S)){FinishTest(false);return;}
            const auto& R=Life.Runs95[S];
            const auto Observation104=Life.ObserveService104(S);
            const FVector Top=Observation104.GetLocation()+FVector(0,0,Read(3));
            Look=Observation104.GetUnitAxis(EAxis::Y).Rotation();Look.Pitch=-16.;
            if(!bFlying||!R.bShowing||FVector::DistSquared2D(Top,Feet)>FMath::Square(3500.)){
                bFlying=true;bCamera=bTour=bAtlas=bHelp=bStop=false;
                Preload(Top,false);return;
            }
            Feet=Top;Speed=FVector::ZeroVector;
            AirNote100(TEXT("observe_service"));
        }
        else if(Op==TEXT("aloft")&&V.Num()>=7&&FParse::Param(FCommandLine::Get(),TEXT("THCycleCheck")))
        {
            Look=FRotator(Read(5),Read(4),0.);bFlying=true;bCamera=bTour=bAtlas=bHelp=bStop=false;
            Preload(FVector(Read(2),Read(3),Read(6)),false);WarmRooftops();return;
        }
        else if(Op==TEXT("watch104")&&V.Num()>=8&&bFlying&&Life.Habitat104&&Life.Habitat104->bStudy&&ThamesEvents96::Active())
        {
            // Frame a moving animal only after its genuine render instance was
            // streamed. No implicit spawning or writes to its clock, pose, or AI.
            int32 Found=INDEX_NONE;
            const int32 Pick=int32(Read(2));
            double Best=FMath::Square(3600.);
            FTransform Instance=FTransform::Identity;
            for(int I=Life.Habitat104->First;I>=0&&I<Life.Companies.Num();++I){
                const auto& C=Life.Companies[I];
                if(!C.Group.IsValid()||C.Last.Num()!=C.Previous.Num())continue;
                for(int J=0;J<C.Last.Num();J++){
                    const int32 Token=C.Last[J]-4000000;
                    if(Token<0||(Token%32)!=0)continue;
                    const int Id=Token/32;
                    const bool Dog=Id>=Life.Habitat104->Animals.Num();
                    if(Pick<0?!Dog:(Dog||Id!=Pick))continue;
                    const double D=FVector::DistSquared(C.Previous[J].GetLocation(),Feet);
                    if(D<Best){Best=D;Found=Id;Instance=C.Previous[J];}
                }
            }
            if(Found>=0){
                const FVector FieldEye104=Instance.GetLocation()+FRotator(0,Read(3),0).RotateVector(FVector(Read(4),0.,Read(5)));
                const FVector Target=Instance.GetLocation()+FVector::UpVector*Read(6);
                Feet=FieldEye104-FVector::UpVector*161.;Look=(Target-FieldEye104).Rotation();
                Options.bThird=false;Speed=FVector::ZeroVector;Lift=0.;
                GoalFov=Fov=Read(7);
                THAMES_EVENT96(Display,TEXT("WATCH104 key=%d camera=%s target=%s fov=%.1f"),Found,*FieldEye104.ToString(),*Target.ToString(),double(Fov));
            }else THAMES_EVENT96(Display,TEXT("WATCH104 missed=%d"),Pick);
        }
        else if(Op==TEXT("coach104")&&V.Num()>=6&&Life.bDetail104&&ThamesEvents96::Active())
        {
            // Observe an already driving vehicle. Never reposition, freeze,
            // respeed or enable a public service for a picture.
            const int32 Deck=int32(Read(2));
            double Best=FMath::Square(15300.);
            int32 Service=INDEX_NONE;
            for(int32 I:Life.TrafficView104){
                const auto& Run=Life.Runs95[I];
                if(!Run.bShowing||Run.DeckKey104<1040||(Deck>=1040&&Deck!=Run.DeckKey104))continue;
                const double D=FVector::DistSquared2D(Run.Body.GetLocation(),Feet);
                if(D<Best){Service=I;Best=D;}
            }
            if(Service>=0){
                const auto& Run=Life.Runs95[Service];
                const FVector Axis=Run.Body.GetUnitAxis(EAxis::Y);
                const FVector Side=Run.Body.GetUnitAxis(EAxis::X);
                const bool Bus=Run.DeckKey104==1048;
                const FVector Centre=Run.Body.GetLocation();
                bFlying=true;bCamera=bTour=bAtlas=bHelp=bStop=false;
                Options.bThird=false;
                Feet=Centre+Axis*(Read(3)*(Bus?1.93:1.))+Side*(Read(4)*(Bus?1.55:1.))+FVector::UpVector*Read(5);
                Speed=FVector::ZeroVector;Lift=0.;
                Look=(Centre+Axis*Run.Speed*.102+FVector::UpVector*(Bus?211.:88.)-(Feet+FVector::UpVector*161.)).Rotation();
                GoalFov=Fov=V.Num()>6?float(Read(6)):59.f;
                THAMES_EVENT96(Display,TEXT("COACH104 service=%d deck=%d pose=%s at=%s speed=%.2f"),Service,Run.DeckKey104,*Centre.ToString(),*Feet.ToString(),Run.Speed);
            }else THAMES_EVENT96(Display,TEXT("COACH104 no service in reach wanted=%d"),Deck);
        }
        else if(Op==TEXT("at")&&V.Num()>=6)
        {
            bCamera=bFlying=bTour=bHelp=bAtlas=bStop=false;
            Look=FRotator(Read(6),Read(5),0.);
            GoalFov=Fov=76;
            Preload(FVector(Read(2),Read(3),Read(4)),true);
            UE_LOG(LogTemp,Display,TEXT("THAMES_CUE walk %d xyz=%s yaw=%.1f"),Cue,*Feet.ToString(),Look.Yaw);
            return;
        }
        else if((Op==TEXT("down")||Op==TEXT("up"))&&V.Num()==3)
        {
            const bool Held=Op==TEXT("down");
            FKey K{FName(*V[2])};
            if(!K.IsValid()){UE_LOG(LogTemp,Error,TEXT("THAMES_CUE bad key %s"),*V[2]);FinishTest(false);return;}
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Held?IE_Pressed:IE_Released,Held?1.f:0.f));
        }
        else if(Op==TEXT("hit")&&V.Num()==3)
        {
            int32 A=int32(Read(2));
            bool Found=false;
            for(auto& Box:UI.Hot)if(Box.Action==A&&UI.At(Box.Box.GetCenter())==A){Found=true;break;}
            THAMES_EVENT96(Display,TEXT("THAMES_MOUSE id=%d found=%d title=%d help=%d atlas=%d card=%d"),A,int(Found),int(UI.bTitle),int(bHelp),int(bAtlas),UI.Selected);
            if(Found)UI.Deferred=A;
        }
        else if(Op==TEXT("lookup")&&V.Num()==3&&bAtlas)
        {
            UI.Query=V[2];UI.Category=0;UI.bCollapsed=false;UI.Selected=INDEX_NONE;IndexPlaces();
            UE_LOG(LogTemp,Display,TEXT("THAMES_LOOKUP hits=%d"),UI.Search.Num());
        }
        else if(Op==TEXT("reach")&&V.Num()>=3)
        {
            // Runs only inside -SurveyTest rehearsals, never during an interactive walk.
            if(!UI.bReach||!ReachAtlas||!HighStreet){FinishTest(false);return;}
            // Opt-in release checks. Do not change the established reach.csv schema.
            if(FParse::Param(FCommandLine::Get(),TEXT("THVisitAudit")))
            {
                int32 ID=INDEX_NONE; double Closest=1.e30;
                for(int32 Index=0;Index<Life.Shops.Num();++Index)
                {
                    const double Sq=FVector::DistSquared(Feet,Life.Shops[Index].Threshold.GetLocation());
                    if(Sq<Closest){Closest=Sq;ID=Index;}
                }
                const bool Found=Life.Shops.IsValidIndex(ID);
                const FString Record=FString::Printf(TEXT("%s,%.3f,%d,%d,%d,%d,%d,%d,%d,%.4f,%d,%d,%d,%.2f,%d,%d\n"),
                    *V[2],CueAge,int(Options.bThird),int(bCamera),int(bFlying),int(bStop),int(bTour),int(bAtlas),ID,
                    Found?float(Life.Shops[ID].Amount):0.f,int(Found&&Life.Shops[ID].bOpen),Hops,Landings,ArcTop,Recoveries,Options.Weather);
                if(!FFileHelper::SaveStringToFile(Record,*(RecordPath/TEXT("actions.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
                    &IFileManager::Get(),FILEWRITE_Append)){FinishTest(false);return;}
            }
            if(FParse::Param(FCommandLine::Get(),TEXT("THCycleCheck")))
            {
                const auto& B=Life.Rig.Bike;
                MotionCheck105(V[2]);
                const auto Gauge=LondonRide::Gauge99(B.Drive.gear,B.Speed*.01,B.Drive.cadence,B.bPedal,bInAir,B.Drive.GearScale99());
                THAMES_EVENT96(Display,TEXT("R99 photo=%s bike=%d air=%d stage=%d speed=%.2f actual=%.2f gear=%d reserve=%.4f rpm=%.2f lamps=%d signal=%d fov=%.2f ways=%u shift=%.2f turbo=%.3f wing=%d"),
                    *V[2],int(Cycling()),int(bInAir),int(Ride96.Phase),B.Speed*.036,LatchedSpeed*.036,B.Drive.gear,B.Drive.reserve,Gauge.rpm,Gauge.n,Gauge.shift,Fov,Ride96.Fx.Ways,B.Drive.manualLeft,Ride96.Fx.Nitro,int(Ride96.Fx.Soaring));
                if(FParse::Param(FCommandLine::Get(),TEXT("THMeasure102"))){
                    const auto& Actor102=Life.Rig;
                    const FVector QPos102=Life.Deck.InverseTransformPosition(Feet);
                    THAMES_EVENT96(Display,TEXT("STATE102 photo=%s board=%d place=%d pier=%d depart=%d docked=%d rate=%.1f metre=%.2f deck=%.1f,%.1f,%.1f sit=%.2f mobile=%.2f shade=%.2f"),
                        *V[2],int(AboardMode),int(NearbyRide()),int(Life.bAlongside),int(Life.bSailing),int(Life.bArrived),double(Life.SeaRate),double(Life.UnderWay)*.01,
                        QPos102.X,QPos102.Y,QPos102.Z,double(RestWeight),double(Actor102.Phone100),double(Actor102.Opening));
                }
                const FString Tricks=FString::Printf(TEXT("%s,%.3f,%d,%.3f,%.3f,%.3f,%d,%.3f,%.3f,%.3f,%d,%d,%.3f\n"),
                    *V[2],CueAge,0,0.,B.Nose,B.AirTrim102,B.TricksLanded102,Feet.Z,double(AirAge),double(Lift),Hops,Landings,double(Look.Yaw));
                if(!FFileHelper::SaveStringToFile(Tricks,*(RecordPath/TEXT("tricks.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append)){FinishTest(false);return;}
                const FString Motion=FString::Printf(TEXT("%s,%.3f,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%d,%d,%d\n"),
                    *V[2],CueAge,int(Cycling()),int(bFlying),int(bRoofWalk),int(Options.bThird),int(bInAir),Feet.X,Feet.Y,Feet.Z,
                    LatchedSpeed,B.Speed,B.Steer,B.Heading,B.Roll,B.Wheel,B.CrankAngle,int(B.bBrake),int(B.bPedal),int(bUmbrellaOpen),int(Life.bTravellerShown),Blocked,Recoveries);
                if(!FFileHelper::SaveStringToFile(Motion,*(RecordPath/TEXT("cycle.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append)){FinishTest(false);return;}
            }
            if(FParse::Param(FCommandLine::Get(),TEXT("THRigCheck")))
            {
                const FString RigLine=FString::Printf(TEXT("%s,%.4f,%s\n"),*V[2],CueAge,*Life.Rig.Sample());
                if(!FFileHelper::SaveStringToFile(RigLine,*(RecordPath/TEXT("rig.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append)){FinishTest(false);return;}
            }
            if(FParse::Param(FCommandLine::Get(),TEXT("THTravellerCheck")))
            {
                const FString State=FString::Printf(TEXT("%s,%.3f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n"),
                    *V[2],CueAge,Fov,Options.WalkFov,LatchedSpeed,Feet.X,Feet.Y,Feet.Z,CameraPosition.Z,
                    int(Options.bThird),int(Life.TravellerReady()),int(Life.TravellerLook),int(Life.bTravellerShown),
                    int(bUmbrellaOpen),int(bShelter),FindBench(),BenchIndex,int(bFlying),int(bAtlas),int(RidingMetro()),
                    int(GroundMiss),int(Recoveries));
                if(!FFileHelper::SaveStringToFile(State,*(RecordPath/TEXT("traveller.csv")),
                    FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append)){FinishTest(false);return;}
            }
            if(Metro&&FParse::Param(FCommandLine::Get(),TEXT("THRailCheck")))
            {
                const FString Rail=FString::Printf(TEXT("%s,%.3f,%s\n"),*V[2],CueAge,*Metro->Data());
                if(!FFileHelper::SaveStringToFile(Rail,*(RecordPath/TEXT("metro.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
                    &IFileManager::Get(),FILEWRITE_Append)){FinishTest(false);return;}
            }
            const auto Pt=UI.Point(ThamesPlan::Screen(Feet));
            const int Count=ThamesLocalGuide::Total(Life.Shops.Num(),true);
            const FString Row=FString::Printf(TEXT("%s,%.2f,%.2f,%.2f,%.2f,%d,%d,%d,%d,%d,%d,%d,%.6f,%.3f,%.3f,%d,%d,%d,%d,%d,%d,%d,%.3f,%d,%d,%d\n"),
                *V[2],CueAge,Feet.Y*.01,Feet.X*.01,Feet.Z*.01,int(ThamesBanks::Contains(Feet)),int(ThamesBanks::Contains(Feet,true)),
                int(bFlying),int(bInAir),int(bAtlas),int(UI.bFitReach),UI.Selected,UI.Zoom,Pt.X,Pt.Y,Count,UI.Search.Num(),
                ReachAtlas->Cached(),ReachAtlas->Pending(),ReachAtlas->Failed(),int(ThamesBanks::SelfCheck()),int(UI.bMini),
                ThamesBanks::EdgeDistanceCM(Feet)*.01,Hops,Landings,Recoveries);
            if(!FFileHelper::SaveStringToFile(Row,*(RecordPath/TEXT("reach.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
                &IFileManager::Get(),FILEWRITE_Append)){FinishTest(false);return;}
        }
        else if(Op==TEXT("walkup")&&V.Num()>=3)
        {
            const auto Mark=FString::Printf(TEXT("%s,%.3f,%d,%d,%d,%d,%u,%.1f,%.1f,%.1f,%d,%d\n"),*V[2],CueAge,
                AtWalkUp98(),WalkFocus98,int(bWalkMenu98),Flavour98,WalkMarks98,Feet.X,Feet.Y,Feet.Z,int(bWaiting),int(bLegends));
            if(!FFileHelper::SaveStringToFile(Mark,*(RecordPath/TEXT("walkup.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append)){FinishTest(false);return;}
        }
        else if(Op==TEXT("reachto")&&UI.bReach)
        {
            const int32 Index=int32(Read(2));
            if(Index<0||Index>=ThamesLocalGuide::NewCount){FinishTest(false);return;}
            GoToLocation(PC,Index);return;
        }
        else if(Op==TEXT("face"))Look=FRotator(Read(3),Read(2),0.);
        else if(Op==TEXT("inspect")&&V.Num()>=7)
        {
            // QA only. Centre a real third-person view on a measured height above the feet.
            LensDistance=FMath::Clamp(Read(2),0.,1300.);
            LensHeight=FMath::Clamp(Read(3),0.,230.);
            Look=FRotator(Read(5),Read(4),0.);
            Fov=GoalFov=FMath::Clamp<float>(Read(6),17.,100.);
        }
        else if(Op==TEXT("shot"))
        {
            if(FScreenshotRequest::IsScreenshotRequested()){--Cue;return;}
            FScreenshotRequest::RequestScreenshot(RecordPath/FString::Printf(TEXT("W1_C%04d.png"),int32(Read(2))),Read(3)!=0,false);
        }
        else if(Op==TEXT("log")&&V.Num()>2)
        {
            UE_LOG(LogTemp,Display,TEXT("THAMES_POINT %s t=%.3f feet=%s third=%d air=%d lift=%.1f apex=%.2f jumps=%d land=%d ceiling=%d recovered=%d blocked=%d flight=%d tour=%d stopped=%d"),
                   *V[2],CueAge,*Feet.ToString(),Options.bThird,bInAir,Lift,ArcTop,Hops,Landings,Bonks,Recoveries,Blocked,bFlying,bTour,bStop);
            UE_LOG(LogTemp,Display,TEXT("THAMES_LOCAL %s prompt=%d door=%.3f opening=%d birds=%d startled=%d"),*V[2],AtDoor(),Life.OpenAmount,Life.bOpen,Life.Flock.Num(),Life.Startled);
            if(!Life.Shops.IsEmpty())
            {
                int32 Near=0;
                double Best=1.e24;
                for(int32 N=0;N<Life.Shops.Num();++N)
                {
                    const double D=FVector::DistSquared(Feet,Life.Shops[N].Threshold.GetLocation());
                    if(D<Best){Near=N;Best=D;}
                }
                const auto& Sh=Life.Shops[Near];
                const FVector D=Sh.Threshold.InverseTransformPosition(Feet);
                UE_LOG(LogTemp,Display,TEXT("THAMES_UNIT %s shop=%d x=%.1f y=%.1f z=%.1f yaw=%.1f target=%d progress=%.3f requested=%d"),*V[2],Near,D.X,D.Y,D.Z,Look.Yaw,Life.DoorFacing(Feet,Look.Vector()),Sh.Amount,Sh.bOpen);
            }
            UE_LOG(LogTemp,Display,TEXT("THAMES_SLIDERS %s widths_cm=%.1f/%.1f/%.1f"),*V[2],2.*Life.Concourse.Pairs[0].Displacement(),2.*Life.Concourse.Pairs[1].Displacement(),2.*Life.Concourse.Pairs[2].Displacement());
            UE_LOG(LogTemp,Display,TEXT("THAMES_RIDE %s visit=%d offer=%d pods=%d rate=%.0f orbit=%.1f deck=%s sea=%d secured=%d plate=%.2f course=%.2f yaw=%.2f"),*V[2],int32(AboardMode),int32(NearbyRide()),Life.Pods.Num(),AboardMode==EVisit::Eye?Life.WheelRate:Life.SeaRate,Revolved,*DeckPoint.ToString(),Life.bSailing,Life.bArrived,Life.Gangway,Life.UnderWay*.01,Look.Yaw);
        }
        else if(Op==TEXT("end"))
        {
            if(FScreenshotRequest::IsScreenshotRequested()){--Cue;return;}
            FinishTest(ThamesRehearsal102::Contact.Close(RecordPath)&&!bInAir&&!bFlying&&GroundMiss==0&&Hops==Landings+Recoveries);return;
        }
        else{UE_LOG(LogTemp,Error,TEXT("THAMES_CUE invalid %d"),Cue);FinishTest(false);return;}
    }
    if(CueAge>RunSeconds||Cue>=Cues.Num())FinishTest(false);
}
