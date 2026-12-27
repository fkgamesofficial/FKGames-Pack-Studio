#pragma once

#include "core/Types.h"
#include "format/eter/EterKeys.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace fkgames::mdp {

namespace fs = std::filesystem;

/// Deneysel MDP kayıt okuyucusu.
/// data00.mdp: Type 2 veri anahtarıyla XTEA + iç MCOZ + LZO1X.
/// property.mdp: şifresiz iç MCOZ + LZO1X kayıtları.
/// Dosya adları data00.mdp için data00.mdx indeksinden gelir; MDX henüz çözülmedi.
struct MdpEntry {
    std::uint32_t index{0};
    std::uint64_t offset{0};
    std::uint32_t rawSize{0};
    std::vector<std::uint8_t> data;
};

class MdpReader {
public:
    explicit MdpReader(eter::EterKeys keys = eter::verifiedType2Keys());

    Result<std::vector<MdpEntry>> read(const fs::path& path) const;

private:
    eter::EterKeys keys_;
};

} // namespace fkgames::mdp
