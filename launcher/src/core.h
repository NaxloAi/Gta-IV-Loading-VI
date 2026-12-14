// Portable core of the launcher: payload parsing, SHA-256, release JSON,
// install / uninstall.  No Windows APIs here, so tests/core_test.cpp compiles
// and runs it on Linux against a fake VODKA folder.
#pragma once
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace core {

namespace fs = std::filesystem;

extern const char* const kRepository;
extern const char* const kPayloadAsset;
extern const char* const kChecksumAsset;
extern const char* const kModAsi;
extern const char* const kDataDir;
extern const char* const kVersionFile;
extern const char* const kManifestFile;
// Shared prerequisites: installed only when missing, never overwritten or
// removed, because every other ViceHook mod uses the same two files.
extern const char* const kViceHookDll;
extern const char* const kAsiLoader;

constexpr size_t kMaxPayloadBytes = 64u * 1024u * 1024u;
constexpr size_t kMaxFileBytes = 16u * 1024u * 1024u;

struct Entry {
    std::string name;
    const uint8_t* data = nullptr;
    size_t size = 0;
};

struct Payload {
    std::string version;
    std::vector<Entry> entries;
};

struct Result {
    bool ok = false;
    std::string message;
    std::string version;
    std::vector<std::string> warnings;
    int prerequisitesInstalled = 0;  // missing prerequisites we added
    int prerequisitesKept = 0;       // existing ones we deliberately left alone
};

// ZIP with STORED entries only (build_payload.py writes exactly that).
// Throws std::runtime_error on anything malformed.
Payload parsePayload(const std::vector<uint8_t>& bytes);
bool allowedEntry(const std::string& name);

std::string sha256Hex(const uint8_t* data, size_t size);
std::string sha256Hex(const std::vector<uint8_t>& bytes);
bool checksumMatches(const std::vector<uint8_t>& bytes, const std::string& checksumFile);

std::string latestReleaseUrl();
std::string findAssetUrl(const std::string& releaseJson, const std::string& assetName);
bool trustedDownloadUrl(const std::string& url);

bool isVodkaFolder(const fs::path& root, std::string& error);
Result verify(const std::vector<uint8_t>& bytes);
Result state(const fs::path& root, const std::string& bundledVersion);
Result install(const fs::path& root, const std::vector<uint8_t>& bytes,
               const std::string& bundledVersion);
Result uninstall(const fs::path& root);

}  // namespace core
