#include "format/eter/EterKeys.h"
#include "format/eter/Xtea.h"

#include <cstdint>
#include <iostream>
#include <vector>

using namespace fkgames::eter;

static int g_failed = 0;
static int g_passed = 0;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        if (!(cond)) {                                                         \
            std::cerr << "FAIL: " << msg << "\n";                              \
            ++g_failed;                                                        \
        } else {                                                               \
            std::cout << "PASS: " << msg << "\n";                              \
            ++g_passed;                                                        \
        }                                                                      \
    } while (0)

static std::vector<std::uint8_t> bytes(std::size_t n, std::uint8_t fill) {
    return std::vector<std::uint8_t>(n, fill);
}

static std::vector<std::uint8_t> seq(std::size_t n) {
    std::vector<std::uint8_t> v(n);
    for (std::size_t i = 0; i < n; ++i) v[i] = static_cast<std::uint8_t>(i * 17u + 3u);
    return v;
}

static void expect_roundtrip(const std::vector<std::uint8_t>& in,
                             const std::array<std::uint32_t, 4>& key,
                             const char* label) {
    const auto enc = xteaEncrypt(in.data(), in.size(), key);
    CHECK(enc.size() == in.size(), std::string(label) + " encrypt size");
    const auto dec = xteaDecrypt(enc.data(), enc.size(), key);
    CHECK(dec == in, std::string(label) + " encrypt->decrypt");
    const auto decFirst = xteaDecrypt(in.data(), in.size(), key);
    const auto encBack = xteaEncrypt(decFirst.data(), decFirst.size(), key);
    CHECK(encBack == in, std::string(label) + " decrypt->encrypt");
}

static void test_edges() {
    const auto key = verifiedType2Keys().dataKey;
    const auto empty = xteaEncrypt(nullptr, 0, key);
    CHECK(empty.empty(), "null zero encrypt");
    const auto emptyDec = xteaDecrypt(nullptr, 0, key);
    CHECK(emptyDec.empty(), "null zero decrypt unchanged");

    for (std::size_t n : {1u, 7u}) {
        auto in = seq(n);
        auto enc = xteaEncrypt(in.data(), in.size(), key);
        CHECK(enc == in, "below-block encrypt is copy");
        auto dec = xteaDecrypt(enc.data(), enc.size(), key);
        CHECK(dec == in, "below-block roundtrip");
    }
}

static void test_blocks() {
    const auto keys = verifiedType2Keys();
    for (const auto& key : {keys.indexKey, keys.dataKey}) {
        expect_roundtrip(bytes(8, 0), key, "8 zero");
        expect_roundtrip(bytes(8, 0xFF), key, "8 ff");
        expect_roundtrip(seq(8), key, "8 seq");
        expect_roundtrip(seq(16), key, "16 seq");
        expect_roundtrip(seq(24), key, "24 seq");
        expect_roundtrip(seq(15), key, "15 tail");
        expect_roundtrip(seq(17), key, "17 tail");
        expect_roundtrip(seq(4096), key, "4096");
    }
}

static void test_tail_preserved() {
    const auto key = verifiedType2Keys().indexKey;
    auto in = seq(15);
    auto enc = xteaEncrypt(in.data(), in.size(), key);
    CHECK(enc.size() == 15, "tail size");
    CHECK(std::equal(enc.begin() + 8, enc.end(), in.begin() + 8), "tail copied");
    CHECK(!std::equal(enc.begin(), enc.begin() + 8, in.begin()), "block changed");
}

static void test_wrong_key() {
    const auto keys = verifiedType2Keys();
    auto in = seq(16);
    auto enc = xteaEncrypt(in.data(), in.size(), keys.dataKey);
    auto dec = xteaDecrypt(enc.data(), enc.size(), keys.indexKey);
    CHECK(dec != in, "wrong key does not roundtrip");
}

static void test_not_identity() {
    const auto key = verifiedType2Keys().dataKey;
    auto in = seq(8);
    auto enc = xteaEncrypt(in.data(), in.size(), key);
    CHECK(enc != in, "encrypt is not identity");
}

int main() {
    test_edges();
    test_blocks();
    test_tail_preserved();
    test_wrong_key();
    test_not_identity();
    std::cout << "\n=== XTEA: Passed=" << g_passed << " Failed=" << g_failed << " ===\n";
    return g_failed == 0 ? 0 : 1;
}
