#include "ThamesWalker.h"
#include "ThamesKensington.h"
#include "ThamesWalkPacing.h"
#include "ThamesMeshProbe.h"
#include "ThamesSound.h"
#include "ThamesAtlas.h"
#include "InputKeyEventArgs.h"
#include "InputCoreTypes.h"
#include "ThamesDistrict.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "HAL/IConsoleManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/FileManager.h"
#include "ProfilingDebugging/MiscTrace.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"

void AThamesWalker::BootTest()
{
    const TCHAR* Arg=FCommandLine::Get();
    int32 DefaultLens=0;
    FParse::Value(Arg,TEXT("THCam="),DefaultLens);
    if(!bBatch)
    {
        if(DefaultLens>0)TeleportLens(DefaultLens,true);
        return;
    }
    bNoHud=!FParse::Param(Arg,TEXT("THInterface"));
    bKeyTest=FParse::Param(Arg,TEXT("THKeys"));
    bPanelTest=FParse::Param(Arg,TEXT("THPanelQA"));
    if(bPanelTest){bKeyTest=false;RunSeconds=65;}
    bPlaceTest=FParse::Param(Arg,TEXT("THStops"));
    bTestStats=FParse::Param(Arg,TEXT("THUnit"));
    bStats=FParse::Param(Arg,TEXT("THStats"));
    bHelp=FParse::Param(Arg,TEXT("THShowHelp"));
    bGroundAudit=FParse::Param(Arg,TEXT("THAudit"));
    bSpin=FParse::Param(Arg,TEXT("THTurns"));
    bAutoWalk=FParse::Param(Arg,TEXT("THFreeWalk"));
    double StartAt=0;
    int TestRoute=0;
    FParse::Value(Arg,TEXT("THSeconds="),RunSeconds);
    FParse::Value(Arg,TEXT("THWarm="),WarmSeconds);
    FParse::Value(Arg,TEXT("THSettle="),CaptureSettle);
    FParse::Value(Arg,TEXT("THAt="),StartAt);
    FParse::Value(Arg,TEXT("THRoute="),TestRoute);
    FParse::Value(Arg,TEXT("THVelocity="),PathSpeed);
    FParse::Value(Arg,TEXT("THMetres="),MaxTravel);
    FParse::Value(Arg,TEXT("THInterval="),SpinInterval);
    FParse::Value(Arg,TEXT("THFrames="),MovieLength);
    FParse::Value(Arg,TEXT("THFps="),MovieFps);
    FParse::Value(Arg,TEXT("THBack="),BackAt);
    FString Channels;
    if(FParse::Value(Arg,TEXT("THProfile="),Channels))
    {
        if(auto* PC=Cast<APlayerController>(Controller))
        {
            Channels.ReplaceInline(TEXT("+"),TEXT(","));
            PC->ConsoleCommand(FString::Printf(TEXT("Trace.File %s/Thames.utrace %s"),*RecordPath,*Channels));
        }
    }
    if(MovieLength>0)
    {
        bMovie=true;MovieFps=FMath::Clamp(MovieFps,12.,120.);
        FApp::SetFixedDeltaTime(1./MovieFps);FApp::SetUseFixedTimeStep(true);
    }
    if(RecordPath.IsEmpty())RecordPath=FPaths::ProjectSavedDir()/TEXT("SurveyTrial");
    IFileManager::Get().MakeDirectory(*RecordPath,true);
    FString MeshMode;
    if(FParse::Value(Arg,TEXT("THMeshProbe="),MeshMode))
    {
        MeshProbe=MakeShared<FThamesMeshProbe>();
        if(!bStagedStreaming||WalkProbeRadius||TestRoute!=11||!MeshProbe->Init(MeshMode,RecordPath))
        {
            MeshProbe.Reset();FinishTest(false);return;
        }
        FCoreDelegates::OnBeginFrame.AddSP(MeshProbe.ToSharedRef(),&FThamesMeshProbe::FrameBegin);
        FCoreDelegates::OnEndFrame.AddSP(MeshProbe.ToSharedRef(),&FThamesMeshProbe::FrameEnd);
    }
    if(BeginRehearsal())return;
    FString Requests;
    if(FParse::Value(Arg,TEXT("THShots="),Requests))
    {
        TArray<FString> Shots;
        Requests.ParseIntoArray(Shots,TEXT("+"),true);
        for(auto& Req:Shots)
        {
            FString Sky,Id;
            if(Req.Split(TEXT("."),&Sky,&Id))
            {
                Frames.Emplace(FMath::Clamp(FCString::Atoi(*Sky),1,6),FMath::Clamp(FCString::Atoi(*Id),1,Survey.Lenses.Num()));
            }
        }
    }
    // Extra street-height audit views live outside the original lens table.
    // The same file can be used on the baseline and on every revision.
    FString SightFile;
    if(FParse::Value(Arg,TEXT("THVantage="),SightFile))
    {
        TArray<FString> Lines;
        if(!FFileHelper::LoadFileToStringArray(Lines,*SightFile)){FinishTest(false);return;}
        Frames.Reset();
        for(const FString& Row:Lines)
        {
            if(Row.IsEmpty()||Row.StartsWith(TEXT("#")))continue;
            TArray<FString> V;Row.ParseIntoArray(V,TEXT(","),true);
            if(V.Num()!=8){FinishTest(false);return;}
            const int Sky=FCString::Atoi(*V[0]);
            FThamesLens Cam;
            Cam.Number=FCString::Atoi(*V[1]);Cam.Name=TEXT("District survey");
            Cam.Centre=FVector(FCString::Atod(*V[2]),FCString::Atod(*V[3]),FCString::Atod(*V[4]))*100.;
            Cam.Q=FRotator(FCString::Atod(*V[5]),FCString::Atod(*V[6]),0).Quaternion();
            Cam.Fov=FCString::Atof(*V[7]);
            if(Cam.Number<347||Cam.Number>99999||Cam.Fov<12||Cam.Fov>132||!FMath::IsFinite(Cam.Fov)||Cam.Centre.ContainsNaN()||Cam.Q.ContainsNaN()||Sky<1||Sky>6){FinishTest(false);return;}
            const int Local=Survey.Lenses.Add(Cam);
            Frames.Emplace(Sky,Local+1);
        }
        if(Frames.IsEmpty()){FinishTest(false);return;}
    }
    if(bPlaceTest)
    {
        Frames.Reset();
        for(int i=1;i<=ThamesPlan::Count;i++)Frames.Emplace(Options.Weather,i);
    }
    FString WalkTargets;
    if(FParse::Value(Arg,TEXT("THFoot="),WalkTargets))
    {
        bCheckEnd=FParse::Param(Arg,TEXT("THBarrier"));
        if(!BeginOnFootTest(WalkTargets))
        {
            UE_LOG(LogTemp,Error,TEXT("Invalid pedestrian access input"));
            FinishTest(false);return;
        }
        if(RunSeconds<=0)RunSeconds=150;
    }
    else if(!Frames.IsEmpty())
    {
        // Keep the fixed Blender comparison by default. The separate live
        // audit must advance the world during dwell and between cameras.
        Life.bFrozen=!FParse::Param(Arg,TEXT("THLiveShots"));
        double OffsetSeconds=0.;
        if(FParse::Value(Arg,TEXT("THSceneTime="),OffsetSeconds))
            Life.Seconds=FMath::Clamp(OffsetSeconds,0.,86400.);
        UE_LOG(LogTemp,Display,TEXT("THAMES_LENS_TIME dynamic=%d time=%.3f"),!Life.bFrozen,Life.Seconds);
        bShot=true;PrepareShot();
    }
    else if(bKeyTest)
    {
        EnterTour(TestRoute>0?TestRoute:11,StartAt>0?StartAt:208.);
        RunSeconds=FMath::Max(9.,RunSeconds);
    }
    else if(TestRoute>0)
    {
        bTourTest=true;
        EnterTour(TestRoute,StartAt);
        if(FParse::Param(Arg,TEXT("THReverse")))RouteSign=-1;
    }
    else if(DefaultLens>0)TeleportLens(DefaultLens,!bAutoWalk);
    int TestPoint=0;
    if(FParse::Value(Arg,TEXT("THVisit="),TestPoint)&&TestPoint>0)Visit(TestPoint-1);
    if(bAutoWalk)
    {
        bInputBlocked=true;Look.Pitch=0;LensShift=FVector2D::ZeroVector;
        FParse::Value(Arg,TEXT("THYaw="),Look.Yaw);
    }
    if(!bMovie&&!bShot&&RunSeconds<=0&&MaxTravel<=0)RunSeconds=20;
    UE_LOG(LogTemp,Display,TEXT("THAMES_TRIAL shots=%d run=%.2f warm=%.1f movie=%d route=%d free=%d"),Frames.Num(),RunSeconds,WarmSeconds,MovieLength,TestRoute,bAutoWalk);
}
void AThamesWalker::PrepareShot()
{
    const auto K=Frames[ShotIndex];
    Options.Weather=K.X;
    Life.SetWeather(true);
    if(bPlaceTest)
    {
        Visit(K.Y-1);
        ShotFile=RecordPath/FString::Printf(TEXT("Place_%02d.png"),K.Y);
    }
    else
    {
        TeleportLens(K.Y,true);
        ShotFile=RecordPath/FString::Printf(TEXT("W%d_C%03d.png"),K.X,Survey.Lenses[K.Y-1].Number);
    }
    ShotLoadStarted=FPlatformTime::Seconds();
    ShotHold=0;WaitFrames=0;PhotoFrame=0;bCaptureSent=false;
    TRACE_BOOKMARK(TEXT("London W%d C%03d"),K.X,K.Y);
}
void AThamesWalker::TestFrame(float Delta)
{
    if(!bBatch||bDone||!bContent)return;
    // UE's off-screen time step can bypass t.MaxFPS. Pace only stills
    // explicitly requested with a limit, never standard profiling or playback.
    if((bShot||bRehearsal) && !bMovie && Options.Cap>0 && !bTestStats)
    {
        const double Remaining=1./Options.Cap-(FPlatformTime::Seconds()-LastSurveyPlateTime);
        if(Remaining>.0005)FPlatformProcess::SleepNoStats(float(Remaining));
        LastSurveyPlateTime=FPlatformTime::Seconds();
    }
    const double Now=FPlatformTime::Seconds();
    if(FParse::Param(FCommandLine::Get(),TEXT("THOnScreen")))
    {
        if(auto* PC=Cast<APlayerController>(Controller);PC&&PC->WasInputKeyJustPressed(EKeys::Escape))
        {UE_LOG(LogTemp,Display,TEXT("THAMES_YIELD Manual exit"));FinishTest(false);return;}
    }
    if(Now>=NextGraphicsCheck)
    {
        NextGraphicsCheck=Now+1.;
        if(IFileManager::Get().FileExists(*(RecordPath/TEXT("return_gpu.request"))))
        {
            UE_LOG(LogTemp,Display,TEXT("THAMES_YIELD Interactive session started. Closing this test."));
            FinishTest(false);return;
        }
    }
#if !UE_BUILD_SHIPPING
    auto* Viewport=GetWorld()->GetGameViewport();
    if(bTestStats&&Viewport)
    {
        if(Meter.Frames==12)
        {
            for(const TCHAR* S:{TEXT("stat unit"),TEXT("stat gpu"),TEXT("stat streaming")})
                UE_LOG(LogTemp,Display,TEXT("THAMES_STATS %s %s"),S,*Viewport->ConsoleCommand(S));
        }
        if(Meter.Frames==45)
        {
            const auto* Active=Viewport->GetEnabledStats();
            UE_LOG(LogTemp,Display,TEXT("THAMES_STATS enabled %s"),Active?*FString::Join(*Active,TEXT("/")):TEXT("unknown"));
        }
    }
#endif
    const bool WestQA=FParse::Param(FCommandLine::Get(),TEXT("THWestQA"));
    if(bWaiting)
    {
        // A batch can be hours long. Limit a single unresolved transfer
        // instead of expiring a new, healthy view after the third minute.
        if((bShot ? Now-ShotLoadStarted : (WestQA?TravelTimer:Meter.Total))>180.&&TestStart==0){UE_LOG(LogTemp,Error,TEXT("Trial streaming timed out"));FinishTest(false);}
        return;
    }
    if(WestQA)
    {
        if(!Kensington||bFlying||bTour||GroundMiss){FinishTest(false);return;}
        if(++WaitFrames<8)return;
        WaitFrames=0;
        auto* PC=Cast<APlayerController>(Controller);
        if(!PC){FinishTest(false);return;}
        // After the map round trip, start at the gates and take the same
        // interaction as E twice. Check arrival before issuing the next leg.
        const int32 TubeStage=WestTrial-FThamesKensington::Count-2;
        if(TubeStage>=0)
        {
            const bool Platform=TubeStage==1;
            const auto& Stop=Platform?ThamesTube::SouthKensington:ThamesTube::Westminster;
            const auto* To=Platform?&ThamesTube::Westminster:&ThamesTube::SouthKensington;
            const bool Resident=Kensington->HasCellResources();
            FVector Ground,Next;
            const bool Pass=!bTubeTransfer&&Kensington->Ready&&Resident==Platform&&
                FVector::Dist(Feet,FVector(Stop.X,Stop.Y,Stop.Z))<28.04&&
                Floor(Feet,Ground)&&CanStand(Ground)&&Step(Feet,FRotator(0.,Stop.Yaw,0.).Vector()*9.,Next)&&
                TubeDestination()==To&&Interaction().StartsWith(TEXT("E "));
            UE_LOG(LogTemp,Display,TEXT("THAMES_TUBE stage=%d pass=%d cells=%d at=%s"),TubeStage,Pass,Resident,*Feet.ToString());
            if(!Pass||TubeStage==2){FinishTest(Pass);return;}
            if(!Use()||!bTubeTransfer||!bWaiting||TubeDestination()){FinishTest(false);return;}
            ++WestTrial;
            return;
        }
        if(WestTrial>0)
        {
            const bool Back=WestTrial>FThamesKensington::Count;
            const FVector Target=Back?StandingPlace(0):Kensington->Stops[WestTrial-1].Feet();
            FVector Ground,Next;
            bool Pass=FVector::Dist(Feet,Target)<28.04&&Floor(Feet,Ground)&&CanStand(Ground);
            if(Pass&&!Back)
            {
                // Exercise Chaos sweeps and the actual walking rays at each stop.
                Pass=false;
                for(int32 Direction=0;Direction<8&&!Pass;++Direction)
                    Pass=Step(Feet,FRotator(0,Direction*45.,0).Vector()*9.,Next);
            }
            UE_LOG(LogTemp,Display,TEXT("THAMES_WEST stop=%d pass=%d at=%s"),WestTrial,Pass,*Feet.ToString());
            if(!Pass){FinishTest(false);return;}
            if(Back)
            {
                const auto& Gate=ThamesTube::Westminster;
                Preload(FVector(Gate.X,Gate.Y,Gate.Z),true);
                ++WestTrial;
                return;
            }
        }
        const bool ReturnTrip=WestTrial==FThamesKensington::Count;
        const int32 Destination=ReturnTrip?0:ThamesLocalGuide::GalleryCount+WestTrial;
        const FVector Before=Feet;
        ShowPlan(PC,true);
        if(WestTrial==0)
        {
            UI.Query=TEXT("IC");IndexPlaces();
            if(!bWestPage||UI.Search.IsEmpty()||UI.Search[0]!=Destination){FinishTest(false);return;}
            GuideAction(PC,ThamesUI::Select);
            GuideAction(PC,ThamesUI::Save);
            GuideAction(PC,ThamesUI::Locate);
            if(bWestPage||!UI.Stars.Contains(Destination)){FinishTest(false);return;}
            GuideAction(PC,ThamesUI::Saved);
            if(!UI.Search.Contains(Destination)){FinishTest(false);return;}
            GuideAction(PC,ThamesUI::List+Destination);
            if(!bWestPage||UI.Selected!=Destination||!Feet.Equals(Before)){FinishTest(false);return;}
            GuideAction(PC,ThamesUI::Save);
            GuideAction(PC,ThamesUI::WestPage);
        }
        if(bWestPage==ReturnTrip)GuideAction(PC,ThamesUI::WestPage);
        if(bWestPage==ReturnTrip||!UI.Search.Contains(Destination)){FinishTest(false);return;}
        // Exercise the actual marker/list, detail card and Go actions in both regions.
        GuideAction(PC,(WestTrial%2?ThamesUI::List:ThamesUI::Pin)+Destination);
        if(!bAtlas||UI.bCollapsed||UI.Selected!=Destination||UI.History.IsEmpty()||
           UI.History[0]!=Destination||bWaiting||!Feet.Equals(Before)){FinishTest(false);return;}
        GuideAction(PC,ThamesUI::Go);
        if(bAtlas||!bWaiting){FinishTest(false);return;}
        ++WestTrial;
        return;
    }
    if(bShot)
    {
        WaitFrames++;ShotHold+=Delta;
        if(!bCaptureSent)
        {
            if((bStreaming||!Life.Ready())&&ShotHold<12.)return;
            if(ShotHold<CaptureSettle||WaitFrames<29)return;
            if(Meter.Wanting>2&&ShotHold<CaptureSettle+2.)return;
            UE_LOG(LogTemp,Display,TEXT("THAMES_WORLD_CLOCK s=%.4f pedestrians=%d support=%d"),Life.Seconds,Life.OnPavement,Life.NearbyLanes.Num());
            UE_LOG(LogTemp,Display,TEXT("THAMES_CAPTURE %s p=%s a=%s fov=%.4f shift=%.5f live=%d fixtures=%d GPU=%.2fms"),
                *ShotFile,*CameraPosition.ToString(),*Look.ToString(),Fov,LensShift.Y,Life.NumLive,Life.ActiveLights.Num(),Meter.GPU);
            FScreenshotRequest::RequestScreenshot(ShotFile,bTestStats&&FParse::Param(FCommandLine::Get(),TEXT("THSlate")),false);
            bCaptureSent=true;
        }
        else if(!FScreenshotRequest::IsScreenshotRequested())
        {
            if(IFileManager::Get().FileSize(*ShotFile)<80)
            {
                if(++PhotoFrame>72){UE_LOG(LogTemp,Error,TEXT("Capture missing %s"),*ShotFile);FinishTest(false);}
                return;
            }
            if(++ShotIndex<Frames.Num())PrepareShot();else FinishTest(true);
        }
        return;
    }
    if(!TestStart)
    {
        if(!ShotHold)ShotHold=Now;
        if(Now-ShotHold<WarmSeconds||++WaitFrames<6)return;
        TestStart=Now;Meter.Phase=1;Travelled=0;
        if(bMovie)Life.Seconds=0;
        SetRouteStatus(TEXT("START"));TRACE_BOOKMARK(TEXT("Thames measured interval begins"));
    }
    TestAge=bMovie?MovieIndex/MovieFps:Now-TestStart;
    if(MeshProbe&&!MeshProbe->Tick(TestAge,Meter)){FinishTest(false);return;}
    if(bRehearsal){Rehearse(Delta);return;}
    if(bKeyTest)ExerciseControls(Delta);
    if(bPanelTest){InspectPanel();if(bDone)return;}
    if(FootTargets.Num())
    {
        SteerOnFootTest(Delta);
        if(bDone)return;
    }
    if(bAutoWalk)
    {
        const float T=float(TestAge);
        double InitialHeading=0;
        FParse::Value(FCommandLine::Get(),TEXT("THYaw="),InitialHeading);
        float Turn=FMath::SmoothStep(2.6f,3.45f,T)*90-FMath::SmoothStep(6.15f,6.84f,T)*178+FMath::SmoothStep(9.5f,10.8f,T)*179;
        Look.Yaw=float(InitialHeading)+Turn;Look.Pitch=-4.f;
        Speed=Look.Vector().GetSafeNormal2D()*PathSpeed;
        if(T>12)Speed=FVector::ZeroVector;
    }
    if(BackAt>0&&RouteAt>BackAt*100&&RouteSign>0)
    {
        RouteSign=-1;CurrentLeg++;Meter.Leg=CurrentLeg;SetRouteStatus(TEXT("TURN"));
    }
    if(TestAge-LastProgress>10.)
    {
        LastProgress=TestAge;SetRouteStatus(TEXT("MOVING"));
    }
    if(bMovie)
    {
        if(MovieIndex>=MovieLength)
        {
            if(!FScreenshotRequest::IsScreenshotRequested())FinishTest(true);
            return;
        }
        if(!FScreenshotRequest::IsScreenshotRequested())
        {
            if(Ambience)Ambience->Record(RecordPath,MovieIndex,MovieFps);
            FString File=RecordPath/FString::Printf(TEXT("view_%05d.png"),MovieIndex++);
            FScreenshotRequest::RequestScreenshot(File,false,false);
        }
    }
    else if((RunSeconds>0&&TestAge>=RunSeconds)||(MaxTravel>0&&Travelled>=MaxTravel*100))
    {
        FinishTest(true);
    }
}
void AThamesWalker::SetRouteStatus(const TCHAR* Event)
{
    UE_LOG(LogTemp,Display,TEXT("THAMES_%s t=%.2fs route=%d onguide=%d flight=%d distance=%.3f m total=%.3f m position=%s heading=%.2f cells=%d/%d traffic=%d fixtures=%d pending=%d walk=%d missing=%d blocked=%d"),Event,
        Meter.Total,Route+1,bTour,bFlying,RouteAt*.01,Travelled*.01,*CameraPosition.ToString(),Look.Yaw,Meter.Shown,Meter.Cells,Life.NumLive,Life.ActiveLights.Num(),Life.Pending,GroundChecks,GroundMiss,Blocked);
}
void AThamesWalker::FinishTest(bool OK)
{
    if(bDone)return;
    if(!FootTargets.IsEmpty())
    {
        OK=OK&&bFootArrived&&!bTour&&!bFlying&&!GroundMiss;
        UE_LOG(LogTemp,Display,TEXT("THAMES_FOOT_TEST pass=%d reached=%d of=%d away_m=%.3f rise_m=%.3f fall_m=%.3f steps_up=%d steps_down=%d home=%s"),
            OK,FootTarget,FootTargets.Num(),FurthestOffRoute*.01,FootRise*.01,FootDrop*.01,StepsUp,StepsDown,*Feet.ToString());
    }
    if(bKeyTest)
    {
        bControlPassed=bHadThird&&!Options.bThird&&bEscapedTour&&bTurned&&Travelled>500&&!bFlying&&!bTour;
        UE_LOG(LogTemp,Display,TEXT("THAMES_CONTROL pass=%d disengaged=%d third=%d back_first=%d mouse=%d walk=%.3f"),bControlPassed,bEscapedTour,bHadThird,!Options.bThird,bTurned,Travelled/100.);
        OK=OK&&bControlPassed;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("THPersistence")))
    {
        const bool Matches=Options.bTestProfile && Options.Quality==1 && Options.Upscale==1 &&
            Options.Audio==1 && Options.Weather==4 && Options.bThird && Options.Cap==60 &&
            FMath::IsNearlyEqual(Options.Sensitivity,.107f*FMath::Pow(2.f,-.25f),.0001f);
        UE_LOG(LogTemp,Display,TEXT("THAMES_PERSISTENCE pass=%d writing=%d quality=%d upscaler=%d audio=%d weather=%d third=%d cap=%d mouse=%.5f"),
            Matches,bPanelTest,Options.Quality,Options.Upscale,Options.Audio,Options.Weather,Options.bThird,Options.Cap,Options.Sensitivity);
        OK=OK&&Matches;
    }
    if(bPanelTest)
    {
        OK=OK&&bPanelPassed;
        UE_LOG(LogTemp,Display,TEXT("THAMES_PANEL pass=%d actions=%d"),OK,MenuStage);
    }
    if(MeshProbe)
    {
        OK=MeshProbe->Save(RecordPath,Meter.Start)&&OK;
        MeshProbe.Reset();
    }
    if(!BodyChecks.IsEmpty()&&!RecordPath.IsEmpty())
        OK=FFileHelper::SaveStringToFile(BodyChecks,*(RecordPath/TEXT("body.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)&&OK;
    if(WalkPacing){WalkPacing->Save(RecordPath);WalkPacing.Reset();}
    bDone=true;SetRouteStatus(OK?TEXT("COMPLETE"):TEXT("INCOMPLETE"));
    TRACE_BOOKMARK(TEXT("Thames measured interval ends"));
    Meter.Phase=2;
    Meter.Close();
    if(FParse::Param(FCommandLine::Get(),TEXT("THCloseTrace")))
        if(auto* PC=Cast<APlayerController>(Controller))PC->ConsoleCommand(TEXT("Trace.Stop"));
    auto ReadSetting=[](const TCHAR* Name)
    {
        const auto* CVar=IConsoleManager::Get().FindConsoleVariable(Name);
        return CVar?CVar->GetInt():-1;
    };
    FString Json=FString::Printf(TEXT("{\"ok\":%s,\"frames\":%lld,\"elapsed\":%.4f,\"segment\":%.4f,\"shots\":%d,\"walk_m\":%.3f,\"ground_checks\":%d,\"missing_floor\":%d,\"blocked\":%d,\"route\":%d,\"free\":%d,\"flight\":%d,\"movie_frames\":%d,\"clip_bytes\":%lld,\"verified_keys\":%lld,\"driver_cache\":%d,\"pso_log\":%d,\"pso_save\":%d,\"sky_texture\":%d,\"parallel_gc\":%d,\"incremental_gc\":%d,\"walk_probe_m\":%d}"),
        OK?TEXT("true"):TEXT("false"),Meter.Frames,Meter.Total,TestAge,ShotIndex,Travelled/100,GroundChecks,GroundMiss,Blocked,Route+1,bAutoWalk,bFlying,MovieIndex,Life.ClipBytes,Life.VerifiedKeys,
        ReadSetting(TEXT("D3D12.PSO.DriverOptimizedDiskCache")),ReadSetting(TEXT("r.ShaderPipelineCache.LogPSO")),
        ReadSetting(TEXT("r.ShaderPipelineCache.SaveUserCache")),int(SkyPlates&&SkyPlates->GetResource()),
        ReadSetting(TEXT("gc.AllowParallelGC")),ReadSetting(TEXT("gc.AllowIncrementalReachability")),WalkProbeRadius);
    if(!RecordPath.IsEmpty())FFileHelper::SaveStringToFile(Json,*(RecordPath/TEXT("finish.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    FPlatformMisc::RequestExitWithStatus(false,OK?0:5);
}

void AThamesWalker::ExerciseControls(float Delta)
{
    // Send logical input events to this game's local player. No OS input synthesis.
    auto* PC=Cast<APlayerController>(Controller);if(!PC)return;
    struct FEvent{double At;FKey Button;bool bDown;};
    static const FEvent Keys[]={
        {.41,EKeys::W,true},{1.31,EKeys::LeftShift,true},{1.94,EKeys::LeftShift,false},{2.36,EKeys::W,false},
        {2.51,EKeys::Tab,true},{2.67,EKeys::Tab,false},{2.8,EKeys::A,true},{3.89,EKeys::A,false},
        {4.01,EKeys::S,true},{5.31,EKeys::S,false},{5.42,EKeys::D,true},{6.73,EKeys::D,false},
        {6.96,EKeys::Tab,true},{7.17,EKeys::Tab,false},{7.24,EKeys::W,true},{8.34,EKeys::W,false}
    };
    if(!KeyEvent)KeyStartYaw=Look.Yaw;
    while(KeyEvent<UE_ARRAY_COUNT(Keys)&&Keys[KeyEvent].At<=TestAge)
    {
        const auto& E=Keys[KeyEvent++];
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(E.Button,E.bDown?IE_Pressed:IE_Released,E.bDown?1.f:0.f));
        UE_LOG(LogTemp,Display,TEXT("THAMES_KEY %s pressed=%d tour=%d third=%d X=%.1f Y=%.1f yaw=%.2f"),*E.Button.ToString(),E.bDown,bTour,Options.bThird,Feet.X,Feet.Y,Look.Yaw);
    }
    if(TestAge>3.11&&TestAge<3.86)
    {
        auto V=FInputKeyEventArgs::CreateSimulated(EKeys::MouseX,IE_Axis,Delta*721.f);
        V.DeltaTime=Delta;PC->InputKey(V);
    }
    if(TestAge>4.1&&!bTurned)
    {
        const double Turn=FMath::Abs(FRotator::NormalizeAxis(Look.Yaw-KeyStartYaw));
        if(Turn>9){bTurned=true;UE_LOG(LogTemp,Display,TEXT("THAMES_MOUSE turn=%.3f"),Turn);}
    }
    if(TestAge>1&&!bTour)bEscapedTour=true;
    if(TestAge>2.7&&Options.bThird)bHadThird=true;
}

// Exercise the real input path without touching system focus or user preferences.
// The prior event must take effect before the next is sent, including relocations.
void AThamesWalker::InspectPanel()
{
    if(TestAge<MenuNext||bWaiting||bPendingShot||QueuedWeather)return;
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC)return;
    static const FKey Actions[]={
        EKeys::F1,
        EKeys::F6,
        EKeys::F2,
        EKeys::F3,
        EKeys::F3,
        EKeys::F3,
        EKeys::F3,
        EKeys::F2,
        EKeys::F8,
        EKeys::F8,
        EKeys::F8,
        EKeys::F8,
        EKeys::F9,
        EKeys::F9,
        EKeys::F10,
        EKeys::F10,
        EKeys::F10,
        EKeys::Two,
        EKeys::Three,
        EKeys::Four,
        EKeys::Five,
        EKeys::Six,
        EKeys::One,
        EKeys::Equals,
        EKeys::Hyphen,
        EKeys::F6,
        EKeys::F7,
        EKeys::R,
        EKeys::One,
        EKeys::One,
        EKeys::Enter,
        EKeys::SpaceBar,
        EKeys::SpaceBar,
        EKeys::G,
        EKeys::F,
        EKeys::F,
        EKeys::C,
        EKeys::Two,
        EKeys::One,
        EKeys::Two,
        EKeys::Enter,
        EKeys::M,
        EKeys::Down,
        EKeys::Enter,
        EKeys::F1,
        EKeys::Escape,
        EKeys::Tab,
        EKeys::Tab,
        EKeys::Home,
        EKeys::F2,EKeys::F3,EKeys::Four,EKeys::F10,EKeys::Tab,EKeys::F8,EKeys::Hyphen
    };
    if(!bMenuHold)
    {
        const FKey& Key=Actions[MenuStage];
        if(Key==EKeys::F1 && MenuStage==0)
        {
            if(PanelHit(860,210,true)!=EKeys::F2||PanelHit(923,588,true)!=EKeys::Hyphen||
                PanelHit(1011,590,true)!=EKeys::Equals||PanelHit(282,661,true)!=EKeys::M||
                PanelHit(416,590,true)!=EKeys::Six||PanelHit(405,589,false).IsValid()||
                PanelHit(311,388,true)!=EKeys::G||PanelHit(640,676,true).IsValid())
            {UE_LOG(LogTemp,Error,TEXT("THAMES_PANEL bad hit zone"));FinishTest(false);return;}
        }
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Pressed,1.f));
        bMenuHold=true;MenuNext=TestAge+.083;
        return;
    }
    PC->InputKey(FInputKeyEventArgs::CreateSimulated(Actions[MenuStage],IE_Released,0.f));
    bool Pass=false;
    switch(MenuStage)
    {
        case 0: Pass=bHelp && !bAtlas;break;
        case 1: Pass=bStats;break;
        case 2: Pass=Options.Quality==1;break;
        case 3: Pass=Options.Upscale==1;break;
        case 4: Pass=Options.Upscale==2;break;
        case 5: Pass=Options.Upscale==3;break;
        case 6: Pass=Options.Upscale==0;break;
        case 7: Pass=Options.Quality==0;break;
        case 8: Pass=Options.Cap==60;break;
        case 9: Pass=Options.Cap==90;break;
        case 10: Pass=Options.Cap==120;break;
        case 11: Pass=Options.Cap==0;break;
        case 12: Pass=Life.bFrozen;break;
        case 13: Pass=!Life.bFrozen;break;
        case 14: Pass=Options.Audio==1;break;
        case 15: Pass=Options.Audio==2;break;
        case 16: Pass=Options.Audio==0;break;
        case 17: Pass=Options.Weather==2;break;
        case 18: Pass=Options.Weather==3;break;
        case 19: Pass=Options.Weather==4;break;
        case 20: Pass=Options.Weather==5;break;
        case 21: Pass=Options.Weather==6;break;
        case 22: Pass=Options.Weather==1;break;
        case 23: Pass=Options.Sensitivity>.109f;break;
        case 24: Pass=FMath::IsNearlyEqual(Options.Sensitivity,.107f,.001f);break;
        case 25: Pass=!bStats;break;
        case 26: Pass=!bHelp && !bPendingShot && IFileManager::Get().FileSize(*LastPhoto)>1152;break;
        case 27: Pass=LensDial==0;break;
        case 28: Pass=Dial==TEXT("1");break;
        case 29: Pass=Dial==TEXT("11");break;
        case 30: Pass=bTour && Route==10;break;
        case 31: Pass=bStop;break;
        case 32: Pass=!bStop;break;
        case 33: Pass=!bTour;break;
        case 34: Pass=bFlying;break;
        case 35: Pass=!bFlying;break;
        case 36: Pass=LensDial==1;break;
        case 37: Pass=Dial==TEXT("2");break;
        case 38: Pass=Dial==TEXT("21");break;
        case 39: Pass=Dial==TEXT("212");break;
        case 40: Pass=bCamera && bFlying && Lens==211;break;
        case 41: Pass=bAtlas && (Plan!=nullptr||HighStreet!=nullptr);break;
        case 42: Pass=bAtlas;break;
        case 43: Pass=!bAtlas && !bFlying && !bTour && FVector::DistSquared2D(Feet,StandingPlace(Spot))<225.;break;
        case 44: Pass=bHelp;break;
        case 45: Pass=!bHelp && !bAtlas;break;
        case 46: Pass=Options.bThird;break;
        case 47: Pass=!Options.bThird;break;
        case 48: Pass=!bFlying && !bTour && Lens==0;break;
        case 49: Pass=Options.Quality==1;break;
        case 50: Pass=Options.Upscale==1;break;
        case 51: Pass=Options.Weather==4;break;
        case 52: Pass=Options.Audio==1;break;
        case 53: Pass=Options.bThird;break;
        case 54: Pass=Options.Cap==60;break;
        case 55: Pass=Options.Sensitivity<.103f;break;
    }
    UE_LOG(LogTemp,Display,TEXT("THAMES_ACTION %02d %s pass=%d"),MenuStage+1,*Actions[MenuStage].ToString(),Pass);
    if(!Pass){FinishTest(false);return;}
    bMenuHold=false;
    if(++MenuStage==UE_ARRAY_COUNT(Actions))
    {
        bPanelPassed=true;FinishTest(true);return;
    }
    MenuNext=TestAge+.231;
}
