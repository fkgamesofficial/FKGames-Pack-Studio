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
    if (error) *error = "Lisans gerekli. Paket işlemi reddedildi.";
    return false;
}

bool LicenseGate::activateLocalStub(const std::string& key, std::string* error) {
#ifdef NDEBUG
    if (error) *error = "Geliştirme anahtarı Release sürümünde kabul edilmez.";
    authorized_ = false;
    return false;
#else
    if (key.rfind("FK-TEST-", 0) != 0 || key.size() < 12) {
        if (error) *error = "Geçersiz key formatı (stub).";
        authorized_ = false;
        return false;
    }
    status_.valid = true;
    status_.message = "Yerel test lisansı aktif (yalnızca Debug).";
    status_.type = "unlimited";
    status_.expiresAt = 0;
    status_.activeDevices = 1;
    authorized_ = true;
    return true;
#endif
}

void LicenseGate::clear() {
    authorized_ = false;
    status_ = {};
}

} // namespace fkgames::security
