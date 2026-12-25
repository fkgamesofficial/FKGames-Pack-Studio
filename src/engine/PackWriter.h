#pragma once

#include "core/Types.h"

#include <filesystem>

namespace fkgames {

namespace fs = std::filesystem;

class PackWriter {
public:
    Result<bool> create(PackKind kind, const fs::path& sourceDir,
                        const fs::path& outputPath,
                        const PackWriteOptions& options) const;
};

} // namespace fkgames
