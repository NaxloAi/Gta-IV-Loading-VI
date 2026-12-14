param(
    [string]$Launcher = "dist/GtaIVLoadingVI-Launcher.exe",
    [switch]$Keep
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

$exe = Join-Path $root $Launcher
if (-not (Test-Path $exe)) { throw "launcher not found: $exe" }

$fake = Join-Path $env:TEMP 'gtaivloading-setup-test'
Remove-Item -Recurse -Force $fake -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path (Join-Path $fake 'mods') | Out-Null
Set-Content (Join-Path $fake 'vodka.exe') 'fake game'
# Deliberately no ViceHook.dll / xinput1_4.dll: the installer must add them.
# A user file that uninstall must never touch.
New-Item -ItemType Directory -Force -Path (Join-Path $fake 'mods/GtaIVLoadingVIData/artwork') | Out-Null
Set-Content (Join-Path $fake 'mods/GtaIVLoadingVIData/artwork/my_own.png') 'mine'

function Invoke-Launcher([string[]]$arguments) {
    # The launcher is a GUI-subsystem EXE; PowerShell must be told to wait.
    $argLine = ($arguments | ForEach-Object {
        if ($_ -match '\s') { '"' + $_ + '"' } else { $_ }
    }) -join ' '
    $p = Start-Process -FilePath $exe -ArgumentList $argLine -Wait -PassThru
    if ($p.ExitCode -ne 0) { throw "launcher exit $($p.ExitCode): $($arguments -join ' ')" }
}

function Test-PeDll([string]$path) {
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { return $false }
    $stream = [IO.File]::OpenRead($path)
    try {
        $head = New-Object byte[] 2
        return ($stream.Read($head, 0, 2) -eq 2 -and $head[0] -eq 0x4D -and $head[1] -eq 0x5A)
    } finally { $stream.Dispose() }
}

Invoke-Launcher @('--verify')
Invoke-Launcher @('--offline', $fake)
foreach ($expected in @(
        'mods/GtaIVLoadingVI.asi',
        'mods/GtaIVLoadingVIData/GtaIVLoadingVI.ini',
        'mods/GtaIVLoadingVIData/artwork/loading_01.png',
        'mods/GtaIVLoadingVIData/artwork/loading_04.png',
        'mods/GtaIVLoadingVIData/install.version',
        'mods/GtaIVLoadingVIData/installed.manifest',
        'mods/ViceHook.dll',
        'xinput1_4.dll')) {
    if (-not (Test-Path (Join-Path $fake $expected))) { throw "missing installed file: $expected" }
}
$hook = Join-Path $fake 'mods/ViceHook.dll'
$loader = Join-Path $fake 'xinput1_4.dll'
if (-not (Test-PeDll $hook) -or -not (Test-PeDll $loader)) {
    throw 'bundled prerequisites are not Windows DLLs'
}

# Existing prerequisites must never be overwritten.
Set-Content -LiteralPath $hook 'MY OWN VICEHOOK' -NoNewline
Set-Content -LiteralPath $loader 'MY OWN LOADER' -NoNewline
Invoke-Launcher @('--offline', $fake)
if ((Get-Content -LiteralPath $hook -Raw) -ne 'MY OWN VICEHOOK' -or
    (Get-Content -LiteralPath $loader -Raw) -ne 'MY OWN LOADER') {
    throw 'installer overwrote existing prerequisites'
}

Invoke-Launcher @('--status', $fake)
Invoke-Launcher @('--remove', $fake)
if (Test-Path (Join-Path $fake 'mods/GtaIVLoadingVI.asi')) { throw 'ASI was not removed' }
if (Test-Path (Join-Path $fake 'mods/GtaIVLoadingVIData/artwork/loading_01.png')) { throw 'artwork was not removed' }
if (-not (Test-Path (Join-Path $fake 'mods/GtaIVLoadingVIData/artwork/my_own.png'))) { throw 'user artwork was removed' }
if ((Get-Content -LiteralPath $hook -Raw) -ne 'MY OWN VICEHOOK' -or
    (Get-Content -LiteralPath $loader -Raw) -ne 'MY OWN LOADER') {
    throw 'uninstall removed shared prerequisites'
}
if (Test-Path (Join-Path $fake 'mods/GtaIVLoadingVIData/installed.manifest')) { throw 'manifest was not removed' }

if (-not $Keep) { Remove-Item -Recurse -Force $fake -ErrorAction SilentlyContinue }
Write-Host 'Setup test passed (prerequisites installed when missing, kept when present).'
