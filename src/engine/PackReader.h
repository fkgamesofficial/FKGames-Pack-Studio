#pragma once

#include "core/Types.h"
#include "format/IPackFormat.h"

#include <filesystem>
#include <memory>
#include <vector>

namespace fkgames {

namespace fs = std::filesystem;

class PackReader {
public:
    Result<std::shared_ptr<IPackFormat>> resolve(const fs::path& path) const;
    Result<std::vector<PackEntryInfo>> list(const fs::path& path) const;
    Result<bool> extract(const fs::path& path, const fs::path& outDir) const;
};

} // namespace fkgames
