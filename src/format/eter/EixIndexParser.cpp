#include "format/eter/EixIndexParser.h"

#include "format/eter/McozObject.h"
#include "util/FileIo.h"

#include <cstring>
#include <unordered_set>

namespace fkgames::eter {

namespace {

constexpr std::uint32_t kEntrySize = 192;
constexpr std::uint32_t kNameBytes = 160;
constexpr std::uint32_t kMaxEntries = 100000;

std::uint32_t readU32(const std::uint8_t* p) {
    std::uint32_t v = 0;
    std::memcpy(&v, p, 4);
    return v;
}

Result<std::string> readName(const std::uint8_t* entry) {
    const std::uint8_t* begin = entry + 4;
    std::size_t len = 0;
    while (len < kNameBytes && begin[len] != 0) ++len;
    if (len == 0) {
        return Error{ErrorCode::FormatCorrupt, "Boş dosya adı."};
    }
    if (len == kNameBytes) {
        return Error{ErrorCode::FormatCorrupt, "Dosya adı null ile bitmiyor."};
    }
    std::string name(reinterpret_cast<const char*>(begin), len);
    if (name.find("..") != std::string::npos ||
        name.find(':') != std::string::npos ||
        (!name.empty() && (name[0] == '/' || name[0] == '\\'))) {
        return Error{ErrorCode::InvalidArgument,
                     "Güvensiz dosya adı: " + name};
    }
    return name;
}

} // namespace

Result<EixIndex> EixIndexParser::parse(const fs::path& eixPath,
                                       const CancelToken* cancel) const {
    if (cancel && cancel->isCancelled()) {
        return Error{ErrorCode::Cancelled, "EIX okuma iptal edildi."};
    }
    if (eixPath.empty() || !fs::exists(eixPath)) {
        return Error{ErrorCode::IoError, "EIX bulunamadı: " + eixPath.string()};
    }
    auto file = FileIo::readAll(eixPath);
    if (!file) return file.error();
    const auto& buf = file.value();

    auto plain = decodeMcoz(buf.data(), buf.size(), keys_.indexKey);
    if (!plain) {
        Error e = plain.error();
        e.message = eixPath.filename().string() + ": " + e.message;
        return e;
    }
    return parseDecoded(plain.value(), eixPath.filename().string(), cancel);
}

Result<EixIndex> EixIndexParser::parseDecoded(
    const std::vector<std::uint8_t>& data, const std::string& label,
    const CancelToken* cancel) const {
    if (data.size() < 12 ||
        !(data[0] == 'E' && data[1] == 'P' && data[2] == 'K' && data[3] == 'D')) {
        return Error{ErrorCode::FormatCorrupt, label + ": EPKD imzası yok."};
    }
    const std::uint32_t version = readU32(data.data() + 4);
    const std::uint32_t count = readU32(data.data() + 8);
    if (version != 2) {
        return Error{ErrorCode::FormatUnsupported,
                     label + ": desteklenmeyen EIX sürümü " +
                         std::to_string(version) + "."};
    }
    if (count == 0 || count > kMaxEntries) {
        return Error{ErrorCode::FormatCorrupt, label + ": geçersiz kayıt sayısı."};
    }
    const std::uint64_t need =
        12ull + static_cast<std::uint64_t>(count) * kEntrySize;
    if (need != data.size()) {
        return Error{ErrorCode::FormatCorrupt,
                     label + ": indeks boyutu kayıt sayısıyla uyuşmuyor."};
    }

    EixIndex index;
    index.version = version;
    index.records.reserve(count);
    std::unordered_set<std::uint32_t> ids;
    ids.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        if (cancel && (i % 32u) == 0 && cancel->isCancelled()) {
            return Error{ErrorCode::Cancelled, "EIX kayıt okuma iptal edildi."};
        }
        const std::uint8_t* rec = data.data() + 12 + i * kEntrySize;
        const std::uint32_t id = readU32(rec);
        if (!ids.insert(id).second) {
            return Error{ErrorCode::FormatCorrupt,
                         label + ": yinelenen kayıt ID " + std::to_string(id) + "."};
        }
        auto name = readName(rec);
        if (!name) {
            Error e = name.error();
            e.message = label + " kayıt " + std::to_string(id) + ": " + e.message;
            return e;
        }
        EixRecord r;
        r.id = id;
        r.name = std::move(name.value());
        r.alignedSize = readU32(rec + 0xAC);
        r.encryptedSize = readU32(rec + 0xB0);
        r.unknownB4 = readU32(rec + 0xB4);
        r.epkOffset = readU32(rec + 0xB8);
        r.type = rec[0xBC];
        index.records.push_back(std::move(r));
    }
    return index;
}

} // namespace fkgames::eter
