#pragma once

#include "core/Types.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace fkgames {

namespace fs = std::filesystem;

struct FkFile {
    std::string name; // UTF-8
    std::vector<std::uint8_t> data;
};

class FkGamesWriter {
public:
    Result<bool> write(const fs::path& sourceDir, const fs::path& outputPath,
                       const PackWriteOptions& options);
    Result<bool> writeFiles(const std::vector<FkFile>& files, const fs::path& outputPath);
};

} // namespace fkgames
