#pragma once

#include "core/Types.h"

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace fkgames {

namespace fs = std::filesystem;

struct BatchItemResult {
    fs::path path;
    bool success{false};
    std::string message;
};

class BatchProcessor {
public:
    using ProgressFn =
        std::function<void(std::size_t current, std::size_t total,
                           const std::string& label)>;

    Result<std::vector<BatchItemResult>> extractMany(
        const std::vector<fs::path>& packs, const fs::path& outputRoot,
        ProgressFn progress) const;
};

} // namespace fkgames
