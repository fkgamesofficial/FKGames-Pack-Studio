#pragma once

#include "core/Types.h"

#include <filesystem>
#include <vector>

namespace fkgames {

namespace fs = std::filesystem;

class FileIo {
public:
    static Result<std::vector<std::uint8_t>> readAll(const fs::path& path);
    static Result<bool> writeAll(const fs::path& path,
                                 const std::vector<std::uint8_t>& data);
    /// temp dosyaya yazıp rename (atomik çıktı — Aşama 4+)
    static Result<bool> writeAtomic(const fs::path& finalPath,
                                    const std::vector<std::uint8_t>& data);
};

} // namespace fkgames
