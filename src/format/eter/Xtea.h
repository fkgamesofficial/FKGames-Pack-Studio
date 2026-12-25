#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace fkgames::eter {

/// PackMakerLite 0x43ff30 ile aynı XTEA çözme: 32 tur, delta 0x9E3779B9.
std::vector<std::uint8_t> xteaDecrypt(
    const std::uint8_t* data, std::size_t size,
    const std::array<std::uint32_t, 4>& key);

/// decryptBlock tersi. Aynı delta, 32 tur ve anahtar düzeni.
std::vector<std::uint8_t> xteaEncrypt(
    const std::uint8_t* data, std::size_t size,
    const std::array<std::uint32_t, 4>& key);

} // namespace fkgames::eter
