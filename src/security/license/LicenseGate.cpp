#include "LicenseGate.h"
#include <QSettings>
#include <QDateTime>

namespace fkgames::security {

LicenseGate& LicenseGate::instance() {
    static LicenseGate g;
    return g;
}

bool LicenseGate::isAuthorized() const { return authorized_; }
LicenseStatus LicenseGate::status() const { return status_; }

bool LicenseGate::activateLocalStub(const QString& key, QString* error) {
    // Temporary offline stub. Real activation must go through the server.
    // Accepts only keys starting with "FK-TEST-" for development.
    if (!key.startsWith(QLatin1String("FK-TEST-")) || key.size() < 12) {
        if (error) *error = QStringLiteral("Geçersiz key formatı (stub).");
        authorized_ = false;
        return false;
    }
    status_.valid = true;
    status_.message = QStringLiteral("Yerel test lisansı aktif (stub).");
    status_.type = QStringLiteral("unlimited");
    status_.expiresAt = 0;
    status_.activeDevices = 1;
    authorized_ = true;

    QSettings s(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    s.setValue(QStringLiteral("license/stub"), key);
    return true;
}

void LicenseGate::clear() {
    authorized_ = false;
    status_ = {};
}

} // namespace fkgames::security
