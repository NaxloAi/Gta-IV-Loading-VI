#include "win_net.h"

#include <windows.h>
#include <winhttp.h>

#include <algorithm>

#pragma comment(lib, "winhttp.lib")

#ifndef WINHTTP_OPTION_REDIRECT_POLICY
#define WINHTTP_OPTION_REDIRECT_POLICY 88
#endif
#ifndef WINHTTP_OPTION_REDIRECT_POLICY_NEVER
#define WINHTTP_OPTION_REDIRECT_POLICY_NEVER 0
#endif

namespace net {

std::wstring widen(const std::string& text) { return widen(text.c_str()); }

std::wstring widen(const char* text) {
    if (!text) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, text, -1, nullptr, 0);
    if (n <= 1) return {};
    std::wstring out(n - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text, -1, &out[0], n);
    return out;
}

std::string narrow(const std::wstring& text) {
    if (text.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), nullptr, 0, nullptr, nullptr);
    std::string out(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), &out[0], n, nullptr, nullptr);
    return out;
}

namespace {
bool trustedRedirect(const std::wstring& url) {
    const std::wstring prefix = L"https://";
    if (url.compare(0, prefix.size(), prefix) != 0) return false;
    size_t slash = url.find(L'/', prefix.size());
    std::wstring authority = url.substr(prefix.size(), slash == std::wstring::npos
                                                          ? std::wstring::npos
                                                          : slash - prefix.size());
    if (authority.empty() || authority.find(L'@') != std::wstring::npos) return false;
    std::wstring host = authority.substr(0, authority.find(L':'));
    if (host == L"github.com" || host == L"api.github.com") return true;
    const std::wstring suffix = L"githubusercontent.com";
    return host.size() > suffix.size() + 1 &&
           host.compare(host.size() - suffix.size(), suffix.size(), suffix) == 0 &&
           host[host.size() - suffix.size() - 1] == L'.';
}

bool headerText(HINTERNET request, DWORD what, std::wstring& out) {
    DWORD bytes = 0;
    WinHttpQueryHeaders(request, what, WINHTTP_HEADER_NAME_BY_INDEX,
                        nullptr, &bytes, WINHTTP_NO_HEADER_INDEX);
    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER || bytes == 0) return false;
    std::wstring buffer(bytes / sizeof(wchar_t) + 1, L'\0');
    if (!WinHttpQueryHeaders(request, what, WINHTTP_HEADER_NAME_BY_INDEX,
                             &buffer[0], &bytes, WINHTTP_NO_HEADER_INDEX)) return false;
    out.assign(buffer.c_str());
    return true;
}
}  // namespace

bool get(const std::string& url8, std::vector<uint8_t>& out, size_t maxBytes,
         std::string& error) {
    std::wstring url = widen(url8);
    HINTERNET session = WinHttpOpen(L"GTAIVLoadingVI-Launcher/1.0",
                                    WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) { error = "WinHttpOpen failed"; return false; }
    out.clear();

    bool success = false;
    for (int hop = 0; hop < 5; ++hop) {
        if (!trustedRedirect(url)) { error = "untrusted URL: " + narrow(url); break; }

        URL_COMPONENTSW parts{};
        parts.dwStructSize = sizeof(parts);
        std::wstring host(512, L'\0'), path(4096, L'\0'), extra(1024, L'\0');
        parts.lpszHostName = &host[0];
        parts.dwHostNameLength = (DWORD)host.size();
        parts.lpszUrlPath = &path[0];
        parts.dwUrlPathLength = (DWORD)path.size();
        parts.lpszExtraInfo = &extra[0];
        parts.dwExtraInfoLength = (DWORD)extra.size();
        if (!WinHttpCrackUrl(url.c_str(), 0, 0, &parts)) {
            error = "cannot parse URL: " + narrow(url);
            break;
        }

        HINTERNET connect = WinHttpConnect(session, host.c_str(), parts.nPort, 0);
        if (!connect) { error = "WinHttpConnect failed"; break; }
        std::wstring target = std::wstring(path.c_str()) + std::wstring(extra.c_str());
        HINTERNET request = WinHttpOpenRequest(connect, L"GET", target.c_str(), nullptr,
                                               WINHTTP_NO_REFERER,
                                               WINHTTP_DEFAULT_ACCEPT_TYPES,
                                               WINHTTP_FLAG_SECURE);
        if (!request) {
            WinHttpCloseHandle(connect);
            error = "WinHttpOpenRequest failed";
            break;
        }
        DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
        WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof(policy));
        WinHttpAddRequestHeaders(request,
            L"User-Agent: GTAIVLoadingVI-Launcher/1.0\r\n"
            L"Accept: application/vnd.github+json\r\n",
            (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD);

        if (!WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                                WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
            !WinHttpReceiveResponse(request, nullptr)) {
            error = "network request failed (" + std::to_string(GetLastError()) + ")";
            WinHttpCloseHandle(request);
            WinHttpCloseHandle(connect);
            break;
        }

        DWORD status = 0, statusSize = sizeof(status);
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize,
                            WINHTTP_NO_HEADER_INDEX);

        if (status >= 300 && status < 400) {
            std::wstring location;
            if (!headerText(request, WINHTTP_QUERY_LOCATION, location)) {
                error = "redirect without Location";
                WinHttpCloseHandle(request); WinHttpCloseHandle(connect);
                break;
            }
            url = location;
            WinHttpCloseHandle(request); WinHttpCloseHandle(connect);
            continue;
        }
        if (status != 200) {
            error = "HTTP " + std::to_string(status);
            WinHttpCloseHandle(request); WinHttpCloseHandle(connect);
            break;
        }

        bool readOk = true;
        for (;;) {
            DWORD available = 0;
            if (!WinHttpQueryDataAvailable(request, &available)) { readOk = false; break; }
            if (available == 0) break;
            if (out.size() + available > maxBytes) { readOk = false; error = "download too large"; break; }
            std::vector<char> buffer(available);
            DWORD got = 0;
            if (!WinHttpReadData(request, buffer.data(), available, &got)) { readOk = false; break; }
            if (got == 0) break;
            out.insert(out.end(), buffer.begin(), buffer.begin() + got);
        }
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connect);
        if (!readOk) {
            if (error.empty()) error = "download failed";
            break;
        }
        success = true;
        break;
    }
    if (!success && error.empty()) error = "too many redirects";
    WinHttpCloseHandle(session);
    return success;
}

}  // namespace net
