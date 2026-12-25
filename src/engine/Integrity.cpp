#include "engine/Integrity.h"

namespace fkgames {

Result<std::string> Integrity::fileHashHex(const fs::path&) const {
    return Error::notImplemented("Integrity::fileHashHex", 7);
}

Result<bool> Integrity::verifyPack(const fs::path&) const {
    return Error::notImplemented("Integrity::verifyPack", 5);
}

} // namespace fkgames
