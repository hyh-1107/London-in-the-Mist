param(
    [Parameter(Mandatory)][string]$Run,
    [string]$Stage,
    [ValidateSet('Route11','Turns11','Garden15','Across15')][string]$Walk='Route11',
    [string]$UserDir,
    [switch]$LegacyStreaming,
    [switch]$LegacyVegetation,
    [switch]$CellEvents,
    [switch]$NoWalkPacing,
    [ValidateSet(0,16,181)][int]$WalkProbe=0,
    [ValidateSet('Watch','Burst','Paced')][string]$MeshProbe,
    [switch]$JsonLights,
    [switch]$FullTrace,
    [switch]$BufferedClips,
    [switch]$VerifyClips
)
$ErrorActionPreference='Stop'
$flags=@('-THRes=2','-THQuality=0','-THAA=0','-THFG=0','-THSky=3',
    '-THSeconds=0','-THWarm=5','-THInterface','-NoShaderWorkerDebug')
if($Walk -ne 'Across15'){$flags+='-THVelocity=300'}
switch($Walk){
    'Route11' {$flags+=@('-THRoute=11','-THAt=208','-THMetres=80')}
    'Turns11' {$flags+=@('-THRoute=11','-THAt=24','-THMetres=354','-THTurns','-THInterval=9')}
    'Garden15' {$flags+=@('-THRoute=15','-THAt=270','-THMetres=109')}
    'Across15' {$flags+=@('-THRoute=15','-THAt=1','-THMetres=740','-THVelocity=450',
        '-THBack=377','-THTurns','-THInterval=13')}
}
if($UserDir){$flags+="-UserDir=$UserDir"}
if($LegacyStreaming){$flags+='-THLegacyStreaming'}
if($NoWalkPacing){$flags+='-THNoWalkPacing'}
if($WalkProbe -and $LegacyStreaming){throw 'WalkProbe requires staged streaming.'}
if($CellEvents -or $WalkProbe -or $MeshProbe){$flags+='-THCellEvents'}
if($WalkProbe){$flags+="-THWalkProbe=$WalkProbe"}
if($LegacyVegetation){$flags+='-THLegacyVegetation'}
if($VerifyClips -and $BufferedClips){throw 'VerifyClips requires compact storage.'}
if($VerifyClips){$flags+='-THVerifyClips'}
if($BufferedClips){$flags+='-THBufferedClips'}
if($JsonLights){$flags+="-THJsonLights"}
if($MeshProbe){
    if($Walk -ne 'Route11' -or $LegacyStreaming -or $WalkProbe -or !$Stage){
        throw 'MeshProbe requires a staged Route11 package with default streaming sources.'
    }
    if($Run -notmatch '^[A-Za-z0-9_-]+$'){throw 'Use a fresh, simple run name.'}
    $base=Split-Path $PSScriptRoot
    $ids=@(Import-Csv -LiteralPath "$base\docs\benchmarks\walk-meshes.csv" | ForEach-Object { $_.mesh })
    if($ids.Count -ne 14 -or ($ids | Where-Object {$_ -cnotmatch '^W_[0-9a-f]{22}$'}) -or
        @($ids | Sort-Object -Unique).Count -ne 14){throw 'Invalid mesh inventory.'}
    $capture=New-Item -ItemType Directory -Path "$base\captures\$Run"
    Set-Content -LiteralPath (Join-Path $capture.FullName 'walk-meshes.txt') -Value $ids -Encoding ASCII
    $flags+="-THMeshProbe=$MeshProbe"
}
$opts=@{Run=$Run; Width=1920; Height=1080; ParamsUE=$flags}
if($FullTrace){$opts.FullTrace=$true}
if($Stage){$opts.Stage=$Stage}else{$opts.EditorGame=$true}
& "$PSScriptRoot\trial.ps1" @opts
if($LASTEXITCODE){exit $LASTEXITCODE}
$folder=Join-Path (Split-Path $PSScriptRoot) "captures\$Run"
$frames=Import-Csv "$folder\frames.csv" | Where-Object phase -eq 1
if(!$frames -or ($frames | Where-Object { $_.out_x -ne '1920' -or $_.out_y -ne '1080' })){
    throw 'Measured frames must be 1920 x 1080.'
}
