#include "security/Nonce.h"

namespace fkgames {

Result<std::vector<std::uint8_t>> Nonce::generate(std::size_t) const {
    return Error::notImplemented("Nonce::generate (CSPRNG)", 6);
}

} // namespace fkgames
