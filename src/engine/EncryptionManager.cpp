#include "engine/EncryptionManager.h"

namespace fkgames {

Result<std::vector<std::uint8_t>> EncryptionManager::encrypt(
    const std::vector<std::uint8_t>&, const std::vector<std::uint8_t>&,
    const std::vector<std::uint8_t>&) const {
    return Error::notImplemented("EncryptionManager::encrypt AES-256-GCM", 6);
}

Result<std::vector<std::uint8_t>> EncryptionManager::decrypt(
    const std::vector<std::uint8_t>&, const std::vector<std::uint8_t>&,
    const std::vector<std::uint8_t>&) const {
    return Error::notImplemented("EncryptionManager::decrypt AES-256-GCM", 6);
}

} // namespace fkgames
