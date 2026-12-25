#include "format/eter/Lzo1x.h"

#include <cstring>

namespace fkgames::eter {

namespace {

constexpr std::size_t kMaxOutput = 512u * 1024u * 1024u;

} // namespace

Result<std::vector<std::uint8_t>> lzo1xDecompress(
    const std::uint8_t* src, std::size_t srcLen, std::size_t expectedSize) {
    if (src == nullptr || srcLen == 0) {
        return Error{ErrorCode::FormatCorrupt, "LZO girdisi boş."};
    }
    if (expectedSize == 0 || expectedSize > kMaxOutput) {
        return Error{ErrorCode::FormatCorrupt, "LZO beklenen boyut geçersiz."};
    }

    std::vector<std::uint8_t> out(expectedSize);
    const std::uint8_t* ip = src;
    const std::uint8_t* const ipEnd = src + srcLen;
    std::uint8_t* op = out.data();
    std::uint8_t* const opEnd = out.data() + expectedSize;

    auto needIp = [&](std::size_t n) { return ip + n <= ipEnd; };
    auto needOp = [&](std::size_t n) { return op + n <= opEnd; };

    auto copyLiterals = [&](std::size_t n) -> bool {
        if (!needIp(n) || !needOp(n)) return false;
        std::memcpy(op, ip, n);
        op += n;
        ip += n;
        return true;
    };

    auto copyMatch = [&](const std::uint8_t* m, std::size_t n) -> bool {
        if (m < out.data() || m >= op || !needOp(n)) return false;
        // Overlapping copy.
        for (std::size_t i = 0; i < n; ++i) {
            *op++ = *m++;
        }
        return true;
    };

    std::uint32_t t = 0;
    if (*ip > 17) {
        t = *ip++ - 17;
        if (t < 4) {
            if (!copyLiterals(t)) {
                return Error{ErrorCode::FormatCorrupt, "LZO literal taşması."};
            }
            if (!needIp(1)) {
                return Error{ErrorCode::FormatCorrupt, "LZO girdi bitti."};
            }
            t = *ip++;
            goto match;
        }
        if (!copyLiterals(t)) {
            return Error{ErrorCode::FormatCorrupt, "LZO başlangıç literal taşması."};
        }
        goto first_literal_run;
    }

    while (ip < ipEnd && op < opEnd) {
        t = *ip++;
        if (t >= 16) goto match;
        if (t == 0) {
            while (needIp(1) && *ip == 0) {
                t += 255;
                ++ip;
            }
            if (!needIp(1)) {
                return Error{ErrorCode::FormatCorrupt, "LZO uzunluk taşması."};
            }
            t += 15 + *ip++;
        }
        t += 3;
        if (!copyLiterals(t)) {
            return Error{ErrorCode::FormatCorrupt, "LZO literal kopyası başarısız."};
        }

    first_literal_run:
        if (!needIp(1)) {
            return Error{ErrorCode::FormatCorrupt, "LZO girdi bitti."};
        }
        t = *ip++;
        if (t >= 16) goto match;
        {
            if (!needIp(1)) {
                return Error{ErrorCode::FormatCorrupt, "LZO eşleşme ofseti eksik."};
            }
            const std::uint8_t* m = op - (1 + 0x0800);
            m -= t >> 2;
            m -= static_cast<std::size_t>(*ip++) << 2;
            if (!copyMatch(m, 3)) {
                return Error{ErrorCode::FormatCorrupt, "LZO kısa eşleşme geçersiz."};
            }
            goto match_done;
        }

    match:
        if (t >= 64) {
            if (!needIp(1)) {
                return Error{ErrorCode::FormatCorrupt, "LZO M2 ofseti eksik."};
            }
            const std::uint8_t* m = op - 1;
            m -= (t >> 2) & 7;
            m -= static_cast<std::size_t>(*ip++) << 3;
            t = (t >> 5) - 1;
            if (!copyMatch(m, t + 2)) {
                return Error{ErrorCode::FormatCorrupt, "LZO M2 eşleşme geçersiz."};
            }
        } else if (t >= 32) {
            t &= 31;
            if (t == 0) {
                while (needIp(1) && *ip == 0) {
                    t += 255;
                    ++ip;
                }
                if (!needIp(1)) {
                    return Error{ErrorCode::FormatCorrupt, "LZO M3 uzunluk taşması."};
                }
                t += 31 + *ip++;
            }
            if (!needIp(2)) {
                return Error{ErrorCode::FormatCorrupt, "LZO M3 ofseti eksik."};
            }
            const std::uint8_t* m = op - 1;
            m -= (ip[0] >> 2) + (static_cast<std::size_t>(ip[1]) << 6);
            ip += 2;
            if (!copyMatch(m, t + 2)) {
                return Error{ErrorCode::FormatCorrupt, "LZO M3 eşleşme geçersiz."};
            }
        } else if (t >= 16) {
            const std::uint8_t* m = op;
            m -= (t & 8) << 11;
            t &= 7;
            if (t == 0) {
                while (needIp(1) && *ip == 0) {
                    t += 255;
                    ++ip;
                }
                if (!needIp(1)) {
                    return Error{ErrorCode::FormatCorrupt, "LZO M4 uzunluk taşması."};
                }
                t += 7 + *ip++;
            }
            if (!needIp(2)) {
                return Error{ErrorCode::FormatCorrupt, "LZO M4 ofseti eksik."};
            }
            m -= (ip[0] >> 2) + (static_cast<std::size_t>(ip[1]) << 6);
            ip += 2;
            if (m == op) {
                // EOF marker.
                if (op != opEnd) {
                    return Error{ErrorCode::FormatCorrupt,
                                 "LZO çıktı beklenen boyuta ulaşmadı."};
                }
                return out;
            }
            m -= 0x4000;
            if (!copyMatch(m, t + 2)) {
                return Error{ErrorCode::FormatCorrupt, "LZO M4 eşleşme geçersiz."};
            }
        } else {
            if (!needIp(1)) {
                return Error{ErrorCode::FormatCorrupt, "LZO M1 ofseti eksik."};
            }
            const std::uint8_t* m = op - 1;
            m -= t >> 2;
            m -= static_cast<std::size_t>(*ip++) << 2;
            if (!copyMatch(m, 2)) {
                return Error{ErrorCode::FormatCorrupt, "LZO M1 eşleşme geçersiz."};
            }
        }

    match_done:
        t = ip[-2] & 3;
        if (t == 0) continue;
        if (!copyLiterals(t)) {
            return Error{ErrorCode::FormatCorrupt, "LZO eşleşme sonrası literal başarısız."};
        }
        if (!needIp(1)) {
            return Error{ErrorCode::FormatCorrupt, "LZO girdi bitti."};
        }
        t = *ip++;
        goto match;
    }

    if (op == opEnd) return out;
    return Error{ErrorCode::FormatCorrupt, "LZO beklenen boyuta ulaşamadı."};
}

Result<std::vector<std::uint8_t>> lzo1xCompress(
    const std::uint8_t* src, std::size_t srcLen) {
    if (src == nullptr || srcLen == 0) {
        return Error{ErrorCode::InvalidArgument, "LZO sıkıştırma girdisi boş."};
    }
    if (srcLen > kMaxOutput) {
        return Error{ErrorCode::InvalidArgument, "LZO sıkıştırma girdisi çok büyük."};
    }
    std::vector<std::uint8_t> out;
    out.reserve(srcLen + 16);
    if (srcLen <= 238) {
        out.push_back(static_cast<std::uint8_t>(17 + srcLen));
        out.insert(out.end(), src, src + srcLen);
    } else {
        const std::size_t extra = srcLen - 18;
        std::size_t zeros = extra / 255;
        std::size_t rem = extra % 255;
        if (rem == 0) {
            --zeros;
            rem = 255;
        }
        out.push_back(0);
        out.insert(out.end(), zeros, 0);
        out.push_back(static_cast<std::uint8_t>(rem));
        out.insert(out.end(), src, src + srcLen);
    }
    out.push_back(0x11);
    out.push_back(0x00);
    out.push_back(0x00);
    return out;
}


} // namespace fkgames::eter
