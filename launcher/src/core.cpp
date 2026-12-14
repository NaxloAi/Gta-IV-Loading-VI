#include "core.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstring>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace core {

const char* const kRepository    = "NaxloAi/Gta-IV-Loading-VI";
const char* const kPayloadAsset  = "GtaIVLoadingVI-Payload.zip";
const char* const kChecksumAsset = "GtaIVLoadingVI-Payload.zip.sha256";
const char* const kModAsi        = "mods/GtaIVLoadingVI.asi";
const char* const kDataDir       = "mods/GtaIVLoadingVIData/";
const char* const kVersionFile   = "mods/GtaIVLoadingVIData/install.version";
const char* const kManifestFile  = "mods/GtaIVLoadingVIData/installed.manifest";
const char* const kViceHookDll   = "mods/ViceHook.dll";
const char* const kAsiLoader     = "xinput1_4.dll";

// ---------------------------------------------------------------- SHA-256 ---
namespace {
struct Sha256 {
    uint32_t h[8] = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
                     0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
    uint8_t block[64] = {};
    size_t used = 0;
    uint64_t total = 0;

    static uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
    void compress(const uint8_t* p) {
        static const uint32_t k[64] = {
            0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
            0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
            0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
            0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
            0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
            0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
            0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
            0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u};
        uint32_t w[64];
        for (int i = 0; i < 16; ++i)
            w[i] = (uint32_t(p[4*i]) << 24) | (uint32_t(p[4*i+1]) << 16) |
                   (uint32_t(p[4*i+2]) << 8) | uint32_t(p[4*i+3]);
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr(w[i-15],7) ^ rotr(w[i-15],18) ^ (w[i-15] >> 3);
            uint32_t s1 = rotr(w[i-2],17) ^ rotr(w[i-2],19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr(e,6) ^ rotr(e,11) ^ rotr(e,25);
            uint32_t ch = (e & f) ^ (~e & g);
            uint32_t t1 = hh + S1 + ch + k[i] + w[i];
            uint32_t S0 = rotr(a,2) ^ rotr(a,13) ^ rotr(a,22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t t2 = S0 + maj;
            hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
    }
    void update(const uint8_t* data, size_t n) {
        total += n;
        while (n) {
            size_t take = std::min(n, size_t(64) - used);
            std::memcpy(block + used, data, take);
            used += take; data += take; n -= take;
            if (used == 64) { compress(block); used = 0; }
        }
    }
    std::string hex() {
        uint64_t bits = total * 8;
        uint8_t pad = 0x80;
        update(&pad, 1);
        uint8_t zero = 0;
        while (used != 56) update(&zero, 1);
        uint8_t len[8];
        for (int i = 0; i < 8; ++i) len[i] = uint8_t(bits >> (56 - 8*i));
        update(len, 8);
        static const char* digits = "0123456789abcdef";
        std::string out;
        out.reserve(64);
        for (uint32_t v : h)
            for (int shift = 28; shift >= 0; shift -= 4)
                out.push_back(digits[(v >> shift) & 0xF]);
        return out;
    }
};

uint32_t crc32(const uint8_t* p, size_t n) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; ++i) {
        crc ^= p[i];
        for (int k = 0; k < 8; ++k) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

uint16_t rd16(const uint8_t* p) { return uint16_t(p[0]) | (uint16_t(p[1]) << 8); }
uint32_t rd32(const uint8_t* p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

bool validVersion(const std::string& v) {
    if (v.empty() || v.size() > 40) return false;
    int dots = 0;
    size_t part = 0;
    for (char c : v) {
        if (c == '.') { if (!part) return false; ++dots; part = 0; }
        else if (c >= '0' && c <= '9') ++part;
        else return false;
    }
    return dots == 2 && part > 0;
}

std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower(uint8_t(c)));
    return s;
}

std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(uint8_t(s[a]))) ++a;
    while (b > a && std::isspace(uint8_t(s[b-1]))) --b;
    return s.substr(a, b - a);
}

bool prerequisite(const std::string& name) {
    return name == kViceHookDll || name == kAsiLoader;
}

bool symlinkAt(const fs::path& p) {
    std::error_code ec;
    auto st = fs::symlink_status(p, ec);
    return !ec && fs::is_symlink(st);
}

bool safePath(const fs::path& root, const fs::path& target) {
    // Every installed path comes from the whitelist, but check again that it
    // really lands inside the VODKA folder.
    std::error_code ec;
    fs::path rel = fs::relative(target, root, ec);
    if (ec) return false;
    for (const auto& part : rel)
        if (part == "..") return false;
    return true;
}

bool writeFile(const fs::path& path, const void* data, size_t size) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(static_cast<const char*>(data), std::streamsize(size));
    return bool(f);
}
}  // namespace

std::string sha256Hex(const uint8_t* data, size_t size) {
    Sha256 s;
    s.update(data, size);
    return s.hex();
}
std::string sha256Hex(const std::vector<uint8_t>& bytes) {
    return sha256Hex(bytes.data(), bytes.size());
}

bool checksumMatches(const std::vector<uint8_t>& bytes, const std::string& checksumFile) {
    std::istringstream in(checksumFile);
    std::string expected;
    in >> expected;
    if (expected.size() != 64) return false;
    for (char c : expected)
        if (!std::isxdigit(uint8_t(c))) return false;
    return lower(sha256Hex(bytes)) == lower(expected);
}

// --------------------------------------------------------------- ZIP read ---
bool allowedEntry(const std::string& name) {
    if (name.empty() || name.size() > 180 || name[0] == '/' || name.find("..") != std::string::npos)
        return false;
    for (unsigned char c : name) {
        if (!(std::isalnum(c) || c == '/' || c == '_' || c == '-' || c == '.' || c == ' '))
            return false;
    }
    const std::string data = kDataDir;
    const std::string art = data + "artwork/";
    if (name == "VERSION" || name == kModAsi) return true;
    if (name == kViceHookDll || name == kAsiLoader) return true;
    if (name == data + "GtaIVLoadingVI.ini" || name == data + "README.txt" ||
        name == data + "LICENSES.txt" || name == data + "music.mp3") return true;
    if (name.compare(0, art.size(), art) == 0) {
        std::string file = name.substr(art.size());
        if (file.empty() || file.find('/') != std::string::npos) return false;
        size_t dot = file.find_last_of('.');
        if (dot == std::string::npos) return false;
        std::string ext = lower(file.substr(dot));
        return ext == ".png" || ext == ".jpg" || ext == ".jpeg";
    }
    return false;
}

Payload parsePayload(const std::vector<uint8_t>& bytes) {
    if (bytes.empty() || bytes.size() > kMaxPayloadBytes)
        throw std::runtime_error("empty or oversized archive");
    const uint8_t* base = bytes.data();
    size_t pos = 0;
    Payload out;
    std::vector<std::string> names;

    while (pos + 4 <= bytes.size()) {
        uint32_t sig = rd32(base + pos);
        if (sig == 0x02014b50u || sig == 0x06054b50u) break;  // central directory
        if (sig != 0x04034b50u) throw std::runtime_error("bad ZIP record");
        if (pos + 30 > bytes.size()) throw std::runtime_error("truncated ZIP header");
        const uint8_t* h = base + pos;
        uint16_t flags = rd16(h + 6);
        uint16_t method = rd16(h + 8);
        uint32_t crc = rd32(h + 14);
        uint32_t csize = rd32(h + 18);
        uint32_t usize = rd32(h + 22);
        uint16_t nameLen = rd16(h + 26);
        uint16_t extraLen = rd16(h + 28);
        size_t dataStart = pos + 30 + nameLen + extraLen;
        if (nameLen == 0 || dataStart + csize > bytes.size())
            throw std::runtime_error("truncated ZIP entry");
        std::string name(reinterpret_cast<const char*>(h + 30), nameLen);
        if (!allowedEntry(name)) throw std::runtime_error("unexpected entry: " + name);
        if (method != 0 || (flags & 8u) || csize != usize || csize > kMaxFileBytes)
            throw std::runtime_error("unsupported compression or size");
        if (std::find(names.begin(), names.end(), name) != names.end())
            throw std::runtime_error("duplicate entry: " + name);
        const uint8_t* data = base + dataStart;
        if (crc32(data, csize) != crc) throw std::runtime_error("CRC mismatch: " + name);
        names.push_back(name);
        if (name == "VERSION") {
            out.version = trim(std::string(reinterpret_cast<const char*>(data), csize));
        } else {
            out.entries.push_back({name, data, csize});
        }
        pos = dataStart + csize;
    }
    if (out.version.empty()) throw std::runtime_error("archive has no VERSION");
    return out;
}

// ----------------------------------------------------------- GitHub JSON ---
std::string latestReleaseUrl() {
    return std::string("https://api.github.com/repos/") + kRepository + "/releases/latest";
}

namespace {
// Reads a JSON string value for `key` inside one object.  GitHub's release
// JSON is simple enough for this; no external JSON library is needed.
bool jsonString(const std::string& object, const std::string& key, std::string& out) {
    const std::string needle = "\"" + key + "\"";
    size_t at = object.find(needle);
    if (at == std::string::npos) return false;
    at = object.find(':', at + needle.size());
    if (at == std::string::npos) return false;
    at = object.find('"', at + 1);
    if (at == std::string::npos) return false;
    out.clear();
    for (size_t i = at + 1; i < object.size(); ++i) {
        char c = object[i];
        if (c == '"') return true;
        if (c == '\\' && i + 1 < object.size()) {
            char n = object[++i];
            if (n == 'n') out.push_back('\n');
            else if (n == 't') out.push_back('\t');
            else out.push_back(n);  // \" \\ \/ etc.
        } else out.push_back(c);
    }
    return false;
}
}  // namespace

std::string findAssetUrl(const std::string& json, const std::string& assetName) {
    size_t assets = json.find("\"assets\"");
    if (assets == std::string::npos) return {};
    size_t pos = json.find('[', assets);
    if (pos == std::string::npos) return {};
    int depth = 0;
    size_t start = std::string::npos;
    for (size_t i = pos; i < json.size(); ++i) {
        char c = json[i];
        if (c == '"') {  // skip strings
            ++i;
            while (i < json.size() && json[i] != '"') i += (json[i] == '\\') ? 2 : 1;
            continue;
        }
        if (c == '{') {
            if (depth == 0) start = i;
            ++depth;
        } else if (c == '}') {
            --depth;
            if (depth == 0 && start != std::string::npos) {
                std::string object = json.substr(start, i - start + 1);
                std::string name, url;
                if (jsonString(object, "name", name) && name == assetName &&
                    jsonString(object, "browser_download_url", url) &&
                    trustedDownloadUrl(url)) {
                    return url;
                }
                start = std::string::npos;
            }
        } else if (c == ']' && depth == 0) break;
    }
    return {};
}

bool trustedDownloadUrl(const std::string& url) {
    const std::string prefix = std::string("https://github.com/") + kRepository + "/releases/download/";
    if (url.compare(0, prefix.size(), prefix) != 0) return false;
    return url.find('@') == std::string::npos && url.find(' ') == std::string::npos;
}

// -------------------------------------------------------------- file ops ---
bool isVodkaFolder(const fs::path& root, std::string& error) {
    std::error_code ec;
    if (!fs::is_directory(root, ec)) { error = "Not a folder: " + root.u8string(); return false; }
    fs::path exe = root / "vodka.exe";
    if (!fs::is_regular_file(exe, ec)) {
        error = "vodka.exe was not found in " + root.u8string();
        return false;
    }
    return true;
}

Result verify(const std::vector<uint8_t>& bytes) {
    Result out;
    try {
        Payload p = parsePayload(bytes);
        if (!validVersion(p.version)) throw std::runtime_error("bad VERSION");
        bool asi = false, art = false, ini = false, hook = false, loader = false;
        for (const Entry& e : p.entries) {
            if (e.name == kModAsi) asi = true;
            else if (e.name.find(std::string(kDataDir) + "artwork/") == 0) art = true;
            else if (e.name == std::string(kDataDir) + "GtaIVLoadingVI.ini") ini = true;
            else if (e.name == kViceHookDll) hook = true;
            else if (e.name == kAsiLoader) loader = true;
        }
        if (!asi || !art || !ini) throw std::runtime_error("payload is missing required files");
        if (!hook || !loader)
            throw std::runtime_error("payload is missing ViceHook.dll / xinput1_4.dll prerequisites");
        out.ok = true;
        out.version = p.version;
        out.message = "Payload OK, version " + p.version + ", " +
                      std::to_string(p.entries.size()) + " files";
    } catch (const std::exception& e) {
        out.message = std::string("Invalid payload: ") + e.what();
    }
    return out;
}

Result state(const fs::path& root, const std::string& bundledVersion) {
    Result out;
    std::string error;
    if (!isVodkaFolder(root, error)) { out.message = error; return out; }
    out.ok = true;
    out.version = bundledVersion;
    out.message = "Bundled version: " + bundledVersion;
    std::error_code ec;
    fs::path asi = root / fs::path(kModAsi);
    if (fs::is_regular_file(asi, ec)) {
        fs::path version = root / fs::path(kVersionFile);
        std::ifstream f(version);
        std::string installed;
        std::getline(f, installed);
        installed = trim(installed);
        if (!validVersion(installed)) installed = "unknown";
        out.message = "Installed: " + installed + " (bundled: " + bundledVersion + ")";
        out.version = installed;
    } else {
        out.message = "Not installed (bundled: " + bundledVersion + ")";
    }
    const bool hook = fs::is_regular_file(root / fs::path(kViceHookDll), ec);
    const bool loader = fs::is_regular_file(root / fs::path(kAsiLoader), ec);
    out.message += std::string(" | ViceHook: ") + (hook ? "present" : "MISSING") +
                   ", ASI loader: " + (loader ? "present" : "MISSING") +
                   " (installed automatically only when missing)";
    return out;
}

Result install(const fs::path& root, const std::vector<uint8_t>& bytes,
               const std::string& bundledVersion) {
    Result out;
    std::string error;
    if (!isVodkaFolder(root, error)) { out.message = error; return out; }

    Payload payload;
    try {
        payload = parsePayload(bytes);
        if (!validVersion(payload.version)) throw std::runtime_error("bad VERSION");
    } catch (const std::exception& e) {
        out.message = std::string("Invalid payload: ") + e.what();
        return out;
    }

    const fs::path mods = root / "mods";
    const fs::path data = root / fs::path(kDataDir);
    if (symlinkAt(mods) || symlinkAt(data)) {
        out.message = "mods/ or the mod data folder is a link; refusing to install";
        return out;
    }

    const auto stamp = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    const fs::path staging = root / (".gtaivloading-" + std::to_string(uint64_t(stamp)));
    struct Change { fs::path target, backup; bool installed = false; };
    std::vector<Change> changes;
    std::error_code ec;

    auto rollback = [&]() {
        bool ok = true;
        for (auto it = changes.rbegin(); it != changes.rend(); ++it) {
            if (it->installed) { fs::remove(it->target, ec); if (ec) ok = false; }
            if (!it->backup.empty()) { fs::rename(it->backup, it->target, ec); if (ec) ok = false; }
        }
        return ok;
    };

    try {
        fs::create_directories(staging);
        if (!fs::is_directory(staging)) throw std::runtime_error("cannot create staging folder");

        std::vector<std::string> manifest;
        int index = 0;
        int installedPrereqs = 0, keptPrereqs = 0;
        for (const Entry& e : payload.entries) {
            const bool isPrereq = prerequisite(e.name);
            const fs::path target = root / fs::path(e.name);
            if (!safePath(root, target)) throw std::runtime_error("unsafe target path");

            // Shared prerequisites: if the file is already there, do not touch
            // it at all.  Never list it in the manifest, so uninstall keeps it.
            if (isPrereq && fs::exists(target)) {
                ++keptPrereqs;
                continue;
            }
            if (symlinkAt(target)) throw std::runtime_error("target is a link: " + e.name);
            fs::create_directories(target.parent_path());

            const fs::path fresh = staging / (std::to_string(index) + ".new");
            if (!writeFile(fresh, e.data, e.size)) throw std::runtime_error("cannot write " + e.name);

            fs::path backup;
            if (fs::exists(target)) {
                backup = staging / (std::to_string(index) + ".old");
                fs::rename(target, backup);
            }
            changes.push_back({target, backup, false});
            fs::rename(fresh, target);
            changes.back().installed = true;
            if (isPrereq) ++installedPrereqs;
            else manifest.push_back(e.name);
            ++index;
        }
        out.prerequisitesInstalled = installedPrereqs;
        out.prerequisitesKept = keptPrereqs;

        fs::create_directories(data);
        const std::string versionText = payload.version + "\n";
        if (!writeFile(root / fs::path(kVersionFile), versionText.data(), versionText.size()))
            throw std::runtime_error("cannot write install.version");
        std::ostringstream list;
        for (const std::string& name : manifest) list << name << "\n";
        const std::string listText = list.str();
        if (!writeFile(root / fs::path(kManifestFile), listText.data(), listText.size()))
            throw std::runtime_error("cannot write installed.manifest");
    } catch (const std::exception& e) {
        const bool recovered = rollback();
        fs::remove_all(staging, ec);
        out.message = std::string("Install failed: ") + e.what() +
                      (recovered ? " (changes rolled back)" : " (MANUAL RECOVERY NEEDED)");
        return out;
    }
    fs::remove_all(staging, ec);

    if (!fs::is_regular_file(root / fs::path(kViceHookDll), ec))
        out.warnings.push_back("mods/ViceHook.dll is still missing - install ViceHook manually");
    if (!fs::is_regular_file(root / fs::path(kAsiLoader), ec))
        out.warnings.push_back("xinput1_4.dll is still missing - install the ASI loader manually");

    out.ok = true;
    out.version = payload.version;
    out.message = "Installed GTA IV Loading VI " + payload.version + " (" +
                  std::to_string(payload.entries.size()) + " files) into " + root.u8string() +
                  " | prerequisites: " + std::to_string(out.prerequisitesInstalled) +
                  " installed, " + std::to_string(out.prerequisitesKept) +
                  " already present (left untouched)";
    if (!bundledVersion.empty() && bundledVersion != payload.version)
        out.warnings.push_back("This copy bundles " + bundledVersion +
                               "; the online package is " + payload.version);
    return out;
}

Result uninstall(const fs::path& root) {
    Result out;
    std::string error;
    if (!isVodkaFolder(root, error)) { out.message = error; return out; }
    std::error_code ec;
    const fs::path data = root / fs::path(kDataDir);
    if (symlinkAt(root / "mods") || symlinkAt(data)) {
        out.message = "mods/ or the mod data folder is a link; refusing to remove";
        return out;
    }

    const fs::path asi = root / fs::path(kModAsi);
    const fs::path manifest = root / fs::path(kManifestFile);
    int removed = 0;
    // The stream must be closed before removing the manifest itself: Windows
    // refuses to delete a file that is still open (Linux allows it).
    {
        std::ifstream f(manifest);
        std::string line;
        while (std::getline(f, line)) {
            line = trim(line);
            if (line.empty()) continue;
            // Only files this mod owns, inside our data folder.  Shared
            // prerequisites are never removed: other mods may depend on them.
            if (prerequisite(line) || !allowedEntry(line) ||
                line.compare(0, std::string(kDataDir).size(), kDataDir) != 0) continue;
            fs::path target = root / fs::path(line);
            if (!safePath(root, target) || symlinkAt(target)) continue;
            if (fs::remove(target, ec)) ++removed;
        }
    }
    if (fs::remove(asi, ec)) ++removed;
    fs::remove(root / fs::path(kVersionFile), ec);
    fs::remove(manifest, ec);

    // Leave user-added artwork, music, saves, ViceHook and loaders alone.
    fs::remove(root / fs::path(kDataDir) / "artwork", ec);
    fs::remove(data, ec);

    out.ok = true;
    out.message = removed > 0
        ? "Mod removed (" + std::to_string(removed) + " files). Your extra artwork, music, saves and loaders were kept."
        : "Mod was not installed; nothing to remove.";
    return out;
}

}  // namespace core
