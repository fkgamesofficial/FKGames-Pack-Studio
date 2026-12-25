#pragma once

#include "core/Types.h"

#include <cstdint>
#include <vector>

namespace fkgames {

class CompressionManager {
public:
    Result<std::vector<std::uint8_t>> compress(
        const std::vector<std::uint8_t>& input, int level) const;
    Result<std::vector<std::uint8_t>> decompress(
        const std::vector<std::uint8_t>& input,
        std::size_t expectedSize) const;
};

} // namespace fkgames
