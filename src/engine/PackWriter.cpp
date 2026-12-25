#include "engine/PackWriter.h"

#include "format/PackFormatRegistry.h"

namespace fkgames {

Result<bool> PackWriter::create(PackKind kind, const fs::path& sourceDir,
                                const fs::path& outputPath,
                                const PackWriteOptions& options) const {
    for (const auto& fmt : PackFormatRegistry::instance().all()) {
        if (fmt->kind() == kind) {
            return fmt->createFromDirectory(sourceDir, outputPath, options);
        }
    }
    return Error{ErrorCode::FormatUnsupported, "PackWriter: format yok."};
}

} // namespace fkgames
