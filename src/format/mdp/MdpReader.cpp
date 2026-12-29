#include "format/mdp/MdpReader.h"

#include "format/eter/Lzo1x.h"
#include "format/eter/Xtea.h"

#include <cstring>
#include <fstream>
#include <utility>

namespace fkgames::mdp {
namespace {

constexpr std::uint32_t kMaxCompressedSize = 8u * 1024u * 1024u;
constexpr std::uint32_t kMaxRawSize = 16u * 1024u * 1024u;

std::uint32_t readU32(const std::vector<std::uint8_t>& f, std::size_t o) {
    return static_cast<std::uint32_t>(f[o]) |
           (static_cast<std::uint32_t>(f[o + 1]) << 8) |
           (static_cast<std::uint32_t>(f[o + 2]) << 16) |
           (static_cast<std::uint32_t>(f[o + 3]) << 24);
}

bool isMcoz(const std::vector<std::uint8_t>& f, std::size_t o) {
    return o <= f.size() && f.size() - o >= 4 &&
           f[o] == 'M' && f[o + 1] == 'C' &&
           f[o + 2] == 'O' && f[o + 3] == 'Z';
}
bool isMdx1(const std::vector<std::uint8_t>& f) {
    return f.size() >= 4 && f[0] == 'M' && f[1] == 'D' && f[2] == 'X' && f[3] == '1';
}
}

} // namespace

MdpReader::MdpReader(eter::EterKeys keys) : keys_(keys) {}

Result<std::vector<MdpEntry>> MdpReader::read(const fs::path& path) const {
    std::ifstream in(path, std::ios::binary);
    if (!in) return Error{ErrorCode::IoError, "MDP dosyası açılamadı."};

    std::vector<std::uint8_t> file((std::istreambuf_iterator<char>(in)), {});
    if (file.size() < 20 || !isMcoz(file, 0)) {
        return Error{ErrorCode::FormatUnsupported, "MDP MCOZ başlığı yok."};
    }

    std::vector<MdpEntry> entries;
    std::size_t i = 0;
    while (i <= file.size() && file.size() - i >= 20) {
        if (!isMcoz(file, i)) {
            ++i;
            continue;
        }

        const auto encryptedSize = readU32(file, i + 4);
        const auto compressedSize = readU32(file, i + 8);
        const auto rawSize = readU32(file, i + 12);
        if (compressedSize == 0 || compressedSize > kMaxCompressedSize ||
            rawSize == 0 || rawSize > kMaxRawSize) {
            ++i;
            continue;
        }

        Result<std::vector<std::uint8_t>> decoded =
            Error{ErrorCode::FormatCorrupt, "MCOZ kaydı doğrulanamadı."};
        std::size_t recordSize = 0;

        if (encryptedSize == 0) {
            // property.mdp: MCOZ header + inner MCOZ marker + plain LZO1X stream.
            if (!isMcoz(file, i + 16) ||
                compressedSize > file.size() - (i + 20)) {
                ++i;
                continue;
            }
            decoded = eter::lzo1xDecompress(
                file.data() + i + 20, compressedSize, rawSize);
            recordSize = 20u + compressedSize;
        } else {
            // data00.mdp: XTEA-encrypted inner MCOZ marker + LZO1X stream.
            if (encryptedSize < 8 || encryptedSize % 8 != 0 ||
                encryptedSize > kMaxCompressedSize ||
                encryptedSize > file.size() - (i + 16)) {
                ++i;
                continue;
            }

            const auto decrypted = eter::xteaDecrypt(
                file.data() + i + 16, encryptedSize, keys_.dataKey);
            if (decrypted.size() < 4u + compressedSize ||
                decrypted[0] != 'M' || decrypted[1] != 'C' ||
                decrypted[2] != 'O' || decrypted[3] != 'Z') {
                ++i;
                continue;
            }
            decoded = eter::lzo1xDecompress(
                decrypted.data() + 4, compressedSize, rawSize);
            recordSize = 16u + encryptedSize;
        }

        if (!decoded) {
            ++i;
            continue;
        }

        MdpEntry entry;
        entry.index = static_cast<std::uint32_t>(entries.size());
        entry.offset = i;
        entry.rawSize = rawSize;
        entry.data = std::move(decoded.value());
        entries.push_back(std::move(entry));

        // Skip the complete validated record; resume byte-scanning after invalid gaps.
        i += recordSize;
    }

    if (entries.empty()) {
        return Error{ErrorCode::FormatUnsupported,
                     "MDP içinde doğrulanmış MCOZ/LZO kaydı yok. Anahtar veya format uymuyor."};
    }
    return entries;
}

MdxReader::MdxReader(std::array<std::uint32_t, 4> key) : key_(key) {}

Result<std::vector<MdxEntry>> MdxReader::read(const fs::path& path) const {
    std::ifstream in(path, std::ios::binary);
    if (!in) return Error{ErrorCode::IoError, "MDX dosyası açılamadı."};
    std::vector<std::uint8_t> file((std::istreambuf_iterator<char>(in)), {});
    if (file.size() < 20 || !isMdx1(file) || !isMcoz(file, 4))
        return Error{ErrorCode::FormatUnsupported, "MDX1+MCOZ başlığı yok."};

    const auto enc = readU32(file, 8);
    const auto raw = readU32(file, 16);
    if (enc < 16 || 20 + enc > file.size() || raw < 12 || raw > 32u * 1024 * 1024)
        return Error{ErrorCode::FormatCorrupt, "MDX uzunluk alanı geçersiz."};

    auto dec = eter::xteaDecrypt(file.data() + 20, enc, key_);
    if (dec.size() < 5 || std::memcmp(dec.data(), "MCOZ", 4) != 0)
        return Error{ErrorCode::FormatUnsupported, "MDX XTEA sonrası MCOZ yok. Anahtar uymuyor."};
    auto out = eter::lzo1xDecompress(dec.data() + 4, dec.size() - 4, raw);
    if (!out) return out.error();
    const auto& v = out.value();
    if (v.size() < 12 || std::memcmp(v.data(), "EPKD", 4) != 0)
        return Error{ErrorCode::FormatUnsupported, "MDX açıldı ama EPKD değil."};
    const auto version = readU32(v, 4);
    const auto count = readU32(v, 8);
    if (version != 2)
        return Error{ErrorCode::FormatUnsupported, "MDX EPKD sürümü 2 değil."};
    const std::size_t need = 12u + static_cast<std::size_t>(count) * 192u;
    if (count > 200000 || need > v.size())
        return Error{ErrorCode::FormatCorrupt, "MDX kayıt sayısı dosyaya sığmıyor."};

    std::vector<MdxEntry> entries;
    entries.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::size_t rec = 12u + static_cast<std::size_t>(i) * 192u;
        MdxEntry e;
        e.id = readU32(v, rec);
        const char* name = reinterpret_cast<const char*>(v.data() + rec + 4);
        const std::size_t nlen = ::strnlen(name, 160);
        e.name.assign(name, nlen);
        e.alignedSize = readU32(v, rec + 0xAC);
        e.objectSize = readU32(v, rec + 0xB0);
        e.offset = readU32(v, rec + 0xB8);
        e.type = readU32(v, rec + 0xBC);
        entries.push_back(std::move(e));
    }
    return entries;
}

} // namespace fkgames::mdp
