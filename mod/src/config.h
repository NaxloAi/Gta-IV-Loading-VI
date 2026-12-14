#pragma once
#include <string>
#include <cstdint>

struct Config {
    // GTA IV dark card: solid black behind the original character art.
    uint32_t background = 0x000000FF;
    uint32_t accent     = 0x6E8CA8FF;
    bool showTitle      = true;
    bool showProgress   = true;

    // "same movement" as the stock loading artwork: a slow parallax drift,
    // a tiny zoom and an almost imperceptible shake.
    bool  drift         = true;
    int   driftMilli    = 18;     // 0.018 of the screen width per second
    int   zoomMilli     = 1060;   // 1.06x
    int   bobMilli      = 8;      // 0.008 of the screen height
    int   shakeMilli    = 2;      // 0.002 of the screen width
    int   holdMilli     = 9000;   // seconds per artwork
    int   fadeMilli     = 900;    // crossfade duration

    bool  enableMusic   = true;
    int   volume        = 65;     // 0..100
    bool  fadeFallback  = false;   // also show on a faded-out screen
    std::wstring musicFile = L"music.mp3";
};

Config loadConfig(const std::wstring& iniPath);
