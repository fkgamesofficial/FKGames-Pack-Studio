#include "security/KeyStore.h"

#include "util/Logger.h"

namespace fkgames {

void KeyStore::setBackend(Backend backend) {
    backend_ = backend;
    Logger::info("KeyStore backend seçildi (iskelet).");
}

Result<bool> KeyStore::unlock(const std::string&) {
    return Error::notImplemented("KeyStore::unlock (Argon2id)", 6);
}

void KeyStore::lock() {
    unlocked_ = false;
    masterKey_.clear();
}

std::optional<std::vector<std::uint8_t>> KeyStore::masterKey() const {
    if (!unlocked_ || masterKey_.empty()) {
        return std::nullopt;
    }
    return masterKey_;
}

} // namespace fkgames
