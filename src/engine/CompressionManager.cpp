#include "engine/CompressionManager.h"

#include "security/CryptoApi.h"

namespace fkgames {

Result<std::vector<std::uint8_t>> CompressionManager::compress(
    const std::vector<std::uint8_t>& input, int level) const {
#if !defined(FKGAMES_HAS_ZSTD)
    (void)input; (void)level;
    return Error::notImplemented("CompressionManager::compress (libzstd yok)", 6);
#else
    if (level < 1 || level > 19)
        return Error{ErrorCode::InvalidArgument, "Zstd seviyesi 1-19 olmalı."};
    if (input.size() > (64ull << 20))
        return Error{ErrorCode::InvalidArgument, "Tek seferde 64 MiB üzeri sıkıştırma reddedildi."};
    const std::size_t bound = ZSTD_compressBound(input.size());
    std::vector<std::uint8_t> out(bound);
    const std::size_t n = ZSTD_compress(out.data(), out.size(),
                                        input.empty() ? nullptr : input.data(),
                                        input.size(), level);
    if (ZSTD_isError(n))
        return Error{ErrorCode::CryptoError, std::string("Zstd sıkıştırma hatası: ") + ZSTD_getErrorName(n)};
    out.resize(n);
    return out;
#endif
}

Result<std::vector<std::uint8_t>> CompressionManager::decompress(
    const std::vector<std::uint8_t>& input, std::size_t expectedSize) const {
#if !defined(FKGAMES_HAS_ZSTD)
    (void)input; (void)expectedSize;
    return Error::notImplemented("CompressionManager::decompress (libzstd yok)", 6);
#else
    if (input.empty())
        return Error{ErrorCode::InvalidArgument, "Sıkıştırılmış veri boş."};
    if (expectedSize == 0 || expectedSize > (64ull << 20))
        return Error{ErrorCode::InvalidArgument, "Beklenen açılmış boyut geçersiz veya 64 MiB sınırını aşıyor."};
    const unsigned long long frame = ZSTD_getFrameContentSize(input.data(), input.size());
    if (frame != static_cast<unsigned long long>(-1) && frame != static_cast<unsigned long long>(-2)
        && frame != expectedSize) {
        return Error{ErrorCode::FormatCorrupt, "Zstd çerçeve boyutu beklenen boyutla uyuşmuyor."};
    }
    std::vector<std::uint8_t> out(expectedSize);
    const std::size_t n = ZSTD_decompress(out.data(), out.size(), input.data(), input.size());
    if (ZSTD_isError(n))
        return Error{ErrorCode::FormatCorrupt, std::string("Zstd açma hatası: ") + ZSTD_getErrorName(n)};
    if (n != expectedSize)
        return Error{ErrorCode::FormatCorrupt, "Açılan boyut beklenen boyutla uyuşmuyor."};
    return out;
#endif
}

} // namespace fkgames
