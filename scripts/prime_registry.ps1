. "$PSScriptRoot\settings.ps1"
Confirm-ThamesGraphicsSlot
$log=Join-Path $Root 'logs\prime_registry.log'
$script=Join-Path $PSScriptRoot 'prime_registry.py'
# Use the full editor without the London map. The Python commandlet only
# produced a directory listing on UE 5.8.4. Keep input normalization local.
$inputCopy=Join-Path $Root 'tmp\DefaultInput.ini'
Copy-Item "$Root\Thames\Config\DefaultInput.ini" $inputCopy -Force
& $Editor $Proj /Engine/Maps/Entry "-ExecutePythonScript=$script" "-DefInputIni=$inputCopy" -unattended -NoSplash -NullRHI -NoSound -NoP4 -NoLiveCoding -NoRestoreOpenAssetTabs -NoAnalytics "-abslog=$log" *> "$Root\logs\prime_stdout.log"
if ($LASTEXITCODE -or !(Select-String -LiteralPath $log -SimpleMatch 'THAMES_REGISTRY_READY')) {
    throw "Indexing failed. See $log"
}
$cache = Get-ChildItem "$Root\Thames\Intermediate\CachedAssetRegistry" -Filter '*.ref' -File
if (!$cache) { throw "Missing file index. See $log" }
$cache | Select-Object Name,Length
