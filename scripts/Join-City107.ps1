[CmdletBinding()]
param([string]$Directory = (Get-Location).Path)
$ErrorActionPreference = 'Stop'
$Directory = (Resolve-Path -LiteralPath $Directory).Path
$name = 'London-in-the-Mist-City107-Win64.zip'
$expected = @(
    '0119cca4ba81ce0feb42108515524d42ff801bb36fa790c9d3af4bb8947c52ef'
    'dc884970a96ea883bf049e881961e6e03acdb255f785f52ffaa4fc2cc9ac5635'
    'a2fdc0fbd54a4aef18259014201eb20c94f1a48484a9e6bf5e67c47e4b12dd22'
    '8ce11b1e65f0f7b5b680656e7d4ea42f7300221e33d93253786817bb67b37ea1'
)
$whole = '6369e9718d4c57191f1d8f39e5a0ea3bec271dcb2ada278f0810cb58abf447d9'
$archive = Join-Path $Directory $name
$partial = "$archive.partial"
if (Test-Path -LiteralPath $archive) {
    if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -eq $whole) {
        Write-Output "Already verified: $archive"
        return
    }
    throw "A different archive already exists. It will not be overwritten: $archive"
}
if (Test-Path -LiteralPath $partial) { throw "An unfinished file already exists: $partial" }
$parts = @(1..$expected.Count | ForEach-Object { "$archive.{0:d3}" -f $_ })
for ($idx=0; $idx -lt $parts.Count; $idx++) {
    $part = $parts[$idx]
    if (!(Test-Path -LiteralPath $part -PathType Leaf)) { throw "Missing part: $part" }
    if ((Get-FileHash -LiteralPath $part -Algorithm SHA256).Hash -ne $expected[$idx]) {
        throw "Checksum mismatch. Download this part again: $part"
    }
}
$out = [System.IO.File]::Open($partial,[System.IO.FileMode]::CreateNew,[System.IO.FileAccess]::Write,[System.IO.FileShare]::None)
try {
    foreach ($part in $parts) {
        $stream = [System.IO.File]::OpenRead($part)
        try { $stream.CopyTo($out,4194304) } finally { $stream.Dispose() }
    }
} finally { $out.Dispose() }
if ((Get-FileHash -LiteralPath $partial -Algorithm SHA256).Hash -ne $whole) {
    throw "The complete archive did not pass verification. Keep all original parts."
}
[System.IO.File]::Move($partial,$archive)
Write-Output "Verified. Extract the entire ZIP before playing: $archive"
