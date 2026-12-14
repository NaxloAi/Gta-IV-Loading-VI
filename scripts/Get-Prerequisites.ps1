# Downloads the pinned Kerosene / ViceHook distribution and extracts the two
# shared prerequisites the mod needs.  Called by Build-Release.ps1 so both the
# offline (embedded) and online payloads contain them.
#
# Pinned exactly like Manixpcshot/vice-city-trainer, including the SHA-256 of
# the upstream archive.  Nothing is committed to git: these are third-party
# binaries fetched at build time.
param(
    [string]$Out = (Join-Path (Split-Path -Parent $PSScriptRoot) 'dist/prereq')
)

$ErrorActionPreference = 'Stop'
$uri = 'https://github.com/ACDevkit/Kerosene/releases/download/v0.11.0-alpha/Kerosene-0.11.0-alpha-larp.zip'
$expected = '62445E2197A55662655D963144290CD380A122E01D7E3689A072107523CEB257'

$hook = Join-Path $Out 'ViceHook.dll'
$loader = Join-Path $Out 'xinput1_4.dll'

function Test-PeDll([string]$path) {
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { return $false }
    $stream = [IO.File]::OpenRead($path)
    try {
        $head = New-Object byte[] 2
        return ($stream.Read($head, 0, 2) -eq 2 -and $head[0] -eq 0x4D -and $head[1] -eq 0x5A)
    } finally { $stream.Dispose() }
}

New-Item -ItemType Directory -Force -Path $Out | Out-Null
if ((Test-PeDll $hook) -and (Test-PeDll $loader)) {
    Write-Host "Prerequisites already cached in $Out"
    return
}

$work = Join-Path $env:TEMP ('gtaivloading-prereq-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $work | Out-Null
try {
    $zip = Join-Path $work 'kerosene.zip'
    Write-Host "Downloading pinned ViceHook distribution: $uri"
    Invoke-WebRequest -UseBasicParsing -Uri $uri -OutFile $zip
    $actual = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash
    if ($actual -ne $expected) { throw "ViceHook distribution SHA-256 mismatch: $actual" }

    $runtime = Join-Path $work 'runtime'
    Expand-Archive -LiteralPath $zip -DestinationPath $runtime -Force
    $foundHook = Get-ChildItem -LiteralPath $runtime -Filter 'ViceHook.dll' -Recurse -File | Select-Object -First 1
    $foundLoader = Get-ChildItem -LiteralPath $runtime -Filter 'xinput1_4.dll' -Recurse -File | Select-Object -First 1
    if (-not $foundHook -or -not $foundLoader) { throw 'Kerosene archive is missing ViceHook.dll or xinput1_4.dll' }
    if (-not (Test-PeDll $foundHook.FullName) -or -not (Test-PeDll $foundLoader.FullName)) {
        throw 'Extracted prerequisites are not Windows DLLs'
    }

    Copy-Item -LiteralPath $foundHook.FullName -Destination $hook -Force
    Copy-Item -LiteralPath $foundLoader.FullName -Destination $loader -Force
    Write-Host "Prerequisites ready: ViceHook.dll ($($foundHook.Length) bytes), xinput1_4.dll ($($foundLoader.Length) bytes)"
} finally {
    Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
}
