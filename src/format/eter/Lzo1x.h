#pragma once

#include "core/Types.h"

#include <cstdint>
#include <vector>

namespace fkgames::eter {

/// lzo1x açma. Beklenen çıktı boyutu aşılırsa veya girdi taşarsa hata.
Result<std::vector<std::uint8_t>> lzo1xDecompress(
    const std::uint8_t* src, std::size_t srcLen, std::size_t expectedSize);

/// Mevcut lzo1xDecompress ile açılabilen LZO1X. Yalnızca literal + EOF.
Result<std::vector<std::uint8_t>> lzo1xCompress(
    const std::uint8_t* src, std::size_t srcLen);

} // namespace fkgames::eter
