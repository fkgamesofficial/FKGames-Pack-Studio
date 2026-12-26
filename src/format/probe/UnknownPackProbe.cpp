#include "format/probe/UnknownPackProbe.h"
#include <cstring>

namespace fkgames::probe {

static std::uint32_t u32(const std::uint8_t* p) {
    std::uint32_t v;
    std::memcpy(&v, p, 4);
    return v;
}

ProbeResult probeUnknown(const std::uint8_t* data, std::size_t size) {
    ProbeResult r;
    r.size = size;
    if (!data || size < 16) {
        r.format = "unknown";
        r.status = "too-small";
        r.reason = "Dosya 16 bayttan kısa.";
        return r;
    }
    if (std::memcmp(data, "MCOZ", 4) == 0 && size >= 20) {
        bool szp = false;
        if (size > 3368 && std::memcmp(data + 3364, "SZP3", 4) == 0) szp = true;
        if (size >= 8 && std::memcmp(data + size - 8, "SZP3TAIL", 8) == 0) szp = true;
        r.format = szp ? "MCOZ+SZP3" : "MCOZ";
        r.status = "recognized-not-extractable";
        r.reason = "MCOZ başlığı doğrulandı. Bilinen Type 2 anahtarı bu gövdeyi açmıyor. Çıkarma için bu dosyayı üreten istemcinin anahtarı gerekli.";
        return r;
    }
    if (size >= 4 && data[0]=='P' && data[1]=='A' && data[2]=='K' && data[3]==0 && size >= 24) {
        const auto a = u32(data + 8);
        const auto b = u32(data + 16);
        r.format = "PAK";
        r.status = "recognized-not-extractable";
        r.reason = (static_cast<std::uint64_t>(a) + b == size)
            ? "PAK başlığı ve boyut bölünmesi doğrulandı. İndeks bölgesi şifreli. Anahtar yok."
            : "PAK başlığı var. İndeks yapısı doğrulanmadı.";
        return r;
    }
    if (std::memcmp(data, "MDX1", 4) == 0 && size >= 8 && std::memcmp(data + 4, "MCOZ", 4) == 0) {
        r.format = "MDX1+MCOZ";
        r.status = "recognized-not-extractable";
        r.reason = "MDX1 ve MCOZ başlığı var. MDP ile eşleşme ve anahtar doğrulanmadı.";
        return r;
    }
    r.format = "unknown";
    r.status = "unrecognized";
    r.reason = "Bilinen imza yok.";
    return r;
}

} // namespace fkgames::probe
