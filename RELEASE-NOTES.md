# 0.3.0 — dark neon artwork and redesigned launcher

- Four background illustrations generated in dark neon and composited with the supplied characters.
- Redesigned C++ launcher with artwork and a dark, colour-accented interface.
- Removed the additional title and progress bar from the loading overlay.
- The plugin uses an overlay and simulated motion, not native texture replacement; in-game
  timing and compatibility have not been tested on an actual VODKA installation.
- Prerequisites are bundled and installed only when missing; shared files survive uninstall.

# 0.2.0 - automatic prerequisites

- The launcher now installs **all prerequisites itself**: `mods/ViceHook.dll` and
  `xinput1_4.dll` are bundled in both the embedded offline payload and the online
  release package.
- Conditional behaviour: missing files are installed; existing files are **never
  overwritten, backed up or changed**. The install log reports
  "N installed, M already present (left untouched)".
- Uninstall keeps the shared prerequisites (other ViceHook mods may need them);
  they are deliberately excluded from `installed.manifest`.
- `scripts/Get-Prerequisites.ps1` downloads the pinned Kerosene 0.11.0-alpha larp
  distribution at build time and verifies its SHA-256, mirroring
  Manixpcshot/vice-city-trainer. Third-party binaries are not committed to git.
- `LICENSES.txt` with the ViceHook / Kerosene notices ships inside the mod data folder.
- Portable core tests now cover both cases (missing prerequisites installed,
  existing prerequisites preserved, kept on uninstall): 36 checks, all passing.
- `Status` also reports whether ViceHook and the ASI loader are present.

# 0.1.0 - first test build

- Four GTA VI loading artworks converted to the dark GTA IV theme: the character and held
  props are kept exactly as drawn, the background is solid black, and the bottom frame line
  dissolves into black instead of ending abruptly.
- ViceHook `.asi` plugin (`mods/GtaIVLoadingVI.asi`): opaque black loading card, original
  slow drift/zoom/shake motion, crossfades, GTA IV title + progress line, F9 toggle.
- Data folder with INI settings and an `artwork/` folder: drop in more PNG/JPG cards in
  batches of 10, no rebuild or reinstall needed.
- Optional `music.mp3` playback scaffold (Windows MCI). The final track will be supplied
  later through Google Drive; until then the mod is silent.
- Single portable C++ launcher (no setup program, no runtime dependencies):
  - Install offline: version embedded in the EXE
  - Install online: latest GitHub release + SHA-256 verification
  - Uninstall: removes only files in `installed.manifest`, keeps user artwork/music/saves/
    ViceHook/loaders
  - Status, bilingual UI, CLI (`--verify`, `--offline`, `--online`, `--remove`, `--status`)
- Portable core tested on Linux (`bash tests/run.sh`, 29 checks).
- GitHub Actions builds the plugin, payload and launcher on Windows, tests offline
  install/uninstall, and publishes the release on every `v*` tag.

## Known limits

- In-game behaviour has not been verified on a real VODKA installation yet; it needs a test
  run with the game build that exposes `GET_IS_LOADING_SCREEN_ACTIVE` (the fade fallback is
  used otherwise). The installer, including prerequisite handling, **is** verified on Linux
  and in Windows CI.
- The overlay is a full-screen ViceHook 2D overlay; on non-16:9 windows the card is stretched
  to the window instead of letterboxed.
