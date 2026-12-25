#pragma once

#include "core/Types.h"

#include <filesystem>
#include <string>

namespace fkgames {

namespace fs = std::filesystem;

class Integrity {
public:
    Result<std::string> fileHashHex(const fs::path& path) const;
    Result<bool> verifyPack(const fs::path& path) const;
};

} // namespace fkgames
