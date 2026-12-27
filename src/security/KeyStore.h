#pragma once

#include "core/Types.h"

#include <optional>
#include <string>
#include <vector>

namespace fkgames {

/**
 * Kullanıcı parolası ile korunan anahtar deposu iskeleti.
 * İleride: Windows DPAPI / Credential Manager backend eklenebilir.
 */
class KeyStore {
public:
    enum class Backend {
        PasswordProtected, ///< İlk sürüm
        Dpapi,             ///< Gelecek
        CredentialManager  ///< Gelecek
    };

    void setBackend(Backend backend);
    Backend backend() const { return backend_; }

    Result<bool> unlock(const std::string& password);
    void lock();
    bool isUnlocked() const { return unlocked_; }

    /// Unlocked master key material (ham anahtar UI'da gösterilmez)
    std::optional<std::vector<std::uint8_t>> masterKey() const;

private:
    Backend backend_{Backend::PasswordProtected};
    bool unlocked_{false};
    std::vector<std::uint8_t> masterKey_;
    std::vector<std::uint8_t> salt_;
};

} // namespace fkgames
