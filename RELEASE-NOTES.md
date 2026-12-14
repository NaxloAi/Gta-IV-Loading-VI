# 0.4.0

- New Rust/Tauri installer interface with RTL Persian layout and embedded offline payload.
- Four regenerated complete images; each includes the character and background together.
- Stops the fade fallback when a loading-screen native exists and reports false. Only the four named images are selected.
- The mod is still a ViceHook overlay, not a native texture replacement. ViceHook may initialize after the game's initial loading screen; replacing the original startup artwork and preserving its native animations are not yet implemented or verified in game.
- Includes WebView2 bootstrapper (network needed when WebView2 is absent), shared prerequisites installed only if absent, online/offline install and uninstall.
