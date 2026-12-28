#pragma once
#include "core/Result.h"
#include <filesystem>
#include <vector>
#include <cstdint>
#include <string>

namespace fkgames {

namespace fs = std::filesystem;

struct FkV2File {
    std::string name;
    std::vector<std::uint8_t> data;
};

class FkGamesV2Writer {
public:
    // password is user passphrase. Salt is generated and stored in the pack.
    Result<bool> write(const std::vector<FkV2File>& files,
                       const fs::path& output,
                       const std::string& password);
};

class FkGamesV2Reader {
public:
    Result<std::vector<FkV2File>> read(const fs::path& path,
                                       const std::string& password);
};

} // namespace fkgames
