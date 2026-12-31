[CmdletBinding()]
param([string]$Directory = (Get-Location).Path)
$ErrorActionPreference = 'Stop'
$Directory = (Resolve-Path -LiteralPath $Directory).Path
$name = 'London-in-the-Mist-City105-Win64.7z'
$expected = @(
    'bab5a5fa628dfe0a767f7ec0b862ee66b31ecd5408890666f93b75e3e199bb78'
    '3f93a87667bbd50462d3a01f8d6a224c8d3fe0ba81cba5299bb251da7d24fe86'
    '36863f59d1c905c9a4b5d352005700ef3264985586b066e30475e649baeda4ed'
    '5c7d57c125cdc6d2483a5572bc7a838eb24769928665e23b7561f68715a4012b'
)
$whole = '1e81ece01fba197bb85670c515bd9b0e0ca89af0f0db1b4527ff6996b097f41b'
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
Write-Output "Verified. Extract the entire 7z file before playing: $archive"
