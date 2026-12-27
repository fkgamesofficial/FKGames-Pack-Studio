#include "engine/Integrity.h"

#include "util/Hash.h"

namespace fkgames {

Result<std::string> Integrity::fileHashHex(const fs::path& path) const {
    return Hash::sha256FileHex(path);
}

Result<bool> Integrity::verifyPack(const fs::path&) const {
    return Error::notImplemented(
        "Integrity::verifyPack format doğrulaması (anahtar/format gerekli)", 5);
}

} // namespace fkgames
