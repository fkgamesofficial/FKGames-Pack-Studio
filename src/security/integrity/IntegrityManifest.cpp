#include "IntegrityManifest.h"
#include "util/Hash.h"

#if defined(FKGAMES_HAS_OPENSSL)
#include <openssl/evp.h>
#endif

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

std::vector<std::uint8_t> IntegrityManifest::canonicalBytes(const SignedManifest& m) {
    std::vector<std::uint8_t> out;
    auto appendU32 = [&](std::uint32_t v) {
        out.push_back(static_cast<std::uint8_t>(v & 0xFF));
        out.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
        out.push_back(static_cast<std::uint8_t>((v >> 16) & 0xFF));
        out.push_back(static_cast<std::uint8_t>((v >> 24) & 0xFF));
    };
    appendU32(m.version);
    appendU32(static_cast<std::uint32_t>(m.entries.size()));
    for (const auto& e : m.entries) {
        appendU32(static_cast<std::uint32_t>(e.relativePath.size()));
        out.insert(out.end(), e.relativePath.begin(), e.relativePath.end());
        appendU32(static_cast<std::uint32_t>(e.size & 0xFFFFFFFF));
        appendU32(static_cast<std::uint32_t>(e.size >> 32));
        out.insert(out.end(), e.sha256Hex.begin(), e.sha256Hex.end());
    }
    return out;
}

bool IntegrityManifest::verifySignature(const SignedManifest& m) {
    if (m.signature.size() != 64) return false;
#if defined(FKGAMES_HAS_OPENSSL)
    // Embedded public key only. Private key is NOT in the client.
    static const unsigned char kPublicKey[32] = {
        0x9d,0x68,0x36,0xb6,0x40,0x2a,0x1c,0x74,0xdc,0x41,0xbb,0x6c,0xad,0xf1,0x91,0x4d,
        0xe7,0x05,0xda,0x62,0x88,0x33,0x8a,0xa4,0x55,0x63,0x08,0x0d,0x16,0x4f,0xf0,0x3b
    };
    EVP_PKEY* pkey = EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr, kPublicKey, 32);
    if (!pkey) return false;
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) { EVP_PKEY_free(pkey); return false; }
    auto data = canonicalBytes(m);
    int ok = 0;
    if (EVP_DigestVerifyInit(ctx, nullptr, nullptr, nullptr, pkey) == 1 &&
        EVP_DigestVerify(ctx, m.signature.data(), m.signature.size(), data.data(), data.size()) == 1) {
        ok = 1;
    }
    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(pkey);
    return ok == 1;
#else
    return false;
#endif
}

std::vector<std::string> IntegrityManifest::verifySigned(const std::string& appRoot, const SignedManifest& m) {
    std::vector<std::string> issues;
    if (!verifySignature(m)) {
        issues.push_back("Manifest imzası doğrulanamadı (güvenilir imzalama altyapısı yok)");
        return issues;
    }
    auto fileIssues = verify(appRoot, m.entries);
    issues.insert(issues.end(), fileIssues.begin(), fileIssues.end());
    return issues;
}

} // namespace fkgames::security
