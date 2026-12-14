#include "audio.h"

#include <windows.h>
#include <mmsystem.h>

void Music::start(const std::wstring& path, int volume) {
    stop();
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return;

    const std::wstring cmd = L"open \"" + path + L"\" type mpegvideo alias gtaivload";
    if (mciSendStringW(cmd.c_str(), nullptr, 0, nullptr) != 0) return;
    open_ = true;

    wchar_t vol[64];
    swprintf(vol, 64, L"setaudio gtaivload volume to %d", volume * 10);
    mciSendStringW(vol, nullptr, 0, nullptr);
    mciSendStringW(L"play gtaivload repeat", nullptr, 0, nullptr);
}

void Music::stop() {
    if (!open_) return;
    mciSendStringW(L"stop gtaivload", nullptr, 0, nullptr);
    mciSendStringW(L"close gtaivload", nullptr, 0, nullptr);
    open_ = false;
}
