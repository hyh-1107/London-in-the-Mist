[CmdletBinding()]
param([string]$Directory = (Get-Location).Path)
$ErrorActionPreference = 'Stop'
$Directory = (Resolve-Path -LiteralPath $Directory).Path
$name = 'London-in-the-Mist-City104-Win64.zip'
$expected = @(
    'e33b1f8e2a3468179b84278b627f9a13bba03d26cacd5ba55e8bf4d1a4977dda'
    '6e2fcce8110027da1f7df6a6035cbe1b9f0dd19bcaf34da010a1c108205c5205'
    'b5d778bf8270bdc8731b5bfe0b219c70d5c7fd49edbd6ba39be4971bdbe2f6f9'
    'fe67cf85e7611c4b70a705692161544e9b1e216d5b3dbaf974b9fbf070bf6ff4'
    'ad3962e2cf60cec6ff52bb42f9e4c31fc81d6a36faaa80b431900f33630e48c1'
)
$whole = '7aa2c99661507c26d7809e969d88b7b7fe3028c261cde9c20d8a9c2ef3d95b0b'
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
