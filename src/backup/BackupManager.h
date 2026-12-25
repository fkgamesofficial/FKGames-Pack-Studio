#pragma once

#include "core/Types.h"

#include <filesystem>

namespace fkgames {

namespace fs = std::filesystem;

class BackupManager {
public:
    Result<fs::path> backupFile(const fs::path& source,
                                const fs::path& backupRoot) const;
};

} // namespace fkgames
