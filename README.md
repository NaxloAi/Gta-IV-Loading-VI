# GTA IV Loading VI

[فارسی](README.fa.md) · [Releases](https://github.com/NaxloAi/Gta-IV-Loading-VI/releases)

A **GTA IV-themed loading screen** for GTA VI on the **VODKA** port through **ViceHook**.
It keeps the stock slow artwork drift and the original character models, but replaces the
bright pastel scenery with a solid black, dark GTA IV-style card.

| First test batch | | | |
| --- | --- | --- | --- |
| ![Car wash](artwork/dark/loading_01.png) | ![Boat charters](artwork/dark/loading_02.png) | ![Starlet](artwork/dark/loading_03.png) | ![Gate](artwork/dark/loading_04.png) |

## Install (single portable launcher, no setup program)

1. Download `GtaIVLoadingVI-Launcher-<version>.exe` from Releases. One EXE, no installer,
   no WebView2, no .NET, no runtime to install.
2. Close the game and choose the folder that contains `vodka.exe`.
3. Pick one of:
   - **Install offline** — installs the mod version embedded inside the EXE. No internet.
   - **Install online** — queries the GitHub releases API for the latest release, downloads
     `GtaIVLoadingVI-Payload.zip` plus its `.sha256`, verifies the checksum, then installs.
   - Both modes **handle every prerequisite automatically**: if `mods/ViceHook.dll` or
     `xinput1_4.dll` is missing it is installed from the package; if it already exists it is
     **left completely untouched** (your version, other mods and settings survive). The log
     reports how many were installed and how many were kept.
   - **Uninstall mod** — removes only files listed in `installed.manifest`. Your own extra
     artwork, music, saves, `ViceHook.dll` and `xinput1_4.dll` are preserved.
   - **Status** — shows the installed version and the bundled version.

The launcher refuses to work while `vodka.exe` is running, rejects symlinked paths, and rolls
back changes if a write fails. A bilingual (Persian / English) button switches the UI language.

CLI for automation:

```bat
GtaIVLoadingVI-Launcher.exe --verify
GtaIVLoadingVI-Launcher.exe --offline "D:\Games\VODKA"
GtaIVLoadingVI-Launcher.exe --online  "D:\Games\VODKA"
GtaIVLoadingVI-Launcher.exe --status  "D:\Games\VODKA"
GtaIVLoadingVI-Launcher.exe --remove  "D:\Games\VODKA"
```

## Where files go

```
vodka.exe
xinput1_4.dll                              <- ASI loader prerequisite (installed only if missing)
mods/ViceHook.dll                          <- ViceHook prerequisite (installed only if missing)
mods/GtaIVLoadingVI.asi                    <- ViceHook plugin
mods/GtaIVLoadingVIData/GtaIVLoadingVI.ini <- theme / animation / music settings
mods/GtaIVLoadingVIData/artwork/*.png      <- dark loading cards
mods/GtaIVLoadingVIData/install.version
mods/GtaIVLoadingVIData/installed.manifest <- exact list of installed files
mods/GtaIVLoadingVIData/LICENSES.txt       <- ViceHook / Kerosene licences
mods/GtaIVLoadingVIData/music.mp3          <- optional, supplied later
```

### Prerequisites (automatic, conditional)

The payload **bundles** `ViceHook.dll` and `xinput1_4.dll` (both in the embedded offline copy and
in the online package). On install:

| State | What the launcher does |
| --- | --- |
| Missing | Copies it from the package (creating `mods/` if needed) |
| Present | **Does nothing at all** — no overwrite, no backup, no change |
| Uninstall | Prerequisites are **kept**, because other ViceHook mods share them |

The two DLLs come from the pinned
[Kerosene 0.11.0-alpha larp](https://github.com/ACDevkit/Kerosene/releases/download/v0.11.0-alpha/Kerosene-0.11.0-alpha-larp.zip)
distribution (the same source as
[Manixpcshot/vice-city-trainer](https://github.com/Manixpcshot/vice-city-trainer)), verified by
SHA-256 `62445E21…523CEB257` in `scripts/Get-Prerequisites.ps1` at build time; they are not
committed to git. The launcher itself needs no runtime at all (no WebView2, no .NET, no VC++ redist).

## What the plugin does

- Detects loading with `GET_IS_LOADING_SCREEN_ACTIVE` (fallback: screen not faded in).
- Draws an opaque black backdrop over the stock artwork each frame.
- Draws the dark card with the **same slow drift** (horizontal parallax, slight zoom, tiny
  shake), fade-in and crossfade. The character pixels come straight from the original art.
- Optional GTA IV title and a thin progress line; **F9** toggles the theme in game.
- Optional `music.mp3` playback through Windows MCI, started and stopped with the loading
  screen. The final track will be supplied later via Google Drive.

## Adding artwork in batches of 10

Drop any number of PNG/JPG files into `mods/GtaIVLoadingVIData/artwork/` and restart the game;
they are shown alphabetically and no reinstall is needed. `tools/make_dark_artwork.py` creates
the dark cards from new source artwork with GrabCut:

```bash
python -m pip install Pillow numpy opencv-python-headless
python tools/make_dark_artwork.py --preview
```

## Build and release

Windows + Visual Studio Build Tools (Desktop development with C++) + Python 3 + PowerShell 7:

```powershell
pwsh -File scripts/Build-Release.ps1
```

Output in `dist/`: the `.asi`, `GtaIVLoadingVI-Payload.zip` + checksum, and the single-file
launcher. To publish, bump `VERSION`, push, then push a matching tag such as `v0.1.0`.
GitHub Actions builds on Windows, tests offline install/uninstall, and **always publishes a
release** with the launcher, payload and checksum.

Portable tests (no Windows needed):

```bash
bash tests/run.sh
```

## Credits

Plugin structure, SDK and installer pattern learned from
[Manixpcshot/vice-city-trainer](https://github.com/Manixpcshot/vice-city-trainer) and
[Kerosene / ViceHook](https://github.com/ACDevkit/Kerosene); see
[licenses/THIRD-PARTY.md](licenses/THIRD-PARTY.md). Original artwork belongs to Rockstar
Games / Take-Two. This project is independent and ships no game files. Project code is MIT.
