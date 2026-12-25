#include "core/Workspace.h"

#include "core/Paths.h"
#include "util/Logger.h"

namespace fkgames {

Result<bool> Workspace::attachOriginal(const fs::path& originalPackOrPair) {
    if (originalPackOrPair.empty()) {
        return Error{ErrorCode::InvalidArgument, "Orijinal yol boş."};
    }
    original_ = originalPackOrPair;
    root_ = Paths::workspaceRoot() / originalPackOrPair.stem();
    Logger::info("Workspace: orijinal bağlandı (kopya henüz yok): " +
                 original_.string());
    return true;
}

Result<bool> Workspace::ensureWorkingCopy() {
    return Error::notImplemented("Workspace::ensureWorkingCopy", 3);
}

} // namespace fkgames
