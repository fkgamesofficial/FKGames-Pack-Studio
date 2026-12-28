#pragma once
#include <QString>
#include <memory>

namespace fkgames::security {

struct LicenseStatus {
    bool valid = false;
    QString message;
    QString type;          // "3d","7d","30d","unlimited"
    qint64 expiresAt = 0;  // unix, 0 = unlimited
    int activeDevices = 0;
};

class LicenseGate {
public:
    static LicenseGate& instance();

    // Blocks all pack operations when false
    bool isAuthorized() const;
    LicenseStatus status() const;

    // Local stub for now – real server will replace this
    bool activateLocalStub(const QString& key, QString* error = nullptr);
    void clear();

private:
    LicenseGate() = default;
    bool authorized_ = false;
    LicenseStatus status_;
};

} // namespace fkgames::security
