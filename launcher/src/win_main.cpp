// GTA IV Loading VI launcher - one portable EXE, no installer, no runtime.
//
//   * Install offline : the mod version embedded in this EXE
//   * Install online  : the latest published release from GitHub (SHA-256 checked)
//   * Uninstall mod   : removes only what this mod installed
//
// CLI for automation / tests:
//   GtaIVLoadingVI-Launcher.exe --verify
//   GtaIVLoadingVI-Launcher.exe --offline|--online|--remove|--status <vodka folder>
#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#include <wchar.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shellapi.h>
#include <tlhelp32.h>

#include <algorithm>
#include <filesystem>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "core.h"
#include "win_net.h"
#include "resource.h"
#include "version.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

namespace fs = core::fs;

namespace {

constexpr UINT WM_APP_DONE = WM_APP + 1;
enum ControlId : int {
    IDC_FOLDER = 1001, IDC_BROWSE, IDC_OFFLINE, IDC_ONLINE,
    IDC_REMOVE, IDC_STATUS, IDC_LANG, IDC_LOG, IDC_TITLE, IDC_HINT
};
enum Str : int {
    S_APP, S_HINT, S_BROWSE, S_OFFLINE, S_ONLINE, S_REMOVE, S_STATUS, S_LANG,
    S_CHOOSE, S_BAD_FOLDER, S_WORKING, S_CONFIRM, S_CONFIRM_TITLE,
    S_GAME_RUNNING, S_WELCOME, S_COUNT
};

const wchar_t* const kFa[S_COUNT] = {
    L"GTA IV Loading VI - نصب مود ودکا",
    L"پوشه‌ای را انتخاب کنید که vodka.exe داخل آن است. نصب آنلاین آخرین نسخه را از گیت هاب میگیرد؛ نصب آفلاین همان نسخهٔ داخل این فایل است. حذف مود فقط فایل‌های خود مود را برمیدارد.",
    L"انتخاب پوشه / Browse",
    L"نصب آفلاین / Offline",
    L"نصب آنلاین / Online",
    L"حذف مود / Uninstall",
    L"وضعیت / Status",
    L"English",
    L"پوشهٔ ودکا را انتخاب کنید",
    L"ابتدا پوشهٔ ودکا را انتخاب کنید.",
    L"در حال انجام...",
    L"مود حذف شود؟ عکس‌ها، موزیک، سیوها و لودرهای خودتان حفظ میشوند.",
    L"حذف مود",
    L"بازی (vodka.exe) در حال اجراست؛ اول آن را ببندید.",
    L"آماده. نسخهٔ مود داخل لانچر: ",
};
const wchar_t* const kEn[S_COUNT] = {
    L"GTA IV Loading VI - VODKA mod launcher",
    L"Choose the folder that contains vodka.exe. Online install fetches the latest release from GitHub; offline install uses the copy embedded in this EXE. Uninstall only removes this mod's own files.",
    L"Browse",
    L"Install offline",
    L"Install online",
    L"Uninstall mod",
    L"Status",
    L"فارسی",
    L"Choose your VODKA folder",
    L"Choose the VODKA folder first.",
    L"Working...",
    L"Remove the mod? Your own artwork, music, saves and loaders are kept.",
    L"Uninstall mod",
    L"vodka.exe is running. Close the game first.",
    L"Ready. Bundled mod version: ",
};

bool g_fa = true;
bool g_busy = false;
HINSTANCE g_instance = nullptr;
HWND g_window = nullptr;
HWND g_folder = nullptr, g_browse = nullptr, g_offline = nullptr,
     g_online = nullptr, g_remove = nullptr, g_status = nullptr,
     g_lang = nullptr, g_log = nullptr, g_title = nullptr, g_hint = nullptr;
HFONT g_font = nullptr;
HFONT g_titleFont = nullptr;
HBRUSH g_panelBrush = nullptr, g_editBrush = nullptr;
HBITMAP g_hero = nullptr;
std::vector<uint8_t> g_payload;
std::string g_bundledVersion = LAUNCHER_VERSION;

const wchar_t* tr(Str s) { return g_fa ? kFa[s] : kEn[s]; }

std::wstring controlText(HWND h) {
    int n = GetWindowTextLengthW(h);
    std::wstring s(n + 1, L'\0');
    GetWindowTextW(h, &s[0], n + 1);
    s.resize(n);
    return s;
}

std::vector<uint8_t> bundledPayload() {
    HRSRC found = FindResourceW(nullptr, MAKEINTRESOURCEW(IDR_PAYLOAD), RT_RCDATA);
    if (!found) return {};
    HGLOBAL loaded = LoadResource(nullptr, found);
    if (!loaded) return {};
    DWORD size = SizeofResource(nullptr, found);
    const void* data = LockResource(loaded);
    if (!data || !size) return {};
    const uint8_t* bytes = static_cast<const uint8_t*>(data);
    return {bytes, bytes + size};
}

void logW(const std::wstring& line) {
    if (!g_log) return;
    int length = GetWindowTextLengthW(g_log);
    SendMessageW(g_log, EM_SETSEL, length, length);
    std::wstring text = line + L"\r\n";
    SendMessageW(g_log, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(text.c_str()));
    SendMessageW(g_log, EM_SCROLLCARET, 0, 0);
}

std::wstring formatResult(const core::Result& r) {
    std::wstring out = (r.ok ? L"[OK] " : L"[ERROR] ") + net::widen(r.message);
    if (r.ok && (r.prerequisitesInstalled || r.prerequisitesKept)) {
        out += L"\r\n[+] پیشنیازها: " + std::to_wstring(r.prerequisitesInstalled) +
               L" نصب شد، " + std::to_wstring(r.prerequisitesKept) +
               L" از قبل بود و دست نخورد / prerequisites: " +
               std::to_wstring(r.prerequisitesInstalled) + L" installed, " +
               std::to_wstring(r.prerequisitesKept) + L" kept";
    }
    for (const std::string& warning : r.warnings)
        out += L"\r\n[!] " + net::widen(warning);
    return out;
}

bool fetchOnline(std::vector<uint8_t>& payload, std::string& error) {
    std::vector<uint8_t> release;
    if (!net::get(core::latestReleaseUrl(), release, 1024u * 1024u, error)) {
        error = "release list: " + error;
        return false;
    }
    const std::string json(release.begin(), release.end());
    const std::string sumUrl = core::findAssetUrl(json, core::kChecksumAsset);
    const std::string zipUrl = core::findAssetUrl(json, core::kPayloadAsset);
    if (sumUrl.empty() || zipUrl.empty()) {
        error = "this release has no payload/checksum assets";
        return false;
    }
    std::vector<uint8_t> sum;
    if (!net::get(sumUrl, sum, 512, error)) { error = "checksum: " + error; return false; }
    std::vector<uint8_t> zip;
    if (!net::get(zipUrl, zip, core::kMaxPayloadBytes, error)) {
        error = "payload: " + error;
        return false;
    }
    if (!core::checksumMatches(zip, std::string(sum.begin(), sum.end()))) {
        error = "SHA-256 mismatch - download refused";
        return false;
    }
    core::Result checked = core::verify(zip);
    if (!checked.ok) { error = checked.message; return false; }
    payload = std::move(zip);
    return true;
}

bool gameRunning(const fs::path& root) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return true;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    const std::wstring wanted = (root / L"vodka.exe").wstring();
    bool running = false;
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, L"vodka.exe") != 0) continue;
            HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID);
            if (!process) { running = true; break; }
            wchar_t path[32768];
            DWORD length = 32768;
            if (QueryFullProcessImageNameW(process, 0, path, &length) &&
                _wcsicmp(path, wanted.c_str()) == 0) {
                running = true;
            }
            CloseHandle(process);
            if (running) break;
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return running;
}

std::wstring defaultFolder() {
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    fs::path here = fs::path(exe).parent_path();
    for (const fs::path& candidate : {here, here.parent_path(), fs::current_path()}) {
        std::error_code ec;
        if (fs::is_regular_file(candidate / L"vodka.exe", ec)) return candidate.wstring();
    }
    return {};
}

void applyLang() {
    SetWindowTextW(g_window, tr(S_APP));
    SetWindowTextW(g_title, tr(S_APP));
    SetWindowTextW(g_hint, tr(S_HINT));
    SetWindowTextW(g_browse, tr(S_BROWSE));
    SetWindowTextW(g_offline, tr(S_OFFLINE));
    SetWindowTextW(g_online, tr(S_ONLINE));
    SetWindowTextW(g_remove, tr(S_REMOVE));
    SetWindowTextW(g_status, tr(S_STATUS));
    SetWindowTextW(g_lang, tr(S_LANG));
}

void setBusy(bool busy) {
    g_busy = busy;
    for (HWND b : {g_browse, g_offline, g_online, g_remove, g_status})
        EnableWindow(b, !busy);
}

enum class Op { Offline, Online, Remove, Status };

void runOperation(Op op, fs::path root) {
    core::Result result;
    if (op == Op::Offline) {
        result = core::install(root, g_payload, g_bundledVersion);
    } else if (op == Op::Online) {
        std::vector<uint8_t> payload;
        std::string error;
        if (!fetchOnline(payload, error)) {
            result.ok = false;
            result.message = "Online download failed: " + error;
        } else {
            result = core::install(root, payload, g_bundledVersion);
        }
    } else if (op == Op::Remove) {
        result = core::uninstall(root);
    } else {
        result = core::state(root, g_bundledVersion);
    }
    auto* text = new std::wstring(formatResult(result));
    PostMessageW(g_window, WM_APP_DONE, 0, reinterpret_cast<LPARAM>(text));
}

void startOperation(Op op) {
    if (g_busy) return;
    const std::wstring folder = controlText(g_folder);
    if (folder.empty()) { logW(tr(S_BAD_FOLDER)); return; }
    fs::path root(folder);
    if (op != Op::Status && gameRunning(root)) { logW(tr(S_GAME_RUNNING)); return; }
    if (op == Op::Remove &&
        MessageBoxW(g_window, tr(S_CONFIRM), tr(S_CONFIRM_TITLE),
                    MB_YESNO | MB_ICONQUESTION) != IDYES) return;

    setBusy(true);
    logW(tr(S_WORKING));
    std::thread([op, root]() { runOperation(op, root); }).detach();
}

void browseFolder() {
    BROWSEINFOW info{};
    info.hwndOwner = g_window;
    info.lpszTitle = tr(S_CHOOSE);
    info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    LPITEMIDLIST selected = SHBrowseForFolderW(&info);
    if (!selected) return;
    wchar_t path[MAX_PATH] = {};
    if (SHGetPathFromIDListW(selected, path)) SetWindowTextW(g_folder, path);
    CoTaskMemFree(selected);
}

void layout(int width, int height) {
    const int x = 322, pad = 24, w = std::max(200, width - x - pad);
    MoveWindow(g_title, x, 28, w, 38, TRUE);
    MoveWindow(g_hint, x, 76, w, 65, TRUE);
    MoveWindow(g_folder, x, 153, w - 112, 32, TRUE);
    MoveWindow(g_browse, x + w - 104, 153, 104, 32, TRUE);
    const int half = (w - 10) / 2;
    MoveWindow(g_offline, x, 202, half, 43, TRUE);
    MoveWindow(g_online, x + half + 10, 202, half, 43, TRUE);
    MoveWindow(g_remove, x, 255, half, 36, TRUE);
    MoveWindow(g_status, x + half + 10, 255, half, 36, TRUE);
    MoveWindow(g_lang, x + w - 110, 300, 110, 30, TRUE);
    MoveWindow(g_log, x, 342, w, std::max(60, height - 360), TRUE);
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
    case WM_CREATE: {
        const DWORD editStyle = WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL;
        const DWORD buttonStyle = WS_CHILD | WS_VISIBLE | BS_OWNERDRAW;
        const DWORD staticStyle = WS_CHILD | WS_VISIBLE | SS_LEFT;
        const DWORD logStyle = WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL |
                              ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL;
        g_title = CreateWindowExW(0, L"STATIC", L"", staticStyle, 0, 0, 0, 0,
                                  hwnd, (HMENU)IDC_TITLE, g_instance, nullptr);
        g_hint = CreateWindowExW(0, L"STATIC", L"", staticStyle, 0, 0, 0, 0,
                                 hwnd, (HMENU)IDC_HINT, g_instance, nullptr);
        g_folder = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", editStyle, 0, 0, 0, 0,
                                   hwnd, (HMENU)IDC_FOLDER, g_instance, nullptr);
        g_browse = CreateWindowExW(0, L"BUTTON", L"", buttonStyle, 0, 0, 0, 0,
                                   hwnd, (HMENU)IDC_BROWSE, g_instance, nullptr);
        g_offline = CreateWindowExW(0, L"BUTTON", L"", buttonStyle, 0, 0, 0, 0,
                                    hwnd, (HMENU)IDC_OFFLINE, g_instance, nullptr);
        g_online = CreateWindowExW(0, L"BUTTON", L"", buttonStyle, 0, 0, 0, 0,
                                   hwnd, (HMENU)IDC_ONLINE, g_instance, nullptr);
        g_remove = CreateWindowExW(0, L"BUTTON", L"", buttonStyle, 0, 0, 0, 0,
                                   hwnd, (HMENU)IDC_REMOVE, g_instance, nullptr);
        g_status = CreateWindowExW(0, L"BUTTON", L"", buttonStyle, 0, 0, 0, 0,
                                   hwnd, (HMENU)IDC_STATUS, g_instance, nullptr);
        g_lang = CreateWindowExW(0, L"BUTTON", L"", buttonStyle, 0, 0, 0, 0,
                                 hwnd, (HMENU)IDC_LANG, g_instance, nullptr);
        g_log = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", logStyle, 0, 0, 0, 0,
                                hwnd, (HMENU)IDC_LOG, g_instance, nullptr);

        g_panelBrush = CreateSolidBrush(RGB(20, 19, 30));
        g_editBrush = CreateSolidBrush(RGB(31, 30, 45));
        g_hero = LoadBitmapW(g_instance, MAKEINTRESOURCEW(IDB_HERO));
        g_titleFont = CreateFontW(25, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
                                  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                  DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        g_font = CreateFontW(17, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        for (HWND control : {g_title, g_hint, g_folder, g_browse, g_offline, g_online,
                             g_remove, g_status, g_lang, g_log})
            SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
        SendMessageW(g_title, WM_SETFONT, reinterpret_cast<WPARAM>(g_titleFont), TRUE);
        SendMessageW(g_log, EM_LIMITTEXT, 0x10000, 0);

        applyLang();
        SetWindowTextW(g_folder, defaultFolder().c_str());
        logW(std::wstring(tr(S_WELCOME)) + net::widen(g_bundledVersion));
        logW(g_fa ? L"گیت هاب: NaxloAi/Gta-IV-Loading-VI"
                  : L"GitHub: NaxloAi/Gta-IV-Loading-VI");
        return 0;
    }
    case WM_GETMINMAXINFO: {
        auto* info = reinterpret_cast<MINMAXINFO*>(lparam);
        info->ptMinTrackSize.x = 760; info->ptMinTrackSize.y = 540;
        return 0;
    }
    case WM_ERASEBKGND: {
        HDC dc = reinterpret_cast<HDC>(wparam); RECT r; GetClientRect(hwnd, &r);
        FillRect(dc, &r, g_panelBrush);
        if (g_hero) {
            HDC mem = CreateCompatibleDC(dc); HGDIOBJ old = SelectObject(mem, g_hero);
            SetStretchBltMode(dc, HALFTONE);
            StretchBlt(dc, 0, 0, 298, r.bottom, mem, 0, 0, 480, 480, SRCCOPY);
            SelectObject(mem, old); DeleteDC(mem);
        }
        HBRUSH accent = CreateSolidBrush(RGB(201, 98, 153));
        RECT line = {298, 0, 301, r.bottom}; FillRect(dc, &line, accent); DeleteObject(accent);
        return 1;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT: {
        HDC dc = reinterpret_cast<HDC>(wparam);
        SetTextColor(dc, RGB(235, 229, 239));
        SetBkColor(dc, message == WM_CTLCOLOREDIT || reinterpret_cast<HWND>(lparam) == g_log
                       ? RGB(31, 30, 45) : RGB(20, 19, 30));
        return reinterpret_cast<LRESULT>(message == WM_CTLCOLOREDIT || reinterpret_cast<HWND>(lparam) == g_log
                                          ? g_editBrush : g_panelBrush);
    }
    case WM_DRAWITEM: {
        auto* item = reinterpret_cast<DRAWITEMSTRUCT*>(lparam);
        if (item->CtlType != ODT_BUTTON) break;
        bool primary = item->CtlID == IDC_OFFLINE || item->CtlID == IDC_ONLINE;
        COLORREF color = primary ? RGB(137, 64, 120) : RGB(49, 46, 65);
        if (item->itemState & ODS_SELECTED) color = RGB(91, 58, 101);
        if (item->itemState & ODS_DISABLED) color = RGB(52, 49, 57);
        HBRUSH brush = CreateSolidBrush(color); FillRect(item->hDC, &item->rcItem, brush); DeleteObject(brush);
        wchar_t label[256]; GetWindowTextW(item->hwndItem, label, 256);
        SetBkMode(item->hDC, TRANSPARENT); SetTextColor(item->hDC, RGB(248, 241, 248));
        HGDIOBJ old = SelectObject(item->hDC, g_font);
        DrawTextW(item->hDC, label, -1, &item->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(item->hDC, old);
        if (item->itemState & ODS_FOCUS) DrawFocusRect(item->hDC, &item->rcItem);
        return TRUE;
    }
    case WM_SIZE:
        layout(LOWORD(lparam), HIWORD(lparam));
        return 0;
    case WM_COMMAND:
        if (HIWORD(wparam) == BN_CLICKED) {
            switch (LOWORD(wparam)) {
            case IDC_BROWSE: browseFolder(); return 0;
            case IDC_OFFLINE: startOperation(Op::Offline); return 0;
            case IDC_ONLINE: startOperation(Op::Online); return 0;
            case IDC_REMOVE: startOperation(Op::Remove); return 0;
            case IDC_STATUS: startOperation(Op::Status); return 0;
            case IDC_LANG:
                g_fa = !g_fa;
                applyLang();
                logW(g_fa ? L"زبان: فارسی" : L"Language: English");
                return 0;
            }
        }
        break;
    case WM_APP_DONE: {
        std::unique_ptr<std::wstring> text(reinterpret_cast<std::wstring*>(lparam));
        if (text) logW(*text);
        setBusy(false);
        return 0;
    }
    case WM_DESTROY:
        if (g_font) DeleteObject(g_font);
        if (g_titleFont) DeleteObject(g_titleFont);
        if (g_hero) DeleteObject(g_hero);
        if (g_panelBrush) DeleteObject(g_panelBrush);
        if (g_editBrush) DeleteObject(g_editBrush);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

void consolePrint(const std::string& text) {
    HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!handle && AttachConsole(ATTACH_PARENT_PROCESS))
        handle = GetStdHandle(STD_OUTPUT_HANDLE);
    if (handle && handle != INVALID_HANDLE_VALUE) {
        const std::string line = text + "\n";
        DWORD written = 0;
        WriteFile(handle, line.data(), DWORD(line.size()), &written, nullptr);
    } else {
        MessageBoxA(nullptr, text.c_str(), "GTA IV Loading VI", MB_OK | MB_ICONINFORMATION);
    }
}

void printResult(const core::Result& r) {
    consolePrint(r.message);
    for (const std::string& warning : r.warnings) consolePrint("warning: " + warning);
}

int cli(const std::vector<std::wstring>& args) {
    if (args[0] == L"--verify") {
        core::Result checked = core::verify(g_payload);
        if (!checked.ok || checked.version != LAUNCHER_VERSION) {
            consolePrint("FAIL: " + checked.message + " (expected " LAUNCHER_VERSION ")");
            return 1;
        }
        consolePrint("OK: bundled payload " + checked.version + ", " +
                     std::to_string(g_payload.size()) + " bytes");
        return 0;
    }
    if (args.size() < 2) {
        consolePrint("Use --verify, or --offline, --online, --remove, --status with a folder.");
        return 2;
    }
    const fs::path root(args[1]);
    if (args[0] == L"--offline") {
        core::Result r = core::install(root, g_payload, g_bundledVersion);
        printResult(r);
        return r.ok ? 0 : 1;
    }
    if (args[0] == L"--online") {
        std::vector<uint8_t> payload;
        std::string error;
        if (!fetchOnline(payload, error)) {
            consolePrint("Online download failed: " + error);
            return 1;
        }
        core::Result r = core::install(root, payload, g_bundledVersion);
        printResult(r);
        return r.ok ? 0 : 1;
    }
    if (args[0] == L"--remove") {
        core::Result r = core::uninstall(root);
        printResult(r);
        return r.ok ? 0 : 1;
    }
    if (args[0] == L"--status") {
        core::Result r = core::state(root, g_bundledVersion);
        printResult(r);
        return r.ok ? 0 : 1;
    }
    consolePrint("Unknown command: " + net::narrow(args[0]));
    return 2;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    g_instance = instance;
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<std::wstring> args;
    if (argv) {
        for (int i = 1; i < argc; ++i) args.emplace_back(argv[i]);
        LocalFree(argv);
    }

    g_payload = bundledPayload();
    core::Result checked = core::verify(g_payload);
    if (checked.ok) g_bundledVersion = checked.version;

    if (!args.empty()) {
        int code = cli(args);
        CoUninitialize();
        return code;
    }

    WNDCLASSW wc{};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.lpszClassName = L"GtaIVLoadingVILauncher";
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    if (!RegisterClassW(&wc)) { CoUninitialize(); return 1; }

    g_window = CreateWindowExW(0, wc.lpszClassName, tr(S_APP),
                               WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                               CW_USEDEFAULT, CW_USEDEFAULT, 900, 600,
                               nullptr, nullptr, instance, nullptr);
    if (!g_window) { CoUninitialize(); return 1; }
    ShowWindow(g_window, SW_SHOWNORMAL);
    UpdateWindow(g_window);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    CoUninitialize();
    return 0;
}
