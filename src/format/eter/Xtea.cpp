#include "format/eter/Xtea.h"

#include <cstring>

namespace fkgames::eter {

namespace {

void decryptBlock(std::uint32_t& v0, std::uint32_t& v1,
                  const std::array<std::uint32_t, 4>& key) {
    constexpr std::uint32_t delta = 0x9E3779B9u;
    std::uint32_t sum = delta * 32u;
    for (int i = 0; i < 32; ++i) {
        v1 -= (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + key[(sum >> 11) & 3]);
        sum -= delta;
        v0 -= (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + key[sum & 3]);
    }
}

void encryptBlock(std::uint32_t& v0, std::uint32_t& v1,
                  const std::array<std::uint32_t, 4>& key) {
    constexpr std::uint32_t delta = 0x9E3779B9u;
    std::uint32_t sum = 0;
    for (int i = 0; i < 32; ++i) {
        v0 += (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + key[sum & 3]);
        sum += delta;
        v1 += (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + key[(sum >> 11) & 3]);
    }
}

} // namespace

std::vector<std::uint8_t> xteaDecrypt(
    const std::uint8_t* data, std::size_t size,
    const std::array<std::uint32_t, 4>& key) {
    std::vector<std::uint8_t> out(size);
    if (data == nullptr || size < 8) {
        if (data != nullptr && size > 0) {
            std::memcpy(out.data(), data, size);
        }
        return out;
    }
    const std::size_t blocks = size / 8;
    for (std::size_t i = 0; i < blocks; ++i) {
        std::uint32_t v0 = 0;
        std::uint32_t v1 = 0;
        std::memcpy(&v0, data + i * 8, 4);
        std::memcpy(&v1, data + i * 8 + 4, 4);
        decryptBlock(v0, v1, key);
        std::memcpy(out.data() + i * 8, &v0, 4);
        std::memcpy(out.data() + i * 8 + 4, &v1, 4);
    }
    const std::size_t tail = size % 8;
    if (tail != 0) {
        std::memcpy(out.data() + blocks * 8, data + blocks * 8, tail);
    }
    return out;
}

std::vector<std::uint8_t> xteaEncrypt(
    const std::uint8_t* data, std::size_t size,
    const std::array<std::uint32_t, 4>& key) {
    std::vector<std::uint8_t> out(size);
    if (data == nullptr || size < 8) {
        if (data != nullptr && size > 0) {
            std::memcpy(out.data(), data, size);
        }
        return out;
    }
    const std::size_t blocks = size / 8;
    for (std::size_t i = 0; i < blocks; ++i) {
        std::uint32_t v0 = 0;
        std::uint32_t v1 = 0;
        std::memcpy(&v0, data + i * 8, 4);
        std::memcpy(&v1, data + i * 8 + 4, 4);
        encryptBlock(v0, v1, key);
        std::memcpy(out.data() + i * 8, &v0, 4);
        std::memcpy(out.data() + i * 8 + 4, &v1, 4);
    }
    const std::size_t tail = size % 8;
    if (tail != 0) {
        std::memcpy(out.data() + blocks * 8, data + blocks * 8, tail);
    }
    return out;
}


} // namespace fkgames::eter
