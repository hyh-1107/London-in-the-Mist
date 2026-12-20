#include "ThamesWalker.h"
#include "ThamesKensington.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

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
    RunSeconds=900;Options.bThird=false;
    if(!FFileHelper::LoadFileToStringArray(Cues,*Path)||Cues.IsEmpty())
    {
        UE_LOG(LogTemp,Error,TEXT("THAMES_CUE missing %s"),*Path);FinishTest(false);return true;
    }
    Rehearse(0);
    return true;
}
void AThamesWalker::Rehearse(float Delta)
{
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC||bWaiting)return;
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
        if(Op==TEXT("at")&&V.Num()>=6)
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
            UE_LOG(LogTemp,Display,TEXT("THAMES_MOUSE id=%d found=%d title=%d help=%d atlas=%d card=%d"),A,int(Found),int(UI.bTitle),int(bHelp),int(bAtlas),UI.Selected);
            if(Found)UI.Deferred=A;
        }
        else if(Op==TEXT("lookup")&&V.Num()==3&&bAtlas)
        {
            UI.Query=V[2];UI.Category=0;UI.bCollapsed=false;UI.Selected=INDEX_NONE;IndexPlaces();
            UE_LOG(LogTemp,Display,TEXT("THAMES_LOOKUP hits=%d"),UI.Search.Num());
        }
        else if(Op==TEXT("face"))Look=FRotator(Read(3),Read(2),0.);
        else if(Op==TEXT("inspect")&&V.Num()>=7)
        {
            // QA only. Centre a real third-person view on a measured height above the feet.
            LensDistance=FMath::Clamp(Read(2),0.,500.);
            LensHeight=FMath::Clamp(Read(3),0.,230.);
            Look=FRotator(Read(5),Read(4),0.);
            Fov=GoalFov=FMath::Clamp<float>(Read(6),17.,100.);
        }
        else if(Op==TEXT("body")&&V.Num()==3)
        {
            const auto* Person=Life.Avatar.Get();
            const bool Visible=Person&&Person->IsVisible();
            const auto& Pose=Life.PlayerGait;
            const bool First=Visible&&Pose.First&&Person->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
            // A Tube transfer must clear the slide even when triggered mid-glide.
            const auto Arrived=[&](const ThamesTube::FStop& Stop,bool West)
            {
                return First&&Kensington&&!bWaiting&&!bTubeTransfer&&Kensington->Ready&&
                    Kensington->HasCellResources()==West&&
                    FVector::Dist(Feet,FVector(Stop.X,Stop.Y,Stop.Z))<28.04&&
                    TubeDestination()==(West?&ThamesTube::Westminster:&ThamesTube::SouthKensington)&&
                    !Slide.Active&&Slide.Blend==0.&&Slide.DownhillCm==0.&&SlideHeading.IsNearlyZero()&&
                    LatchedSpeed<1.f&&Pose.Weight<.05f&&Pose.Slide==0.f;
            };
            const bool Pass=(V[2]==TEXT("gate")&&Arrived(ThamesTube::Westminster,false))||
                (V[2]==TEXT("island")&&Arrived(ThamesTube::SouthKensington,true))||
                (V[2]==TEXT("hidden")&&!Visible)||
                (V[2]==TEXT("third")&&Visible&&!Pose.First&&Options.bThird)||
                (V[2]==TEXT("idle")&&First&&Pose.Weight<.05f)||
                (V[2]==TEXT("walking")&&First&&Pose.Weight>.5f&&Pose.Run<.1f)||
                (V[2]==TEXT("running")&&First&&Pose.Run>.85f&&LatchedSpeed>350)||
                (V[2]==TEXT("stride")&&First&&!Slide.Active&&LatchedSpeed>140&&LatchedSpeed<180)||
                (V[2]==TEXT("slide")&&First&&Slide.Active&&Pose.Slide>.95f&&!Pose.Contact&&LatchedSpeed>120)||
                (V[2]==TEXT("thirdslide")&&Visible&&Options.bThird&&Slide.Active&&Pose.Slide>.95f)||
                (V[2]==TEXT("recovered")&&First&&!Slide.Active&&Slide.Blend==0.)||
                (V[2]==TEXT("air")&&First&&bInAir&&!Slide.Active&&!Pose.Contact);
            if(BodyChecks.IsEmpty())BodyChecks=TEXT("s,expected,pass,visible,speed_cm_s,phase,weight,run,lift_cm,air,slide,active,eye_cm\n");
            BodyChecks+=FString::Printf(TEXT("%.4f,%s,%d,%d,%.2f,%.5f,%.4f,%.4f,%.3f,%d,%.4f,%d,%.2f\n"),
                CueAge,*V[2],int(Pass),int(Visible),LatchedSpeed,Pose.Phase,Pose.Weight,Pose.Run,Pose.LiftCm(),int(bInAir),Pose.Slide,int(Slide.Active),CameraPosition.Z-Feet.Z);
            UE_LOG(LogTemp,Display,TEXT("THAMES_BODY %s pass=%d visible=%d phase=%.4f weight=%.3f"),
                *V[2],Pass,Visible,Pose.Phase,Pose.Weight);
            if(!Pass){FinishTest(false);return;}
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
            FinishTest(!bInAir&&!bFlying&&GroundMiss==0&&Hops==Landings+Recoveries);return;
        }
        else{UE_LOG(LogTemp,Error,TEXT("THAMES_CUE invalid %d"),Cue);FinishTest(false);return;}
    }
    if(CueAge>RunSeconds||Cue>=Cues.Num())FinishTest(false);
}
