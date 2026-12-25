#include "format/eter/McozObject.h"

#include "format/eter/Lzo1x.h"
#include "format/eter/Xtea.h"

#include <cstring>

namespace fkgames::eter {

namespace {

constexpr std::size_t kMaxField = 512u * 1024u * 1024u; // uint32 alan; uygulama tavanı

std::uint32_t readU32(const std::uint8_t* p) {
    std::uint32_t v = 0;
    std::memcpy(&v, p, 4);
    return v;
}

} // namespace

Result<McozHeader> readMcozHeader(const std::uint8_t* object, std::size_t objectSize) {
    if (object == nullptr || objectSize < 16) {
        return Error{ErrorCode::FormatCorrupt, "MCOZ başlığı eksik."};
    }
    if (!(object[0] == 'M' && object[1] == 'C' && object[2] == 'O' && object[3] == 'Z')) {
        return Error{ErrorCode::FormatCorrupt, "MCOZ imzası yok."};
    }
    McozHeader h;
    h.encryptedSize = readU32(object + 4);
    h.compressedSize = readU32(object + 8);
    h.uncompressedSize = readU32(object + 12);
    if (h.encryptedSize == 0 || h.encryptedSize > kMaxField ||
        h.compressedSize == 0 || h.compressedSize > kMaxField ||
        h.uncompressedSize == 0 || h.uncompressedSize > kMaxField) {
        return Error{ErrorCode::FormatCorrupt, "MCOZ uzunluk alanı geçersiz."};
    }
    if (static_cast<std::uint64_t>(16) + h.encryptedSize > objectSize &&
        static_cast<std::uint64_t>(16) + h.encryptedSize > objectSize) {
        // Ciphertext starts at +0x10. The 16-byte header plus encryptedSize must fit.
    }
    if (static_cast<std::uint64_t>(0x10) + h.encryptedSize > objectSize) {
        return Error{ErrorCode::FormatCorrupt, "MCOZ şifreli gövde dosya sınırını aşıyor."};
    }
    return h;
}

Result<std::vector<std::uint8_t>> decodeMcoz(
    const std::uint8_t* object, std::size_t objectSize,
    const std::array<std::uint32_t, 4>& key) {
    auto header = readMcozHeader(object, objectSize);
    if (!header) return header.error();
    const auto& h = header.value();

    const auto decrypted = xteaDecrypt(object + 0x10, h.encryptedSize, key);
    if (decrypted.size() < 4 ||
        !(decrypted[0] == 'M' && decrypted[1] == 'C' &&
          decrypted[2] == 'O' && decrypted[3] == 'Z')) {
        return Error{ErrorCode::CryptoError, "XTEA sonrası iç MCOZ yok (anahtar veya veri hatalı)."};
    }
    if (static_cast<std::uint64_t>(4) + h.compressedSize > decrypted.size()) {
        return Error{ErrorCode::FormatCorrupt, "LZO uzunluğu çözülen veriyi aşıyor."};
    }
    auto plain = lzo1xDecompress(decrypted.data() + 4, h.compressedSize, h.uncompressedSize);
    if (!plain) return plain.error();
    if (plain.value().size() != h.uncompressedSize) {
        return Error{ErrorCode::FormatCorrupt, "Açılan boyut beklenen boyutla uyuşmuyor."};
    }
    return plain;
}

Result<std::vector<std::uint8_t>> encodeMcoz(
    const std::uint8_t* plain, std::size_t plainSize,
    const std::array<std::uint32_t, 4>& key) {
    if (plain == nullptr || plainSize == 0 || plainSize > kMaxField) {
        return Error{ErrorCode::InvalidArgument, "MCOZ düz veri boyutu geçersiz."};
    }
    auto lzo = lzo1xCompress(plain, plainSize);
    if (!lzo) return lzo.error();
    std::vector<std::uint8_t> body;
    body.reserve(4 + lzo.value().size() + 8);
    body.push_back('M');
    body.push_back('C');
    body.push_back('O');
    body.push_back('Z');
    body.insert(body.end(), lzo.value().begin(), lzo.value().end());
    while (body.size() % 8 != 0) body.push_back(0);
    const auto enc = xteaEncrypt(body.data(), body.size(), key);
    std::vector<std::uint8_t> out(16 + enc.size());
    out[0] = 'M';
    out[1] = 'C';
    out[2] = 'O';
    out[3] = 'Z';
    const auto put = [](std::uint8_t* p, std::uint32_t v) {
        std::memcpy(p, &v, 4);
    };
    put(out.data() + 4, static_cast<std::uint32_t>(enc.size()));
    put(out.data() + 8, static_cast<std::uint32_t>(lzo.value().size()));
    put(out.data() + 12, static_cast<std::uint32_t>(plainSize));
    std::memcpy(out.data() + 16, enc.data(), enc.size());
    return out;
}

} // namespace fkgames::eter
