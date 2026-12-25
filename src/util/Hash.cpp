#include "util/Hash.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cstring>

namespace fkgames {

namespace {

// Compact SHA-256 (public domain style implementation)
struct Sha256Ctx {
    std::uint64_t bitlen{0};
    std::uint32_t state[8]{};
    std::uint8_t data[64]{};
    std::uint32_t datalen{0};
};

constexpr std::uint32_t rotr(std::uint32_t x, std::uint32_t n) {
    return (x >> n) | (x << (32 - n));
}

void sha256Transform(Sha256Ctx& ctx, const std::uint8_t data[64]) {
    static const std::uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1,
        0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
        0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786,
        0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
        0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
        0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b,
        0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a,
        0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
        0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

    std::uint32_t m[64];
    for (int i = 0, j = 0; i < 16; ++i, j += 4) {
        m[i] = (static_cast<std::uint32_t>(data[j]) << 24) |
               (static_cast<std::uint32_t>(data[j + 1]) << 16) |
               (static_cast<std::uint32_t>(data[j + 2]) << 8) |
               (static_cast<std::uint32_t>(data[j + 3]));
    }
    for (int i = 16; i < 64; ++i) {
        const std::uint32_t s0 =
            rotr(m[i - 15], 7) ^ rotr(m[i - 15], 18) ^ (m[i - 15] >> 3);
        const std::uint32_t s1 =
            rotr(m[i - 2], 17) ^ rotr(m[i - 2], 19) ^ (m[i - 2] >> 10);
        m[i] = m[i - 16] + s0 + m[i - 7] + s1;
    }

    std::uint32_t a = ctx.state[0], b = ctx.state[1], c = ctx.state[2],
                  d = ctx.state[3], e = ctx.state[4], f = ctx.state[5],
                  g = ctx.state[6], h = ctx.state[7];

    for (int i = 0; i < 64; ++i) {
        const std::uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
        const std::uint32_t ch = (e & f) ^ ((~e) & g);
        const std::uint32_t t1 = h + S1 + ch + k[i] + m[i];
        const std::uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
        const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        const std::uint32_t t2 = S0 + maj;
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }

    ctx.state[0] += a;
    ctx.state[1] += b;
    ctx.state[2] += c;
    ctx.state[3] += d;
    ctx.state[4] += e;
    ctx.state[5] += f;
    ctx.state[6] += g;
    ctx.state[7] += h;
}

void sha256Init(Sha256Ctx& ctx) {
    ctx.bitlen = 0;
    ctx.datalen = 0;
    ctx.state[0] = 0x6a09e667;
    ctx.state[1] = 0xbb67ae85;
    ctx.state[2] = 0x3c6ef372;
    ctx.state[3] = 0xa54ff53a;
    ctx.state[4] = 0x510e527f;
    ctx.state[5] = 0x9b05688c;
    ctx.state[6] = 0x1f83d9ab;
    ctx.state[7] = 0x5be0cd19;
}

void sha256Update(Sha256Ctx& ctx, const std::uint8_t* data, std::size_t len) {
    for (std::size_t i = 0; i < len; ++i) {
        ctx.data[ctx.datalen++] = data[i];
        if (ctx.datalen == 64) {
            sha256Transform(ctx, ctx.data);
            ctx.bitlen += 512;
            ctx.datalen = 0;
        }
    }
}

std::string sha256Final(Sha256Ctx& ctx) {
    std::uint32_t i = ctx.datalen;
    if (ctx.datalen < 56) {
        ctx.data[i++] = 0x80;
        while (i < 56) {
            ctx.data[i++] = 0x00;
        }
    } else {
        ctx.data[i++] = 0x80;
        while (i < 64) {
            ctx.data[i++] = 0x00;
        }
        sha256Transform(ctx, ctx.data);
        std::memset(ctx.data, 0, 56);
    }

    ctx.bitlen += static_cast<std::uint64_t>(ctx.datalen) * 8;
    ctx.data[63] = static_cast<std::uint8_t>(ctx.bitlen);
    ctx.data[62] = static_cast<std::uint8_t>(ctx.bitlen >> 8);
    ctx.data[61] = static_cast<std::uint8_t>(ctx.bitlen >> 16);
    ctx.data[60] = static_cast<std::uint8_t>(ctx.bitlen >> 24);
    ctx.data[59] = static_cast<std::uint8_t>(ctx.bitlen >> 32);
    ctx.data[58] = static_cast<std::uint8_t>(ctx.bitlen >> 40);
    ctx.data[57] = static_cast<std::uint8_t>(ctx.bitlen >> 48);
    ctx.data[56] = static_cast<std::uint8_t>(ctx.bitlen >> 56);
    sha256Transform(ctx, ctx.data);

    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (int j = 0; j < 8; ++j) {
        oss << std::setw(8) << ctx.state[j];
    }
    return oss.str();
}

} // namespace

std::string Hash::sha256Hex(const std::uint8_t* data, std::size_t len) {
    Sha256Ctx ctx;
    sha256Init(ctx);
    if (data && len > 0) {
        sha256Update(ctx, data, len);
    }
    return sha256Final(ctx);
}

std::string Hash::sha256Hex(const std::vector<std::uint8_t>& data) {
    return sha256Hex(data.data(), data.size());
}

Result<std::string> Hash::sha256FileHex(
    const fs::path& path, CancelToken* cancel, ProgressFn progress) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return Error{ErrorCode::IoError, "SHA-256: dosya acilamadi: " + path.string()};
    }
    std::uint64_t total = 0;
    {
        std::error_code ec;
        if (fs::is_regular_file(path, ec) && !ec) {
            total = static_cast<std::uint64_t>(fs::file_size(path, ec));
        }
    }
    Sha256Ctx ctx;
    sha256Init(ctx);
    std::uint8_t buf[8192];
    std::uint64_t readTotal = 0;
    while (in) {
        if (cancel && cancel->isCancelled()) {
            return Error{ErrorCode::Cancelled, "SHA-256 iptal edildi"};
        }
        in.read(reinterpret_cast<char*>(buf), sizeof(buf));
        const auto n = in.gcount();
        if (n > 0) {
            sha256Update(ctx, buf, static_cast<std::size_t>(n));
            readTotal += static_cast<std::uint64_t>(n);
            if (progress) {
                progress(readTotal, total);
            }
        }
    }
    if (cancel && cancel->isCancelled()) {
        return Error{ErrorCode::Cancelled, "SHA-256 iptal edildi"};
    }
    return sha256Final(ctx);
}


} // namespace fkgames
