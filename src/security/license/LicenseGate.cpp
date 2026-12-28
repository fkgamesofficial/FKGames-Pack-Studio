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

bool LicenseGate::requireAuthorized(QString* error) const {
    if (authorized_) return true;
    if (error) *error = QStringLiteral("Lisans gerekli. Paket işlemi reddedildi.");
    return false;
}

bool LicenseGate::activateLocalStub(const QString& key, QString* error) {
#ifdef NDEBUG
    // Release builds must never accept the development stub.
    if (error) *error = QStringLiteral("Geliştirme anahtarı Release sürümünde kabul edilmez.");
    authorized_ = false;
    return false;
#else
    if (!key.startsWith(QLatin1String("FK-TEST-")) || key.size() < 12) {
        if (error) *error = QStringLiteral("Geçersiz key formatı (stub).");
        authorized_ = false;
        return false;
    }
    status_.valid = true;
    status_.message = QStringLiteral("Yerel test lisansı aktif (yalnızca Debug).");
    status_.type = QStringLiteral("unlimited");
    status_.expiresAt = 0;
    status_.activeDevices = 1;
    authorized_ = true;

    QSettings s(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    s.setValue(QStringLiteral("license/stub"), key);
    return true;
#endif
}

void LicenseGate::clear() {
    authorized_ = false;
    status_ = {};
}

} // namespace fkgames::security
