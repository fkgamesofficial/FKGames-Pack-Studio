#pragma once

#include "core/Types.h"
#include "format/eter/EterKeys.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace fkgames::mdp {

namespace fs = std::filesystem;

/// Deneysel Metin2 .mdp okuyucu.
/// Doğrulanan yapı: MCOZ başlık + Type 2 veri anahtarıyla XTEA + 4 bayt MCOZ + LZO1X.
/// Dosya adları bu dosyada yok. İndeks data00.mdx içindedir ve henüz çözülmedi.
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
