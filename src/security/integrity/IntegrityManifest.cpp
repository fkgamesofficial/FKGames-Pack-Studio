#include "IntegrityManifest.h"
#include "util/Hash.h"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace fkgames::security {

namespace fs = std::filesystem;

static std::string sha256HexOf(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return {};
    std::ostringstream oss;
    oss << in.rdbuf();
    auto bytes = oss.str();
    return Hash::sha256Hex(reinterpret_cast<const std::uint8_t*>(bytes.data()), bytes.size());
}

std::vector<ManifestEntry> IntegrityManifest::scanProtectedFiles(const std::string& appRoot) {
    std::vector<ManifestEntry> out;
    const fs::path root(appRoot);
    const char* protectedNames[] = {
        "FKGamesPackStudio.exe",
        "Qt6Core.dll", "Qt6Gui.dll", "Qt6Widgets.dll",
        "libzstd.dll", "libcrypto-4-x64.dll"
    };
    for (const auto* name : protectedNames) {
        ManifestEntry e;
        e.relativePath = name;
        fs::path full = root / name;
        std::error_code ec;
        if (fs::is_regular_file(full, ec)) {
            e.size = static_cast<std::uint64_t>(fs::file_size(full, ec));
            e.sha256Hex = sha256HexOf(full);
        }
        out.push_back(e);
    }
    return out;
}

std::vector<std::string> IntegrityManifest::verify(const std::string& appRoot,
                                                   const std::vector<ManifestEntry>& expected) {
    std::vector<std::string> issues;
    const fs::path root(appRoot);
    for (const auto& e : expected) {
        fs::path full = root / e.relativePath;
        std::error_code ec;
        if (!fs::is_regular_file(full, ec)) {
            issues.push_back("Eksik: " + e.relativePath);
            continue;
        }
        auto sz = static_cast<std::uint64_t>(fs::file_size(full, ec));
        if (sz != e.size) {
            issues.push_back("Boyut uyuşmazlığı: " + e.relativePath);
            continue;
        }
        auto hash = sha256HexOf(full);
        if (hash != e.sha256Hex) {
            issues.push_back("Hash uyuşmazlığı: " + e.relativePath);
        }
    }
    return issues;
}

bool IntegrityManifest::attemptRepair(const std::string&, std::string* reason) {
    // No trusted signed source is available in this environment.
    // Returning true would be a fake success — never do that.
    if (reason) *reason = "Onarım için imzalı orijinal dosya kaynağı mevcut değil. Onarım başarısız.";
    return false;
}

std::vector<std::string> IntegrityManifest::missingCriticalFiles(const std::string& appRoot) {
    std::vector<std::string> missing;
    const fs::path root(appRoot);
    const char* critical[] = {
        "FKGamesPackStudio.exe",
        "Qt6Core.dll", "Qt6Gui.dll", "Qt6Widgets.dll",
        "libzstd.dll", "libcrypto-4-x64.dll"
    };
    for (const auto* name : critical) {
        std::error_code ec;
        if (!fs::is_regular_file(root / name, ec)) {
            missing.push_back(name);
        }
    }
    return missing;
}

} // namespace fkgames::security
