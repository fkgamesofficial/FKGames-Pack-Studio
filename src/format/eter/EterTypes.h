#pragma once

#include <cstdint>

namespace fkgames::eter {

/**
 * Type 2 (LZO + XTEA) root.eix / root.epk üzerinde doğrulandı.
 * Diğer type değerleri bu sürümde uygulanmaz.
 *
 * Type 0: raw — uygulanmadı
 * Type 1: LZO — uygulanmadı
 * Type 2: XTEA + LZO — doğrulandı
 * Type 3: Panama — uygulanmadı
 * Type 4: hybrid crypt — uygulanmadı
 * Type 5: map-bound hybrid — uygulanmadı
 * Type 6: XTEA + Snappy — uygulanmadı
 */
enum class EterContentType : std::uint32_t {
    Raw = 0,
    Lzo = 1,
    LzoXtea = 2,
    Panama = 3,
    Hybrid = 4,
    HybridMap = 5,
    SnappyXtea = 6,
    Unknown = 0xFFFFFFFFu
};

inline constexpr char kOuterFourCC[] = "MCOZ";
inline constexpr char kIndexFourCC[] = "EPKD";

} // namespace fkgames::eter
