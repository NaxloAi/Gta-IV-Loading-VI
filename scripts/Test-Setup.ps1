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
Set-Content (Join-Path $fake 'mods/ViceHook.dll') 'fake hook'
Set-Content (Join-Path $fake 'xinput1_4.dll') 'fake loader'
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

Invoke-Launcher @('--verify')
Invoke-Launcher @('--offline', $fake)
foreach ($expected in @(
        'mods/GtaIVLoadingVI.asi',
        'mods/GtaIVLoadingVIData/GtaIVLoadingVI.ini',
        'mods/GtaIVLoadingVIData/artwork/loading_01.png',
        'mods/GtaIVLoadingVIData/artwork/loading_04.png',
        'mods/GtaIVLoadingVIData/install.version',
        'mods/GtaIVLoadingVIData/installed.manifest')) {
    if (-not (Test-Path (Join-Path $fake $expected))) { throw "missing installed file: $expected" }
}

Invoke-Launcher @('--status', $fake)
Invoke-Launcher @('--remove', $fake)
if (Test-Path (Join-Path $fake 'mods/GtaIVLoadingVI.asi')) { throw 'ASI was not removed' }
if (Test-Path (Join-Path $fake 'mods/GtaIVLoadingVIData/artwork/loading_01.png')) { throw 'artwork was not removed' }
if (-not (Test-Path (Join-Path $fake 'mods/GtaIVLoadingVIData/artwork/my_own.png'))) { throw 'user artwork was removed' }
if (-not (Test-Path (Join-Path $fake 'mods/ViceHook.dll'))) { throw 'ViceHook was removed' }
if (-not (Test-Path (Join-Path $fake 'xinput1_4.dll'))) { throw 'ASI loader was removed' }

if (-not $Keep) { Remove-Item -Recurse -Force $fake -ErrorAction SilentlyContinue }
Write-Host 'Setup test passed.'
