// Only the GTA VI natives this mod needs.  Ids come from the ViceHook SDK's
// generated natives.h (GTA VI NativeDB, CC BY 4.0) for the Xbox Series
// 1.0.2.1 build.  ViceHook binds an id to a handler in the running game, so
// always ask nativeExists() before calling one.
#pragma once
#include "nativecaller.h"

namespace loading {
constexpr uint64_t GET_IS_LOADING_SCREEN_ACTIVE = 0x6F9A64F38E2B40A7ull;
constexpr uint64_t IS_SCREEN_FADED_OUT          = 0x20D007B80AB8D37Full;
constexpr uint64_t IS_SCREEN_FADED_IN           = 0x0430B50DC8065BD9ull;

inline BOOL isLoadingScreenActive() {
    return vh::invoke<BOOL>(GET_IS_LOADING_SCREEN_ACTIVE);
}
inline BOOL isScreenFadedOut() {
    return vh::invoke<BOOL>(IS_SCREEN_FADED_OUT);
}
inline BOOL isScreenFadedIn() {
    return vh::invoke<BOOL>(IS_SCREEN_FADED_IN);
}
}  // namespace loading
