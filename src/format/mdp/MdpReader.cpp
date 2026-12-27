#include "format/mdp/MdpReader.h"

#include "format/eter/Lzo1x.h"
#include "format/eter/Xtea.h"

#include <fstream>

namespace fkgames::mdp {
namespace {
std::uint32_t readU32(const std::vector<std::uint8_t>& f, std::size_t o) {
    return static_cast<std::uint32_t>(f[o]) |
           (static_cast<std::uint32_t>(f[o + 1]) << 8) |
           (static_cast<std::uint32_t>(f[o + 2]) << 16) |
           (static_cast<std::uint32_t>(f[o + 3]) << 24);
}
bool isMcoz(const std::vector<std::uint8_t>& f, std::size_t o) {
    return o + 4 <= f.size() && f[o] == 'M' && f[o + 1] == 'C' && f[o + 2] == 'O' && f[o + 3] == 'Z';
}
}

MdpReader::MdpReader(eter::EterKeys keys) : keys_(keys) {}

Result<std::vector<MdpEntry>> MdpReader::read(const fs::path& path) const {
    std::ifstream in(path, std::ios::binary);
    if (!in) return Error{ErrorCode::IoError, "MDP dosyası açılamadı."};
    std::vector<std::uint8_t> file((std::istreambuf_iterator<char>(in)), {});
    if (file.size() < 16 || !isMcoz(file, 0))
        return Error{ErrorCode::FormatUnsupported, "MDP MCOZ başlığı yok."};

    std::vector<MdpEntry> entries;
    for (std::size_t i = 0; i + 16 < file.size(); ++i) {
        if (!isMcoz(file, i)) continue;
        const auto enc = readU32(file, i + 4);
        const auto raw = readU32(file, i + 12);
        if (enc < 16 || enc > 8u * 1024 * 1024 || raw < 1 || raw > 16u * 1024 * 1024)
            continue;
        if (i + 16 + enc > file.size()) continue;
        auto dec = eter::xteaDecrypt(file.data() + i + 16, enc, keys_.dataKey);
        if (dec.size() < 5 || !(dec[0] == 'M' && dec[1] == 'C' && dec[2] == 'O' && dec[3] == 'Z'))
            continue;
        auto out = eter::lzo1xDecompress(dec.data() + 4, dec.size() - 4, raw);
        if (!out) continue;
        MdpEntry e;
        e.index = static_cast<std::uint32_t>(entries.size());
        e.offset = i;
        e.rawSize = raw;
        e.data = std::move(out.value());
        entries.push_back(std::move(e));
    }
    if (entries.empty())
        return Error{ErrorCode::FormatUnsupported, "MDP içinde doğrulanmış blok yok. Anahtar veya format uymuyor."};
    return entries;
}

} // namespace fkgames::mdp
