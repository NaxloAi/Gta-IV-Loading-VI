#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace net {

std::wstring widen(const std::string& text);
std::wstring widen(const char* text);
std::string narrow(const std::wstring& text);

// HTTPS GET through WinHTTP.  Redirects are followed manually so every hop can
// be checked against GitHub's own hosts.  Fails when the body exceeds maxBytes.
bool get(const std::string& url, std::vector<uint8_t>& out, size_t maxBytes,
         std::string& error);

}  // namespace net
