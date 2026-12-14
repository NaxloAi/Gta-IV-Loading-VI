#include "config.h"

#include <windows.h>

namespace {
int milli(const wchar_t* section, const wchar_t* key, int def, const std::wstring& ini) {
    return GetPrivateProfileIntW(section, key, def, ini.c_str());
}

uint32_t colour(const std::wstring& ini, const wchar_t* key, uint32_t def) {
    wchar_t buf[32] = {};
    GetPrivateProfileStringW(L"Theme", key, L"", buf, 32, ini.c_str());
    if (!buf[0]) return def;
    // RRGGBB only; alpha is always opaque for the backdrop/accent.
    uint32_t value = 0;
    for (int i = 0; buf[i] && i < 6; ++i) {
        wchar_t c = buf[i];
        uint32_t digit = (c >= L'0' && c <= L'9') ? uint32_t(c - L'0')
                       : (c >= L'a' && c <= L'f') ? uint32_t(c - L'a' + 10)
                       : (c >= L'A' && c <= L'F') ? uint32_t(c - L'A' + 10) : 0u;
        value = (value << 4) | digit;
    }
    return (value << 8) | 0xFFu;
}
}  // namespace

Config loadConfig(const std::wstring& iniPath) {
    Config c;
    const auto& ini = iniPath;
    c.background = colour(ini, L"Background", c.background);
    c.accent     = colour(ini, L"Accent", c.accent);
    c.showTitle    = milli(L"Theme", L"ShowTitle", 1, ini) != 0;
    c.showProgress = milli(L"Theme", L"ShowProgress", 1, ini) != 0;

    c.drift      = milli(L"Animation", L"Drift", 1, ini) != 0;
    c.driftMilli = milli(L"Animation", L"DriftMilli", 18, ini);
    c.zoomMilli  = milli(L"Animation", L"ZoomMilli", 1060, ini);
    c.bobMilli   = milli(L"Animation", L"BobMilli", 8, ini);
    c.shakeMilli = milli(L"Animation", L"ShakeMilli", 2, ini);
    c.holdMilli  = milli(L"Animation", L"HoldMilli", 9000, ini);
    c.fadeMilli  = milli(L"Animation", L"FadeMilli", 900, ini);
    c.fadeFallback = milli(L"Animation", L"FadeFallback", 1, ini) != 0;

    c.enableMusic = milli(L"Audio", L"Enable", 1, ini) != 0;
    c.volume      = milli(L"Audio", L"Volume", 65, ini);
    if (c.volume < 0) c.volume = 0;
    if (c.volume > 100) c.volume = 100;

    wchar_t name[MAX_PATH] = {};
    GetPrivateProfileStringW(L"Audio", L"File", L"music.mp3", name, MAX_PATH, ini.c_str());
    // Keep it a plain file name: no escaping out of the data folder.
    c.musicFile = name;
    if (c.musicFile.empty() || c.musicFile.find(L'\\') != std::wstring::npos ||
        c.musicFile.find(L'/') != std::wstring::npos || c.musicFile == L"..") {
        c.musicFile = L"music.mp3";
    }

    if (c.driftMilli < 0) c.driftMilli = 0;
    if (c.driftMilli > 200) c.driftMilli = 200;
    if (c.zoomMilli < 1000) c.zoomMilli = 1000;
    if (c.zoomMilli > 1400) c.zoomMilli = 1400;
    if (c.holdMilli < 2000) c.holdMilli = 2000;
    if (c.fadeMilli < 0) c.fadeMilli = 0;
    return c;
}
