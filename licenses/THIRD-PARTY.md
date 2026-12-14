# Third-party material

## ViceHook SDK

`sdk/vicehook/` contains the ViceHook SDK headers and export definition copied from
[Manixpcshot/vice-city-trainer](https://github.com/Manixpcshot/vice-city-trainer), which in turn
bundles them from the [Kerosene](https://github.com/ACDevkit/Kerosene) ViceHook distribution.
See `sdk/vicehook/LICENSE`, `sdk/vicehook/NOTICE.md` and `licenses/ViceHook-LICENSE.txt`.

`mod/src/natives.h` uses three native ids from the generated GTA VI NativeDB header
(ScriptHook VI, CC BY 4.0). ViceHook resolves ids against the running game, so the plugin
calls `nativeExists()` first and falls back to screen-fade detection.

## Installer / plugin pattern

The installer layout (`mods/*.asi`, `mods/<Mod>Data/`, `xinput1_4.dll` loader,
`install.version`), the online/offline/uninstall flow, SHA-256 sidecar verification and
release-by-tag workflow follow the conventions of
[Manixpcshot/vice-city-trainer](https://github.com/Manixpcshot/vice-city-trainer). This project
uses its own C++ implementation; no trainer source code is copied.

## Bundled prerequisites (not committed to git)

`scripts/Get-Prerequisites.ps1` downloads the pinned
[Kerosene 0.11.0-alpha larp](https://github.com/ACDevkit/Kerosene/releases/download/v0.11.0-alpha/Kerosene-0.11.0-alpha-larp.zip)
distribution at build time, verifies
SHA-256 `62445E2197A55662655D963144290CD380A122E01D7E3689A072107523CEB257`, and puts
`mods/ViceHook.dll` + `xinput1_4.dll` into the payload. This follows
[Manixpcshot/vice-city-trainer](https://github.com/Manixpcshot/vice-city-trainer). The launcher
installs them only when missing and never removes them on uninstall. The notices are shipped
inside the payload as `mods/GtaIVLoadingVIData/LICENSES.txt`.

## Artwork

The four source images in `artwork/source/` are GTA VI loading-screen artwork supplied by the
user for this mod. Character artwork and all GTA trademarks belong to Rockstar Games /
Take-Two Interactive. `artwork/dark/` contains edited versions with the background replaced by
solid black. No game files, executables or dumps are included in this repository.

## Launcher

No third-party libraries: Win32, WinHTTP and the C++17 standard library only. The SHA-256,
ZIP reader and minimal release-JSON parser are implemented in `launcher/src/core.cpp`.
