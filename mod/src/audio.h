#pragma once
#include <string>

// Optional loading-screen music through Windows MCI (no extra DLLs).
// The user drops e.g. music.mp3 into the mod data folder; until then this is
// a no-op and the mod is fully silent.
class Music {
public:
    void start(const std::wstring& path, int volume);
    void stop();
    bool playing() const { return open_; }

private:
    bool open_ = false;
};
