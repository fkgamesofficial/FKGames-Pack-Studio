#pragma once

#include "core/Types.h"
#include "util/CancelToken.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace fkgames {

namespace fs = std::filesystem;

class Hash {
public:
    using ProgressFn = std::function<void(std::uint64_t bytesRead, std::uint64_t totalHint)>;

    static std::string sha256Hex(const std::uint8_t* data, std::size_t len);
    static std::string sha256Hex(const std::vector<std::uint8_t>& data);

    /// Streamed SHA-256. Optional cancel + progress. Does not write the file.
    static Result<std::string> sha256FileHex(
        const fs::path& path,
        CancelToken* cancel = nullptr,
        ProgressFn progress = nullptr);
};

} // namespace fkgames
