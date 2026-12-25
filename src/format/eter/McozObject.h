#pragma once

#include "core/Types.h"
#include "format/eter/EterKeys.h"

#include <array>
#include <cstdint>
#include <vector>

namespace fkgames::eter {

struct McozHeader {
    std::uint32_t encryptedSize{0};     ///< +0x04, XTEA uzunluğu
    std::uint32_t compressedSize{0};    ///< +0x08, LZO girdisi
    std::uint32_t uncompressedSize{0};  ///< +0x0C, beklenen çıktı
};

/// Doğrulanmış MCOZ nesnesi: 16 bayt başlık, şifreli veri +0x10.
Result<std::vector<std::uint8_t>> decodeMcoz(
    const std::uint8_t* object, std::size_t objectSize,
    const std::array<std::uint32_t, 4>& key);

Result<McozHeader> readMcozHeader(const std::uint8_t* object, std::size_t objectSize);

/// Type 2 MCOZ: 16 bayt başlık, şifreli veri +0x10.
/// İç gövde MCOZ + LZO, XTEA için 8 bayta sıfırla tamamlanır.
Result<std::vector<std::uint8_t>> encodeMcoz(
    const std::uint8_t* plain, std::size_t plainSize,
    const std::array<std::uint32_t, 4>& key);

} // namespace fkgames::eter
