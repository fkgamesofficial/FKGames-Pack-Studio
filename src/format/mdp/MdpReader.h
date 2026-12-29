#pragma once

#include "core/Types.h"
#include "format/eter/EterKeys.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace fkgames::mdp {

namespace fs = std::filesystem;

/// Deneysel Metin2 .mdp okuyucu.
/// data00.mdp: Type 2 veri anahtarıyla XTEA + iç MCOZ + LZO1X.
/// property.mdp: şifresiz iç MCOZ + LZO1X (enc_len=0) kayıtları.
/// MDX indeksi ayrı MdxReader ile açılır (EPKD v2).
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

/// Ruby istemcisinden doğrulanan MDX indeks anahtarı.
/// metin2client.exe 0x561c70: 0x6d1c47a3, 0x2b98f05e, 0x91e3d7c4, 0x5a0f2b86
inline std::array<std::uint32_t, 4> rubyMdxIndexKey() {
    return {0x6d1c47a3u, 0x2b98f05eu, 0x91e3d7c4u, 0x5a0f2b86u};
}

/// .mdx indeks kaydı. Açılan içerik EPKD v2, kayıt boyu 192.
struct MdxEntry {
    std::uint32_t id{0};
    std::string name;
    std::uint32_t alignedSize{0};
    std::uint32_t objectSize{0};
    std::uint32_t offset{0};
    std::uint32_t type{0};
};

class MdxReader {
public:
    explicit MdxReader(std::array<std::uint32_t, 4> key = rubyMdxIndexKey());

    Result<std::vector<MdxEntry>> read(const fs::path& path) const;

private:
    std::array<std::uint32_t, 4> key_;
};

} // namespace fkgames::mdp
