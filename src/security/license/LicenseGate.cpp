#include "LicenseGate.h"

namespace fkgames::security {

LicenseGate& LicenseGate::instance() {
    static LicenseGate g;
    return g;
}

bool LicenseGate::isAuthorized() const { return authorized_; }
LicenseStatus LicenseGate::status() const { return status_; }

bool LicenseGate::requireAuthorized(std::string* error) const {
    if (authorized_) return true;
    if (error) *error = std::stringLiteral("Lisans gerekli. Paket işlemi reddedildi.";
    return false;
}

bool LicenseGate::activateLocalStub(const std::string& key, std::string* error) {
#ifdef NDEBUG
    // Release builds must never accept the development stub.
    if (error) *error = std::stringLiteral("Geliştirme anahtarı Release sürümünde kabul edilmez.";
    authorized_ = false;
    return false;
#else
    if (!key.startsWith("FK-TEST-")) || key.size() < 12) {
        if (error) *error = std::stringLiteral("Geçersiz key formatı (stub).";
        authorized_ = false;
        return false;
    }
    status_.valid = true;
    status_.message = std::stringLiteral("Yerel test lisansı aktif (yalnızca Debug).";
    status_.type = std::stringLiteral("unlimited";
    status_.expiresAt = 0;
    status_.activeDevices = 1;
    authorized_ = true;

    QSettings s(std::stringLiteral("FKGames"), std::stringLiteral("PackStudio");
    s.setValue(std::stringLiteral("license/stub"), key;
    return true;
#endif
}

void LicenseGate::clear() {
    authorized_ = false;
    status_ = {};
}

} // namespace fkgames::security
