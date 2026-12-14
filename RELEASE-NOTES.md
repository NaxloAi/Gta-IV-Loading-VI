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
  used otherwise).
- `ViceHook.dll` and `xinput1_4.dll` are not bundled. The launcher warns when they are absent.
- The overlay is a full-screen ViceHook 2D overlay; on non-16:9 windows the card is stretched
  to the window instead of letterboxed.
