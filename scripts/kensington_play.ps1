# Run in an independent PlaneWalk checkout, with the performance machine idle.
[CmdletBinding()]
param(
    [string]$BaseProject,
    [string]$Archive,
    [ValidateRange(0,9)][int]$Stop=0,
    [switch]$Play,
    [switch]$Package,
    [switch]$FullWalk,
    [string]$Stage='Kensington_v5'
)
if($Archive){$Archive=(Resolve-Path -LiteralPath $Archive -ErrorAction Stop).Path}
if($BaseProject){$BaseProject=(Resolve-Path -LiteralPath $BaseProject -ErrorAction Stop).Path}
. "$PSScriptRoot\settings.ps1"
Confirm-ThamesGraphicsSlot
if(!(Test-Path -LiteralPath $Editor)){throw 'Set LONDON_UE_ENGINE to the UE 5.8 Engine directory.'}
if(!$Archive){$Archive="$Root\reports\Kensington-Forge-v3.zip"}
$Expected='482c78343ca28ef5e5c8b94f358bd0a472b8991f7b9162c7684c2a75bd225e93'
if((Get-FileHash -LiteralPath $Archive -Algorithm SHA256).Hash -ne $Expected){
    throw 'Kensington-Forge-v3.zip does not match this revision.'
}
if($BaseProject){
    if($BaseProject -eq $Root){throw 'Choose a separate source checkout.'}
    foreach($Name in @('Content','Plugins')){
        $From=Join-Path $BaseProject "Thames\$Name"
        $To=Join-Path $Root "Thames\$Name"
        if(!(Test-Path -LiteralPath $From -PathType Container)){throw "Missing $From"}
        if(!(Test-Path -LiteralPath $To)){
            Write-Output "Copying $Name into the independent project"
            Copy-Item -LiteralPath $From -Destination $To -Recurse
        }
    }
}
foreach($Relative in @('Content\Thames\Maps\PlaneWalk.umap','Content\Survey\Survey.json',
                      'Content\Thames\Mesh','Content\Thames\Surfaces','Plugins')){
    if(!(Test-Path -LiteralPath "$Root\Thames\$Relative")){throw "Missing original project files: $Relative"}
}
if($FullWalk -and !$Package){throw 'FullWalk requires Package.'}
if($Package -and (Test-Path -LiteralPath "$Root\packages\$Stage\Windows\Thames.exe")){
    throw 'Use a fresh -Stage to preserve the previous build.'
}

Expand-Archive -LiteralPath $Archive -DestinationPath "$Root\build" -Force
$Data="$Root\build\kensington"
$Meshes=(Get-Content -Raw -LiteralPath "$Data\geometry.json" -Encoding UTF8 | ConvertFrom-Json).meshes
if($Meshes.Count -ne 779){throw 'Incomplete district input.'}
& "$PSScriptRoot\compile.ps1" -Target ThamesEditor
if($LASTEXITCODE){throw 'ThamesEditor build failed.'}
# The 1.0 avatar material can walk but does not contain the slide pose.
& "$PSScriptRoot\editor.ps1" 'WestAvatar' '-run=SurveyBake' '-Pass=Shaders' '-Only=Avatar' '-AllowCommandletRendering'
$AvatarLog="$Root\logs\WestAvatar.log"
if($LASTEXITCODE -or !(Test-Path -LiteralPath $AvatarLog) -or
   !(Select-String -LiteralPath $AvatarLog -Pattern 'Pass Shaders result 1') -or
   (Select-String -LiteralPath $AvatarLog -Pattern 'Failed to compile Material|Default Material will be used|: Error:')){
    throw 'Avatar material bake failed. Check WestAvatar.log.'
}
& "$PSScriptRoot\editor.ps1" 'Kensington' '-run=SurveyBake' '-Pass=Kensington' '-AllowCommandletRendering'
if($LASTEXITCODE -or !(Test-Path -LiteralPath "$Root\logs\Kensington.log")){throw 'Kensington bake failed.'}
$Log="$Root\logs\Kensington.log"
if(!(Select-String -LiteralPath $Log -Pattern 'Pass Kensington result 1') -or
   (Select-String -LiteralPath $Log -Pattern 'Failed to compile Material|Default Material will be used|: Error:')){
    throw "Check $Log before playing."
}
$Assets="$Root\Thames\Content\Kensington"
foreach($Mesh in $Meshes){
    if(!(Test-Path -LiteralPath "$Assets\Mesh\$($Mesh.id).uasset")){throw "Missing $($Mesh.id)"}
}
foreach($Name in @('T_Finish','T_Normal','T_Chart','M_Window','M_Street','M_WestHorizon','M_WestSolid','M_WestFabric','M_WestTide')){
    if(!(Test-Path -LiteralPath "$Assets\$Name.uasset")){throw "Missing $Name"}
}
$Index="$Root\Thames\Content\KensingtonData"
$null=New-Item -ItemType Directory -Force -Path $Index
Copy-Item -LiteralPath "$Data\district.json" -Destination $Index -Force
Copy-Item -LiteralPath "$Data\streets.bin" -Destination $Index -Force

# Run the same arrival check before and after cooking. A missing index must fail.
$Tag=Get-Date -Format 'yyyyMMdd_HHmmss'
function Confirm-KensingtonTravel([string]$TrialName) {
    $File=Join-Path $Root "captures\$TrialName\engine.log"
    if(!(Select-String -LiteralPath $File -Pattern 'THAMES_WEST_LIFE circuits=3 cars=27 people=8019\b')){
        throw "Missing Kensington street population in $File"
    }
    if(!(Select-String -LiteralPath $File -Pattern 'THAMES_WEST_BACKDROP slots=[1-9]\d* walls=[1-9]\d* water=[1-9]\d*')){
        throw "Missing Kensington wall or water overrides in $File"
    }
    $Passes=@(Select-String -LiteralPath $File -Pattern 'THAMES_WEST stop=(\d+) pass=1 ')
    if($Passes.Count -ne 10){throw "Missing verified destinations in $File"}
    $Tube=@(Select-String -LiteralPath $File -Pattern 'THAMES_TUBE stage=(\d+) pass=1 cells=(\d+) ')
    if($Tube.Count -ne 3){throw "Missing Tube round trip in $File"}
    for($i=0;$i -lt 3;$i++){
        $Row=$Tube[$i].Matches[0].Groups
        if([int]($Row[1].Value) -ne $i -or [int]($Row[2].Value) -ne ($i % 2)){throw "Unexpected Tube stage or cell state in $File"}
    }
    for($i=0;$i -lt 10;$i++){
        if([int]($Passes[$i].Matches[0].Groups[1].Value) -ne ($i+1)){throw "Unexpected trial order in $File"}
    }
}
function Confirm-KensingtonSlide([string]$TrialName, [switch]$EditorGame) {
    $Test=@{Run=$TrialName; Stage=$Stage; Width=1920; Height=1080; EditorGame=$EditorGame.IsPresent}
    $Cues=Join-Path $Root 'scripts\kensington_slide.cues'
    & "$PSScriptRoot\trial.ps1" @Test -ParamsUE @('-THFirst','-THWarm=3','-THLimit=60',"-THRehearse=$Cues")
    if($LASTEXITCODE){throw "Station slide check failed in $TrialName"}
    $Body=@(Import-Csv -LiteralPath "$Root\captures\$TrialName\body.csv")
    if(($Body.expected -join ',') -ne 'gate,island,running,slide,slide,gate' -or
       @($Body | Where-Object { $_.pass -ne '1' }).Count -ne 0){
        throw "Incomplete station slide sequence in $TrialName"
    }
}
& "$PSScriptRoot\trial.ps1" -EditorGame -Run "WestEditor_$Tag" -ParamsUE @('-THWestQA','-THFirst')
if($LASTEXITCODE){throw 'Editor-game travel check failed.'}
Confirm-KensingtonTravel "WestEditor_$Tag"
Confirm-KensingtonSlide "WestSlideEditor_$Tag" -EditorGame
if($Package){
    & "$PSScriptRoot\package.ps1" -Stage $Stage -MapName PlaneWalk
    if($LASTEXITCODE){throw 'Packaging failed.'}
    & "$PSScriptRoot\trial.ps1" -Stage $Stage -Run "WestCooked_$Tag" -ParamsUE @('-THWestQA','-THFirst')
    if($LASTEXITCODE){throw 'Packaged travel check failed.'}
    Confirm-KensingtonTravel "WestCooked_$Tag"
    Confirm-KensingtonSlide "WestSlideCooked_$Tag"
    if($FullWalk){
        $null=New-Item -ItemType Directory -Force -Path "$Root\analysis"
        Copy-Item -LiteralPath "$Data\kensington.json" -Destination "$Root\analysis\kensington.json" -Force
        & "$PSScriptRoot\footchecks.ps1" -Stage $Stage -Tag "WestPaths_$Tag" -PlanName kensington -Isolate
        if($LASTEXITCODE){throw 'Pedestrian check failed.'}
    }
}
if($Play){
    Confirm-ThamesGraphicsSlot
    $Flags=@('-windowed','-ResX=1600','-ResY=900')
    if($Stop){$Flags+=@('-THDirect',"-THKensington=$Stop")}
    if($Package){& "$Root\packages\$Stage\Windows\Thames.exe" @Flags}
    else {& "$UE\Binaries\Win64\UnrealEditor.exe" $Proj '-game' @Flags}
}
