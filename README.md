# GTA IV Loading VI

[فارسی](README.fa.md) · [Releases](https://github.com/NaxloAi/Gta-IV-Loading-VI/releases)

Four integrated character-and-background artworks for VODKA / ViceHook. The Rust/Tauri installer provides offline and online installation, status and removal. ViceHook and the ASI loader are installed only if missing, and preserved on removal. The setup uses WebView2; bootstrapping a missing WebView2 runtime needs network access.

**Limitation:** this is a ViceHook overlay, not native loading-screen texture replacement. ViceHook can initialize after the original startup sequence. Suppression of the game's original loading screens and native animation has not been implemented or tested on a real VODKA install. The fade fallback is disabled by default to avoid triggering outside loading screens.

To build on Windows run `scripts/Build-Release.ps1`, then run `npm install` and `npm run build` in `tauri-launcher`. Portable backend tests: `bash tests/run.sh`.
