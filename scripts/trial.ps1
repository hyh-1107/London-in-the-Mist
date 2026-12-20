param(
    [string]$Stage='Pilot_01',[string]$Run='FirstLight',[int]$Width=2560,[int]$Height=1600,
    [switch]$Present,[switch]$WithAudio,[switch]$FullTrace,[switch]$Trace,[switch]$EditorGame,[switch]$Bootstrap,[switch]$Borderless,
    [Parameter(ValueFromRemainingArguments=$true)][string[]]$ParamsUE)
. "$PSScriptRoot\settings.ps1"
Confirm-ThamesGraphicsSlot
if($Stage -notmatch '^[A-Za-z0-9_-]+$' -or $Run -notmatch '^[A-Za-z0-9_-]+$'){throw 'Stage and Run must be simple identifiers.'}
$Dest=Join-Path $Root "captures\$Run"
if(Test-Path -LiteralPath "$Dest\finish.json"){throw "Run $Run already recorded. Use a new name."}
New-Item -ItemType Directory -Path $Dest -Force|Out-Null
$Work=Join-Path $Root "packages\$Stage\Windows"
$Exe=Join-Path $Work 'Thames\Binaries\Win64\Thames.exe'
if(!(Test-Path -LiteralPath $Exe)){$Exe=Join-Path $Work 'Thames\Binaries\Win64\Thames-Win64-Shipping.exe'}
if($Bootstrap){$Exe=Join-Path $Work 'Thames.exe'}
$Flags=@()
if($EditorGame){$Exe=$Editor;$Work=$Root;$Flags+=@($Proj,'-game')}
if(!(Test-Path -LiteralPath $Exe)){throw "Runtime binary not found $Exe"}
$Flags+=@('-SurveyTest','-unattended','-NoP4','-NoSplash','-NoLiveCoding','-NoAutoLoadProject','-NoAnalytics','-NoCrashDialog','-NoStartupMovies','-culture=en',"-abslog=$Dest\engine.log","-THFolder=$Dest",'-dx12',"-ResX=$Width","-ResY=$Height",'-ForceRes','-NoVSync','-NoPause')
if($WithAudio){$Flags+='-AudioMixer'}else{$Flags+='-NoSound'}
if($ParamsUE -notcontains '-THUnit'){$Flags+='-NoScreenMessages'}
if($Borderless){$Flags+=@('-fullscreen','-windowedfullscreen')}else{$Flags+=@('-windowed')}
if(!$Present){$Flags+='-RenderOffscreen'}else{$Flags+='-THOnScreen'}
if($Trace -or $FullTrace){
    # Begin at runtime from the primary pawn, after NVIDIA & RHI startup.
    $Channel='cpu+gpu+frame+bookmark+stats'
    if($FullTrace){$Channel='cpu+gpu+frame+bookmark+stats+counters+loadtime+file+assetmetadata'}
    $Flags+=@("-THProfile=$Channel",'-THCloseTrace','-statnamedevents')
}
$Flags+=$ParamsUE
if((Get-Process -Name blender -ErrorAction SilentlyContinue|Where-Object {$_.WorkingSet64 -gt 3000MB})){throw "Blender still working. Run UE after it exits."}
$RunInfo=[ordered]@{stage=$Stage;run=$Run;binary=$Exe;mode=if($Present){'presentation'}else{'offscreen'};start=(Get-Date -Format o);command=$Flags}
$RunInfo |ConvertTo-Json -Depth 4|Set-Content -LiteralPath "$Dest\launch.json" -Encoding utf8
$Arguments=$Flags|ForEach-Object {if($_ -match '\s'){'"'+$_+'"'}else{$_}}
$clock=[Diagnostics.Stopwatch]::StartNew()
# Delay a new test if an interactive session is already open. During a
# run, ask only our benchmark to exit if a separate Thames instance appears.
$MaxProcesses=if($Bootstrap){2}else{1}
$processArgs=@{FilePath=$Exe;WorkingDirectory=$Work;ArgumentList=$Arguments;PassThru=$true}
if(!$Present){$processArgs.WindowStyle='Hidden'}
$proc=Start-Process @processArgs
while(!$proc.WaitForExit(2300)){
    $Count=[Diagnostics.Process]::GetProcessesByName('Thames').Count+[Diagnostics.Process]::GetProcessesByName('Thames-Win64-Shipping').Count
    if($Count -gt $MaxProcesses -or [Diagnostics.Process]::GetProcessesByName('blender').Count -gt 0){
        $YieldFile=Join-Path $Dest 'return_gpu.request'
        if(!(Test-Path -LiteralPath $YieldFile)){'Interactive graphics session detected' |Set-Content -LiteralPath $YieldFile -Encoding utf8}
    }
}
$proc.WaitForExit()
$clock.Stop()
$RunInfo['seconds']=$clock.Elapsed.TotalSeconds
$RunInfo['exitCode']=$proc.ExitCode
$RunInfo['end']=(Get-Date -Format o)
$RunInfo|ConvertTo-Json -Depth 4|Set-Content -LiteralPath "$Dest\launch.json" -Encoding utf8
if(Test-Path -LiteralPath "$Dest\engine.log"){Select-String -LiteralPath "$Dest\engine.log" -Pattern 'THAMES_|Assertion failed|Fatal error|^Log.*: Error:'|Select-Object -Last 10|ForEach-Object {$_.Line}}
if(Test-Path -LiteralPath "$Dest\finish.json"){
    $Result=Get-Content -LiteralPath "$Dest\finish.json" -Raw
    $Result
    if(!($Result|ConvertFrom-Json).ok){exit 5}
}
elseif($proc.ExitCode -eq 0){throw 'Process exited before recording its final result.'}
exit $proc.ExitCode
