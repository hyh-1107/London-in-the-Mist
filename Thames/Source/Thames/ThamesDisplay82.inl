// Display changes run on the game thread between frames. Do not block streaming,
// double-limit Reflex, or leave generation running while UE resizes the swap chain.
void FThamesOptions::TraceDisplay(APlayerController* PC,const TCHAR* Event) const
{
    if(!bTest||!FParse::Param(FCommandLine::Get(),TEXT("THGraphicsAudit")))return;
    FString Folder;
    if(!FParse::Value(FCommandLine::Get(),TEXT("THFolder="),Folder))return;
    FIntPoint Size(0,0);
    PC->GetViewportSize(Size.X,Size.Y);
    FViewport* View=(GEngine && GEngine->GameViewport)?GEngine->GameViewport->Viewport:nullptr;
    const FString Row=FString::Printf(TEXT("%llu,%s,%d,%d,%d,%d,%d,%d,%d,%d\n"),
        (unsigned long long)GFrameCounter,Event,Pixels().X,Pixels().Y,Size.X,Size.Y,View?int32(View->GetWindowMode()):-1,
        bFrameGen?1:0,bUsingFG?1:0,DisplayPhase);
    FFileHelper::SaveStringToFile(Row,*(Folder/TEXT("display82.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
}

void FThamesOptions::StartDisplay(APlayerController* PC)
{
    bManagedDisplay=true;
    bDisplayRecovery=false;
    MatchedFrames=0;
    DisplayTicks=0;
    // A new request while switching replaces the old target, without queuing more resizes.
    if(bFGCapable && (bFrameGen || bUsingFG || DisplayPhase!=0))
    {
        UStreamlineLibraryDLSSG::SetDLSSGMode(EStreamlineDLSSGMode::Off);
        bUsingFG=false;
        DisplayPhase=1;
        TraceDisplay(PC,TEXT("pause"));
    }
    else
    {
        DisplayPhase=0;
        ResizeDisplay(PC);
    }
}

void FThamesOptions::ResizeDisplay(APlayerController* PC)
{
    auto* User=GEngine->GetGameUserSettings();
    if(!User){DisplayPhase=0;return;}
    const FIntPoint Want=Pixels();
    const FIntPoint Desktop=User->GetDesktopResolution();
    User->SetScreenResolution(Want);
    User->SetFullscreenMode(Want==Desktop ? EWindowMode::WindowedFullscreen : EWindowMode::Fullscreen);
    User->SetVSyncEnabled(false);
    User->ApplyResolutionSettings(false);
    User->ConfirmVideoMode();
    if(!bTest)User->SaveSettings();
    TraceDisplay(PC,TEXT("request"));
}

void FThamesOptions::UpdateDisplay(APlayerController* PC,FIntPoint Size)
{
    if(!bManagedDisplay || !bFGCapable || Size.X<=16 || Size.Y<=16)return;
    const bool Match=Size==Pixels();
    if(DisplayPhase==1)
    {
        // Let the plugin submit its disabled state before requesting a new swap-chain extent.
        if(++DisplayTicks<3)return;
        DisplayTicks=0;
        DisplayPhase=2;
        ResizeDisplay(PC);
        return;
    }
    if(DisplayPhase==2)
    {
        MatchedFrames=Match?MatchedFrames+1:0;
        ++DisplayTicks;
        if(MatchedFrames<5 && DisplayTicks<24)return;
        if(!Match && !bDisplayRecovery)
        {
            bDisplayRecovery=true;
            DisplayTicks=0;
            ResizeDisplay(PC);
            return;
        }
        DisplayPhase=0;
        DisplayTicks=0;
        Apply(PC,false);
        TraceDisplay(PC,Match?TEXT("stable"):TEXT("native-fallback"));
        return;
    }
    // Some drivers report native size a few frames after enabling FG. Allow one
    // recovery only. Do not fight alt-tab, a windowed run or user window changes.
    if(!Match && bUsingFG && !bDisplayRecovery && GEngine->GameViewport &&
        GEngine->GameViewport->Viewport && GEngine->GameViewport->Viewport->IsFullscreen() &&
        FPlatformApplicationMisc::IsThisApplicationForeground())
    {
        if(++DisplayTicks>=10)
        {
            StartDisplay(PC);
            bDisplayRecovery=true;
        }
    }
    else DisplayTicks=0;
}
