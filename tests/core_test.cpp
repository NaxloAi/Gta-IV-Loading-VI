// Portable tests for the launcher core.  Runs on Linux with g++ and on Windows
// with MSVC; no game, no network and no Windows APIs are involved.
#include "core.h"

#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace fs = core::fs;
static int failures = 0;

#define CHECK(cond, msg)                                                        \
    do {                                                                        \
        if (cond) { std::cout << "  ok   " << (msg) << "\n"; }                  \
        else { std::cerr << "  FAIL " << (msg) << "\n"; ++failures; }           \
    } while (0)

static std::vector<uint8_t> readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}
static void writeFile(const fs::path& p, const std::string& s) {
    std::ofstream f(p, std::ios::binary);
    f.write(s.data(), std::streamsize(s.size()));
}
static std::string readText(const fs::path& p) {
    std::ifstream f(p);
    std::string s;
    std::getline(f, s);
    return s;
}

int main(int argc, char** argv) {
    const fs::path payloadPath = argc > 1 ? argv[1] : fs::path("dist/GtaIVLoadingVI-Payload.zip");
    std::cout << "payload: " << payloadPath << "\n";

    const std::string abc = "abc";
    CHECK(core::sha256Hex(reinterpret_cast<const uint8_t*>(abc.data()), abc.size()) ==
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
          "SHA-256 known answer");

    const auto bytes = readFile(payloadPath);
    CHECK(!bytes.empty(), "payload file is readable");

    const auto verified = core::verify(bytes);
    CHECK(verified.ok, "payload verifies (" + verified.message + ")");
    CHECK(verified.version == "0.4.0", "payload version is 0.4.0");

    const auto sum = readFile(fs::path(payloadPath).string() + ".sha256");
    const std::string sumText(sum.begin(), sum.end());
    CHECK(core::checksumMatches(bytes, sumText), "SHA-256 sidecar matches the payload");
    CHECK(!core::checksumMatches(bytes, "deadbeef"), "wrong checksum is rejected");

    const std::string json = R"({"tag_name":"v0.4.0","assets":[)"
        R"({"name":"GtaIVLoadingVI-Payload.zip.sha256","browser_download_url":"https://github.com/NaxloAi/Gta-IV-Loading-VI/releases/download/v0.4.0/GtaIVLoadingVI-Payload.zip.sha256"},)"
        R"({"name":"GtaIVLoadingVI-Payload.zip","browser_download_url":"https://github.com/NaxloAi/Gta-IV-Loading-VI/releases/download/v0.4.0/GtaIVLoadingVI-Payload.zip"}]})";
    CHECK(core::findAssetUrl(json, core::kPayloadAsset).find(
              "https://github.com/NaxloAi/Gta-IV-Loading-VI/releases/download/") == 0,
          "finds payload URL in GitHub release JSON");
    CHECK(core::findAssetUrl(json, core::kChecksumAsset).find(".sha256") != std::string::npos,
          "finds checksum URL in GitHub release JSON");
    CHECK(core::findAssetUrl(json, "not-there.zip").empty(), "missing asset returns empty");
    CHECK(!core::trustedDownloadUrl("https://evil.example/GtaIVLoadingVI-Payload.zip"),
          "untrusted download host is rejected");
    CHECK(core::latestReleaseUrl() ==
              "https://api.github.com/repos/NaxloAi/Gta-IV-Loading-VI/releases/latest",
          "latest release endpoint");

    const fs::path root = fs::temp_directory_path() / "gtaivloading-core-test";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root / "mods");
    writeFile(root / "vodka.exe", "fake game");
    // Deliberately NO ViceHook.dll / xinput1_4.dll: the installer must add them.
    const fs::path art = root / core::fs::path(core::kDataDir) / "artwork";
    fs::create_directories(art);
    writeFile(art / "my_own.png", "user art");

    std::string err;
    CHECK(core::isVodkaFolder(root, err), "recognises a VODKA folder");
    CHECK(!core::isVodkaFolder(fs::temp_directory_path() / "no-such-folder", err),
          "rejects a folder without vodka.exe");

    const auto s0 = core::state(root, "0.4.0");
    CHECK(s0.ok && s0.message.find("Not installed") != std::string::npos,
          "reports not installed before install");

    const auto installed = core::install(root, bytes, "0.4.0");
    CHECK(installed.ok, "offline install (" + installed.message + ")");
    CHECK(installed.prerequisitesInstalled == 2 && installed.prerequisitesKept == 0,
          "both missing prerequisites were installed");
    const fs::path hook = root / core::fs::path(core::kViceHookDll);
    const fs::path loader = root / core::fs::path(core::kAsiLoader);
    CHECK(fs::is_regular_file(hook) && fs::is_regular_file(loader),
          "ViceHook.dll and xinput1_4.dll appear in the VODKA folder");
    const auto hookBytes = readFile(hook);
    CHECK(hookBytes.size() >= 2 && hookBytes[0] == 'M' && hookBytes[1] == 'Z',
          "installed ViceHook.dll is the bundled DLL");
    CHECK(fs::is_regular_file(root / core::fs::path(core::kModAsi)), "ASI lands in mods/");
    CHECK(fs::is_regular_file(root / core::fs::path(core::kDataDir) / "GtaIVLoadingVI.ini"),
          "INI lands in the data folder");
    CHECK(fs::is_regular_file(art / "loading_01.png") &&
              fs::is_regular_file(art / "loading_04.png"),
          "all four dark cards are installed");
    CHECK(readText(root / core::fs::path(core::kVersionFile)) == "0.4.0",
          "install.version is written");
    CHECK(fs::is_regular_file(root / core::fs::path(core::kManifestFile)),
          "installed.manifest is written");
    {
        std::ifstream mf(root / core::fs::path(core::kManifestFile));
        const std::string manifestText((std::istreambuf_iterator<char>(mf)),
                                        std::istreambuf_iterator<char>());
        CHECK(manifestText.find("ViceHook.dll") == std::string::npos &&
                  manifestText.find("xinput1_4.dll") == std::string::npos,
              "shared prerequisites are NOT listed in the uninstall manifest");
    }

    // Existing prerequisites must be left byte-for-byte untouched on reinstall.
    writeFile(hook, "MY OWN VICEHOOK");
    writeFile(loader, "MY OWN LOADER");
    const auto again = core::install(root, bytes, "0.4.0");
    CHECK(again.ok, "reinstall over an existing install works");
    CHECK(again.prerequisitesInstalled == 0 && again.prerequisitesKept == 2,
          "both existing prerequisites were kept, none reinstalled");
    CHECK(readText(hook) == "MY OWN VICEHOOK" && readText(loader) == "MY OWN LOADER",
          "existing prerequisites were not overwritten");

    const auto s1 = core::state(root, "0.4.0");
    CHECK(s1.ok && s1.message.find("Installed") != std::string::npos,
          "reports installed version");

    const auto removed = core::uninstall(root);
    CHECK(removed.ok, "uninstall (" + removed.message + ")");
    CHECK(!fs::exists(root / core::fs::path(core::kModAsi)), "ASI removed");
    CHECK(!fs::exists(art / "loading_01.png"), "installed artwork removed");
    CHECK(fs::exists(art / "my_own.png"), "user-added artwork preserved");
    CHECK(readText(hook) == "MY OWN VICEHOOK", "ViceHook preserved on uninstall");
    CHECK(readText(loader) == "MY OWN LOADER", "ASI loader preserved on uninstall");
    CHECK(!fs::exists(root / core::fs::path(core::kManifestFile)), "manifest removed");

    auto broken = bytes;
    if (!broken.empty()) broken[broken.size() / 2] ^= 0xFF;
    CHECK(!core::verify(broken).ok, "corrupted payload is rejected");

    fs::remove_all(root, ec);
    std::cout << (failures ? "FAILED: " : "ALL PASS: ") << failures << " failure(s)\n";
    return failures ? 1 : 0;
}
