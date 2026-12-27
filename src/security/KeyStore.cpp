#include "security/KeyStore.h"

#include "security/KeyDerivation.h"
#include "security/Nonce.h"
#include "util/Logger.h"

namespace fkgames {

void KeyStore::setBackend(Backend backend) {
    backend_ = backend;
    Logger::info("KeyStore backend seçildi.");
}

Result<bool> KeyStore::unlock(const std::string& password) {
    if (backend_ != Backend::PasswordProtected)
        return Error::notImplemented("KeyStore backend (DPAPI/Credential Manager)", 6);
    if (password.empty())
        return Error{ErrorCode::InvalidArgument, "Parola boş olamaz."};

    if (salt_.size() < 16) {
        Nonce nonce;
        auto generated = nonce.generate(16);
        if (!generated) return generated.error();
        salt_ = generated.value();
    }
    KeyDerivation kdf;
    auto key = kdf.deriveMasterFromPassword(password, salt_);
    if (!key) return key.error();
    masterKey_ = key.value();
    unlocked_ = true;
    return true;
}

void KeyStore::lock() {
    unlocked_ = false;
    masterKey_.assign(masterKey_.size(), 0);
    masterKey_.clear();
}

std::optional<std::vector<std::uint8_t>> KeyStore::masterKey() const {
    if (!unlocked_ || masterKey_.empty()) return std::nullopt;
    return masterKey_;
}

} // namespace fkgames
