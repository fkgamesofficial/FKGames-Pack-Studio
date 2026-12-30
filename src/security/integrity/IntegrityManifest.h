#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace fkgames::security {

struct ManifestEntry {
    std::string relativePath;
    std::uint64_t size = 0;
    std::string sha256Hex;
};

class IntegrityManifest {
public:
    // Build a manifest of protected files (relative to app root).
    // Does NOT sign it yet — signing requires a private key that must not live in the client.
    static std::vector<ManifestEntry> scanProtectedFiles(const std::string& appRoot);

    // Verify current files against a previously saved manifest.
    // Returns list of mismatches (missing, size, hash).
    static std::vector<std::string> verify(const std::string& appRoot, const std::vector<ManifestEntry>& expected);

    // Honest repair: without a trusted signed source this always fails.
    // Callers must not treat a false return as success.
    static bool attemptRepair(const std::string& relativePath, std::string* reason);

    // Critical startup check: returns names of required files that are missing.
    // This runs BEFORE the license gate. Missing protected DLLs must block startup.
    static std::vector<std::string> missingCriticalFiles(const std::string& appRoot);
};

} // namespace fkgames::security
