#pragma once

#include <cstdint>

namespace fkgames::fmt {

/**
 * .fkgames üstbilgi tasarım iskeleti (binary layout Aşama 5'te kilitlenir).
 *
 * İlkeler (onaylı):
 * - Özel magic + format sürümü
 * - Tek dosya (EIX+EPK birleşik)
 * - Index + veri bölgeleri
 * - Sıkıştırma (zstd planı)
 * - AES-256-GCM (varsayılan açık, kullanıcı kapatabilir)
 * - Bütünlük doğrulaması
 */
inline constexpr char kFkGamesMagic[8] = {'F', 'K', 'G', 'A', 'M', 'E', 'S', '\0'};
inline constexpr std::uint16_t kFkGamesVersionMajor = 1;
inline constexpr std::uint16_t kFkGamesVersionMinor = 0;

enum class FkCompression : std::uint8_t {
    None = 0,
    Zstd = 1,
    // Reserved for future
};

enum class FkEncryption : std::uint8_t {
    None = 0,
    Aes256Gcm = 1,
};

} // namespace fkgames::fmt
