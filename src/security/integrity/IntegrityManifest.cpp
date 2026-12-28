#include "IntegrityManifest.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QCryptographicHash>

namespace fkgames::security {

std::vector<ManifestEntry> IntegrityManifest::scanProtectedFiles(const QString& appRoot) {
    std::vector<ManifestEntry> out;
    QDir root(appRoot);
    // Minimal protected set for now; real list comes from signed release manifest.
    const QStringList protectedNames = {
        "FKGamesPackStudio.exe", "Qt6Core.dll", "Qt6Gui.dll", "Qt6Widgets.dll"
    };
    for (const auto& name : protectedNames) {
        QFileInfo fi(root.filePath(name));
        ManifestEntry e;
        e.relativePath = name;
        if (fi.exists() && fi.isFile()) {
            e.size = static_cast<std::uint64_t>(fi.size());
            QFile f(fi.absoluteFilePath());
            if (f.open(QIODevice::ReadOnly)) {
                e.sha256 = QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
            }
        }
        out.push_back(e);
    }
    return out;
}

QStringList IntegrityManifest::verify(const QString& appRoot, const std::vector<ManifestEntry>& expected) {
    QStringList issues;
    QDir root(appRoot);
    for (const auto& e : expected) {
        QFileInfo fi(root.filePath(e.relativePath));
        if (!fi.exists()) {
            issues << QStringLiteral("Eksik: %1").arg(e.relativePath);
            continue;
        }
        if (static_cast<std::uint64_t>(fi.size()) != e.size) {
            issues << QStringLiteral("Boyut uyuşmazlığı: %1").arg(e.relativePath);
            continue;
        }
        QFile f(fi.absoluteFilePath());
        if (!f.open(QIODevice::ReadOnly)) {
            issues << QStringLiteral("Okunamadı: %1").arg(e.relativePath);
            continue;
        }
        auto hash = QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
        if (hash != e.sha256) {
            issues << QStringLiteral("Hash uyuşmazlığı: %1").arg(e.relativePath);
        }
    }
    return issues;
}

bool IntegrityManifest::attemptRepair(const QString& relativePath, QString* reason) {
    // No trusted signed source is available in this environment.
    // Returning true would be a fake success — never do that.
    if (reason) *reason = QStringLiteral("Onarım için imzalı orijinal dosya kaynağı mevcut değil. Onarım başarısız.");
    return false;
}

} // namespace fkgames::security
