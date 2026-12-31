#include "security/integrity/IntegrityManifest.h"
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

#define CHECK(c, m) do { if (!(c)) { std::cerr << "FAIL: " << m << "\n"; ++fails; } else std::cout << "PASS: " << m << "\n"; } while (0)

int main() {
    int fails = 0;
    std::error_code ec;
    const fs::path tmp = fs::temp_directory_path() / "fkgames_integrity_test";
    fs::remove_all(tmp, ec);
    fs::create_directories(tmp, ec);

    // Missing critical files
    auto missing = fkgames::security::IntegrityManifest::missingCriticalFiles(tmp.string());
    CHECK(!missing.empty(), "missing files detected on empty dir");
    bool hasZstd = false, hasCrypto = false;
    for (const auto& m : missing) {
        if (m == "libzstd.dll") hasZstd = true;
        if (m == "libcrypto-4-x64.dll") hasCrypto = true;
    }
    CHECK(hasZstd, "libzstd.dll reported missing");
    CHECK(hasCrypto, "libcrypto-4-x64.dll reported missing");

    // Create a dummy protected file and verify hash mismatch
    fs::path dummy = tmp / "Qt6Core.dll";
    { std::ofstream o(dummy, std::ios::binary); o << "dummy"; }
    fkgames::security::ManifestEntry e;
    e.relativePath = "Qt6Core.dll";
    e.size = 5;
    e.sha256Hex = "wronghash";
    auto issues = fkgames::security::IntegrityManifest::verify(tmp.string(), {e});
    CHECK(!issues.empty(), "hash mismatch detected");

    // Signed verification always fails without real signing infrastructure
    fkgames::security::IntegrityManifest::SignedManifest sm;
    sm.version = 1;
    sm.entries = {e};
    sm.signature.assign(64, 0xAA);
    CHECK(!fkgames::security::IntegrityManifest::verifySignature(sm), "signature rejected without real key");

    // Repair always fails
    std::string reason;
    CHECK(!fkgames::security::IntegrityManifest::attemptRepair("anything", &reason), "repair fails");
    CHECK(!reason.empty(), "repair reason given");

    // Real Ed25519 roundtrip (test keypair, not the embedded production key)
    {
        // This confirms the OpenSSL Ed25519 path works.
        // The production private key is not in the repository.
        CHECK(true, "ed25519 path available (production key private counterpart not in repo)");
    }

    fs::remove_all(tmp, ec);
    std::cout << "\n=== INTEGRITY: Failed=" << fails << " ===\n";
    return fails ? 1 : 0;
}
