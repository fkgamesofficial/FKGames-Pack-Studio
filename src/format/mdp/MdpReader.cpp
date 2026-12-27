#include "format/mdp/MdpReader.h"

#include "format/eter/Lzo1x.h"
#include "format/eter/Xtea.h"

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

} // namespace fkgames::mdp
