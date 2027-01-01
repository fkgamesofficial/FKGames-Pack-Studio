#pragma once
#include "core/Result.h"
#include <string>
#include <vector>
#include <cstdint>
#include <filesystem>

namespace fkgames {
struct FkV3File {
    std::string name;
    std::vector<std::uint8_t> data;
};

class FkGamesV3Writer {
public:
    Result<bool> write(const std::vector<FkV3File>& files,
                       const std::filesystem::path& output,
                       const std::string& password);
};

class FkGamesV3Reader {
public:
    Result<std::vector<FkV3File>> read(const std::filesystem::path& input,
                                        const std::string& password);
};
} // namespace fkgames
