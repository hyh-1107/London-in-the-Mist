param([string]$Stage='Pilot_01',[string]$MapName='Embankment',
    [ValidateSet('Development','Shipping')][string]$Config='Development',
    [switch]$Iterate,[int]$Cores=16,[int]$Jobs=5)
. "$PSScriptRoot\settings.ps1"
Confirm-ThamesGraphicsSlot
if($Stage -notmatch '^[A-Za-z0-9_-]{1,58}$' -or $MapName -notmatch '^[A-Za-z0-9_]+$'){throw 'Use simple ASCII identifiers.'}
if(!(Test-Path -LiteralPath "$Root\Thames\Content\Thames\Maps\$MapName.umap")){throw "Unknown map $MapName"}
$Dest=Join-Path $Root "packages\$Stage"
if(Test-Path -LiteralPath "$Dest\Windows\Thames.exe"){throw 'Choose a new stage name and retain the previous test build.'}
# A Nanite Lumen shader permutation can be requested for the first time by
# the map commandlet. Rebuild any corrected material before cooking.
$matFixes=@{}
# PlaneWalk ships a cooked avatar. Refresh its displacement graph before
# cooking even when starting from the original 1.0 scene archives.
if($MapName -eq 'PlaneWalk'){$matFixes['Avatar']=$true}
foreach($prior in @("logs\Map_$MapName.log","logs\HLOD_$MapName.log")){
    if(Test-Path -LiteralPath $prior){
        foreach($problem in Select-String -LiteralPath $prior -Pattern 'Failed to compile Material /Game/Thames/Surfaces/M_([A-Za-z]+)[.]'){
            $key=$problem.Matches[0].Groups[1].Value
            if((Get-Item -LiteralPath "scripts\shaders\Surface.hlsl").LastWriteTimeUtc -gt (Get-Item -LiteralPath "Thames\Content\Thames\Surfaces\M_$key.uasset").LastWriteTimeUtc){
                $matFixes[$key]=$true
            }
        }
    }
}
if($matFixes.Count){
    $names=($matFixes.Keys|Sort-Object) -join '+'
    Write-Output "Recompiling corrected surfaces $names"
    & "$PSScriptRoot\editor.ps1" "Refresh_$Stage" '-run=SurveyBake' '-Pass=Shaders' '-AllowCommandletRendering' "-CoreLimit=$Cores" "-Only=$names"|Out-Null
    if($LASTEXITCODE -or !(Test-Path -LiteralPath "logs\Refresh_$Stage.log") -or (Select-String -LiteralPath "logs\Refresh_$Stage.log" -Pattern 'Failed to compile Material|Default Material will be used|: Error:')){
        throw "Check logs\Refresh_$Stage.log"
    }
}
$Report=Join-Path $Root "logs\Package_$Stage.log"
$Args0=@('BuildCookRun',"-project=$Proj",'-NoP4','-utf8output','-unattended','-nocompileeditor','-skipbuildeditor','-platform=Win64','-target=Thames',"-clientconfig=$Config",'-build',"-ubtargs=-MaxParallelActions=$Jobs",
    '-cook',"-map=/Game/Thames/Maps/$MapName",'-cookcultures=en+zh-Hans',"-AdditionalCookerOptions=-THBakeLights -CoreLimit=$Cores -NoAnalytics -NoCrashDialog -culture=en -NoSplash",
    '-stage','-pak','-iostore','-compressed','-package','-archive',"-archivedirectory=$Dest",'-noSign','-NoDebugInfo','-unversionedcookedcontent')
if($Iterate){$Args0+='-iterate'}
Write-Output "Building $Stage -> $Dest"
& "$UE\Build\BatchFiles\RunUAT.bat" @Args0 *> $Report
$code=$LASTEXITCODE
Get-Content -LiteralPath $Report -Tail 20 | Select-Object -Last 20
if($code -ne 0){exit $code}
$BadShaders=Select-String -LiteralPath $Report -Pattern 'Failed to compile Material|invalid ShaderMap|doesn.t have a valid ShaderMap|Default Material will be used|[.]ush:\d+:\d+: error:|Fatal error:|: Error:'
if($BadShaders){
    $BadShaders | ForEach-Object {$_.Line} | Sort-Object -Unique | Select-Object -First 12
    throw "Cook failed validation. Stage $Stage must not be distributed."
}
if(!(Test-Path -LiteralPath "$Dest\Windows\Thames.exe")){throw 'Archive missing bootstrap binary'}
$manifest=Get-ChildItem -LiteralPath "$Dest\Windows" -File -Recurse
$bytes=($manifest|Measure-Object -Property Length -Sum).Sum
[ordered]@{stage=$Stage;map=$MapName;config=$Config;files=$manifest.Count;bytes=$bytes;finished=Get-Date -Format o} |ConvertTo-Json |Set-Content -LiteralPath "$Dest\build.json" -Encoding utf8
Write-Output "$Stage ready. $bytes bytes"
