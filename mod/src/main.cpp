// GTA IV Loading VI - a ViceHook .asi plugin for the VODKA port of GTA VI.
//
// It keeps the stock loading-screen motion (a slow parallax drift) and the
// original character models, but paints the whole card in GTA IV's dark look:
// solid black behind a cut-out of the official artwork.  Every PNG/JPG in
// GtaIVLoadingVIData/artwork is one card; later batches need no rebuild.
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "main.h"  // ViceHook SDK
#include "natives.h"
#include "config.h"
#include "artwork.h"
#include "audio.h"

#pragma comment(lib, "winmm.lib")

namespace {

constexpr DWORD kToggleKey = VK_F9;

HMODULE g_module = nullptr;
std::wstring g_dataDir;
Config g_cfg;
std::vector<std::wstring> g_files;
std::vector<int> g_textures;  // -2 = not loaded yet, -1 = failed
Music g_music;

bool g_ready = false;
bool g_enabled = true;
bool g_active = false;
bool g_closing = false;
ULONGLONG g_sessionStart = 0;
ULONGLONG g_closeStart = 0;
int g_index = -1;

std::wstring moduleDir() {
    wchar_t buf[MAX_PATH] = {};
    DWORD n = GetModuleFileNameW(g_module, buf, MAX_PATH);
    std::wstring p(buf, n);
    size_t slash = p.find_last_of(L"\\/");
    return slash == std::wstring::npos ? L"" : p.substr(0, slash + 1);
}

void init() {
    g_dataDir = moduleDir() + L"GtaIVLoadingVIData\\";
    CreateDirectoryW(g_dataDir.c_str(), nullptr);
    CreateDirectoryW((g_dataDir + L"artwork").c_str(), nullptr);
    g_cfg = loadConfig(g_dataDir + L"GtaIVLoadingVI.ini");
    g_files = scanArtwork(g_dataDir + L"artwork\\");
    g_textures.assign(g_files.size(), -2);
    g_ready = true;

    char line[160];
    _snprintf_s(line, sizeof(line), _TRUNCATE,
                "GTA IV Loading VI: %zu dark cards, music %s, toggle F9",
                g_files.size(), g_cfg.enableMusic ? "on" : "off");
    logLine(line);
}

bool loadingNow() {
    if (nativeExists(loading::GET_IS_LOADING_SCREEN_ACTIVE) &&
        loading::isLoadingScreenActive()) {
        return true;
    }
    // Older game builds may not expose the loading-screen native.  A screen
    // that is not faded in is the best available fallback.
    if (g_cfg.fadeFallback && nativeExists(loading::IS_SCREEN_FADED_IN) &&
        !loading::isScreenFadedIn()) {
        return true;
    }
    return false;
}

void startSession(ULONGLONG now) {
    if (g_files.empty()) return;
    g_active = true;
    g_closing = false;
    g_sessionStart = now;
    g_index = (g_index + 1) % int(g_files.size());
    if (g_cfg.enableMusic) g_music.start(g_dataDir + g_cfg.musicFile, g_cfg.volume);
}

void endSession(ULONGLONG now) {
    if (!g_active && !g_closing) return;
    g_active = false;
    g_closing = true;
    g_closeStart = now;
}

int texture(int index) {
    if (index < 0 || index >= int(g_textures.size())) return -1;
    if (g_textures[index] == -2) {
        const std::wstring path = g_dataDir + L"artwork\\" + g_files[index];
        g_textures[index] = createTexture(utf8(path).c_str());
    }
    return g_textures[index];
}

void drawFrame(ULONGLONG now) {
    const float fade = std::max(0.05f, float(g_cfg.fadeMilli) / 1000.0f);
    const float hold = std::max(2.0f, float(g_cfg.holdMilli) / 1000.0f);
    float opacity = 1.0f;

    if (g_active) {
        float t = float(now - g_sessionStart) / 1000.0f;
        if (t > hold && g_files.size() > 1) {
            g_index = (g_index + 1) % int(g_files.size());
            g_sessionStart = now;
            t = 0.0f;
        }
        opacity = std::min(1.0f, t / fade);
    } else {
        float t = float(now - g_closeStart) / 1000.0f;
        opacity = std::max(0.0f, 1.0f - t / 0.18f);
        if (opacity <= 0.0f) {
            g_closing = false;
            g_music.stop();
            return;
        }
    }

    // Opaque black while loading; the backdrop itself fades out afterwards so
    // the game is never covered for more than a fraction of a second.
    const uint32_t backdrop = g_active
        ? g_cfg.background
        : ((g_cfg.background & 0xFFFFFF00u) | uint32_t(255.0f * opacity));
    drawRect(0.0f, 0.0f, 1.0f, 1.0f, backdrop);

    const int tex = texture(g_index);
    if (tex >= 0 && opacity > 0.0f) {
        const float elapsed = float(now - g_sessionStart) / 1000.0f;
        const float zoom = float(g_cfg.zoomMilli) / 1000.0f;
        const float pan = g_cfg.drift
            ? std::sin(elapsed * 0.42f) * float(g_cfg.driftMilli) / 1000.0f : 0.0f;
        const float bob = g_cfg.drift
            ? std::sin(elapsed * 0.61f) * float(g_cfg.bobMilli) / 1000.0f : 0.0f;
        const float shake = g_cfg.drift
            ? std::sin(elapsed * 13.0f) * float(g_cfg.shakeMilli) / 1000.0f : 0.0f;
        const float w = zoom, h = zoom;
        const float x = (1.0f - w) * 0.5f + pan + shake;
        const float y = (1.0f - h) * 0.5f + bob;
        drawImage(tex, x, y, w, h, opacity);
    }

    if (g_cfg.showTitle) {
        drawText("GTA IV", 0.045f, 0.875f, 0.030f, g_cfg.accent, 0);
        drawText("L O A D I N G", 0.045f, 0.918f, 0.016f, 0x4A5A6AFFu, 0);
    }
    if (g_cfg.showProgress && g_active) {
        const float elapsed = float(now - g_sessionStart) / 1000.0f;
        const float pulse = std::fmod(elapsed, hold) / hold;
        drawRect(0.045f, 0.958f, 0.91f, 0.0025f, 0x1B2530FFu);
        drawRect(0.045f, 0.958f, 0.91f * pulse, 0.0025f, g_cfg.accent);
    }
}

void onKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDownBefore, BOOL isUpNow) {
    if (key == kToggleKey && !wasDownBefore && !isUpNow) {
        g_enabled = !g_enabled;
        if (!g_enabled) {
            endSession(GetTickCount64());
            g_music.stop();
        }
        showNotification(g_enabled ? "GTA IV Loading VI: ON" : "GTA IV Loading VI: OFF");
    }
}

void scriptMain() {
    for (;;) {
        WAIT(0);
        if (!g_ready) init();
        const ULONGLONG now = GetTickCount64();

        const bool on = g_enabled && loadingNow();
        if (on && !g_active) startSession(now);
        else if (!on && g_active) endSession(now);

        if (g_active || g_closing) drawFrame(now);
        else g_music.stop();
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        DisableThreadLibraryCalls(module);
        scriptRegister(module, scriptMain);
        keyboardHandlerRegister(onKey);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(onKey);
        scriptUnregister(module);
    }
    return TRUE;
}
