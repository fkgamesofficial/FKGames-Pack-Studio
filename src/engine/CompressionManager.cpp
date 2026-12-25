#include "engine/CompressionManager.h"

namespace fkgames {

Result<std::vector<std::uint8_t>> CompressionManager::compress(
    const std::vector<std::uint8_t>&, int) const {
    return Error::notImplemented("CompressionManager::compress (zstd)", 6);
}

Result<std::vector<std::uint8_t>> CompressionManager::decompress(
    const std::vector<std::uint8_t>&, std::size_t) const {
    return Error::notImplemented("CompressionManager::decompress", 6);
}

} // namespace fkgames
