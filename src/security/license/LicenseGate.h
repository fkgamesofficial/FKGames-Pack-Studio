#pragma once
#include <cstdint>
#include <string>
#include <memory>

namespace fkgames::security {

struct LicenseStatus {
    bool valid = false;
    std::string message;
    std::string type;
    std::int64_t expiresAt = 0;
    int activeDevices = 0;
};

class LicenseGate {
public:
    static LicenseGate& instance();

    // Fail-closed: false unless a valid license is active
    bool isAuthorized() const;
    LicenseStatus status() const;

    // Returns false and sets error if not authorized. Call at every pack operation.
    bool requireAuthorized(std::string* error = nullptr) const;

    // Development-only stub. Ignored in Release (NDEBUG defined).
    bool activateLocalStub(const std::string& key, std::string* error = nullptr);
    void clear();

#ifdef FKGAMES_TESTING
    // Test-only. Not compiled into the Release EXE.
    void authorizeForTests() {
        authorized_ = true;
        status_.valid = true;
        status_.message = "test suite";
        status_.type = "test";
    }
#endif

private:
    LicenseGate() = default;
    bool authorized_ = false;
    LicenseStatus status_;
};

} // namespace fkgames::security
