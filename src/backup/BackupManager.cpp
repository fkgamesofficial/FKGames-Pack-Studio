#include "backup/BackupManager.h"

namespace fkgames {

Result<fs::path> BackupManager::backupFile(const fs::path&,
                                           const fs::path&) const {
    return Error::notImplemented("BackupManager::backupFile", 4);
}

} // namespace fkgames
