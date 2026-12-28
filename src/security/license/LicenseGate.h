#pragma once
#include <QString>
#include <memory>

namespace fkgames::security {

struct LicenseStatus {
    bool valid = false;
    QString message;
    QString type;
    qint64 expiresAt = 0;
    int activeDevices = 0;
};

class LicenseGate {
public:
    static LicenseGate& instance();

    // Fail-closed: false unless a valid license is active
    bool isAuthorized() const;
    LicenseStatus status() const;

    // Returns false and sets error if not authorized. Call at every pack operation.
    bool requireAuthorized(QString* error = nullptr) const;

    // Development-only stub. Ignored in Release (NDEBUG defined).
    bool activateLocalStub(const QString& key, QString* error = nullptr);
    void clear();

private:
    LicenseGate() = default;
    bool authorized_ = false;
    LicenseStatus status_;
};

} // namespace fkgames::security
