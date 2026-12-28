#pragma once
#include <QString>
#include <vector>
#include <cstdint>

namespace fkgames::security {

struct ManifestEntry {
    QString relativePath;
    std::uint64_t size = 0;
    QByteArray sha256;
};

class IntegrityManifest {
public:
    // Build a manifest of protected files (relative to app root).
    // Does NOT sign it yet — signing requires a private key that must not live in the client.
    static std::vector<ManifestEntry> scanProtectedFiles(const QString& appRoot);

    // Verify current files against a previously saved manifest.
    // Returns list of mismatches (missing, size, hash).
    static QStringList verify(const QString& appRoot, const std::vector<ManifestEntry>& expected);

    // Honest repair: without a trusted signed source this always fails.
    // Callers must not treat a false return as success.
    static bool attemptRepair(const QString& relativePath, QString* reason);
};

} // namespace fkgames::security
