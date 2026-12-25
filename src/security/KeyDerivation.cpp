#include "security/KeyDerivation.h"

namespace fkgames {

Result<std::vector<std::uint8_t>> KeyDerivation::deriveMasterFromPassword(
    const std::string&, const std::vector<std::uint8_t>&) const {
    return Error::notImplemented("KeyDerivation Argon2id", 6);
}

Result<std::vector<std::uint8_t>> KeyDerivation::derivePackKey(
    const std::vector<std::uint8_t>&, const std::string&) const {
    return Error::notImplemented("KeyDerivation HKDF pack key", 6);
}

} // namespace fkgames
