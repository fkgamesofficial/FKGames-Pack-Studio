#include "format/fkgames/FkGamesReader.h"
#include "format/fkgames/FkGamesWriter.h"

#include "format/fkgames/FkGamesHeader.h"
#include "util/FileIo.h"
#include "util/Hash.h"
#include "util/Logger.h"

#include <cstdio>
#include <cstring>
#include <fstream>

namespace fkgames {

namespace {

std::uint16_t ru16(const std::uint8_t* p) {
    return static_cast<std::uint16_t>(p[0] | (p[1] << 8));
}
std::uint32_t ru32(const std::uint8_t* p) {
    return static_cast<std::uint32_t>(p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24));
}
std::uint64_t ru64(const std::uint8_t* p) {
    std::uint64_t v = 0;
    for (int i = 0; i < 8; ++i) v |= static_cast<std::uint64_t>(p[i]) << (8 * i);
    return v;
}

struct Entry {
    std::string name;
    std::uint64_t size{0};
    std::uint64_t offset{0};
    std::uint8_t sha[32]{};
};

Result<std::vector<Entry>> parse(const std::vector<std::uint8_t>& buf) {
    if (buf.size() < 56) return Error{ErrorCode::FormatCorrupt, ".fkgames çok kısa."};
    if (std::memcmp(buf.data(), fmt::kFkGamesMagic, 8) != 0) {
        return Error{ErrorCode::FormatCorrupt, ".fkgames imzası yok."};
    }
    const auto major = ru16(buf.data() + 8);
    if (major != fmt::kFkGamesVersionMajor) {
        return Error{ErrorCode::FormatUnsupported, "Desteklenmeyen .fkgames sürümü."};
    }
    const auto compression = buf[12];
    const auto encryption = buf[13];
    if (compression != 0) {
        return Error{ErrorCode::FormatUnsupported, ".fkgames sıkıştırma bu sürümde yok."};
    }
    if (encryption != 0) {
        return Error{ErrorCode::FormatUnsupported, ".fkgames şifreleme bu sürümde yok."};
    }
    const auto count = ru32(buf.data() + 16);
    const auto indexSize = ru32(buf.data() + 20);
    if (count > 100000) return Error{ErrorCode::FormatCorrupt, "Kayıt sayısı aşırı."};
    if (56ull + indexSize > buf.size()) {
        return Error{ErrorCode::FormatCorrupt, "İndeks taşmış."};
    }
    std::vector<Entry> entries;
    entries.reserve(count);
    std::size_t p = 56;
    const std::size_t indexEnd = 56 + indexSize;
    for (std::uint32_t i = 0; i < count; ++i) {
        if (p + 2 > indexEnd) return Error{ErrorCode::FormatCorrupt, "İndeks bozuk."};
        const auto nameLen = ru16(buf.data() + p);
        p += 2;
        if (nameLen == 0 || nameLen > 240 || p + nameLen + 8 + 8 + 32 > indexEnd) {
            return Error{ErrorCode::FormatCorrupt, "Kayıt bozuk."};
        }
        Entry e;
        e.name.assign(reinterpret_cast<const char*>(buf.data() + p), nameLen);
        p += nameLen;
        e.size = ru64(buf.data() + p);
        p += 8;
        e.offset = ru64(buf.data() + p);
        p += 8;
        std::memcpy(e.sha, buf.data() + p, 32);
        p += 32;
        if (e.name.find("..") != std::string::npos || e.name.find('/') != std::string::npos ||
            e.name.find('\\') != std::string::npos) {
            return Error{ErrorCode::InvalidArgument, "Güvensiz kayıt adı."};
        }
        if (e.offset + e.size > buf.size()) {
            return Error{ErrorCode::FormatCorrupt, "Veri ofseti taşmış."};
        }
        entries.push_back(std::move(e));
    }
    return entries;
}

} // namespace

PackFormatCapabilities FkGamesFormat::capabilities() const {
    PackFormatCapabilities c;
    c.canListEntries = true;
    c.canExtract = true;
    c.canCreate = true;
    c.notes = ".fkgames v1: indeks + SHA-256. Sıkıştırma ve AES yok. İstemci okumaz.";
    return c;
}

bool FkGamesFormat::canHandle(const fs::path& path) const {
    const auto ext = path.extension().string();
    return ext == ".fkgames" || ext == ".FKGAMES";
}

FormatProbeResult FkGamesFormat::probe(
    const fs::path& path, const std::vector<std::uint8_t>& headerWindow) const {
    FormatProbeResult r;
    if (headerWindow.size() >= 8 &&
        std::memcmp(headerWindow.data(), fmt::kFkGamesMagic, 8) == 0) {
        r.status = FormatProbeStatus::Verified;
        r.confidence0to100 = 95;
        r.reason = "FKGAMES imzası.";
        return r;
    }
    if (canHandle(path)) {
        r.status = FormatProbeStatus::Unverified;
        r.confidence0to100 = 5;
        r.reason = "Yalnızca uzantı.";
        return r;
    }
    r.status = FormatProbeStatus::NotApplicable;
    r.reason = "FKGames değil.";
    return r;
}

Result<std::vector<PackEntryInfo>> FkGamesFormat::listEntries(const fs::path& path) const {
    auto buf = FileIo::readAll(path);
    if (!buf) return buf.error();
    auto entries = parse(buf.value());
    if (!entries) return entries.error();
    std::vector<PackEntryInfo> out;
    for (const auto& e : entries.value()) {
        PackEntryInfo info;
        info.virtualPath = e.name;
        info.rawSize = e.size;
        info.storedSize = e.size;
        out.push_back(std::move(info));
    }
    return out;
}

Result<bool> FkGamesFormat::extractAll(const fs::path& path, const fs::path& outputDir) const {
    auto buf = FileIo::readAll(path);
    if (!buf) return buf.error();
    auto entries = parse(buf.value());
    if (!entries) return entries.error();
    std::error_code ec;
    fs::create_directories(outputDir, ec);
    if (ec) return Error{ErrorCode::IoError, "Çıktı klasörü yok."};
    for (const auto& e : entries.value()) {
        const auto* data = buf.value().data() + e.offset;
        const auto got = Hash::sha256Hex(data, static_cast<std::size_t>(e.size));
        std::string expect;
        for (int i = 0; i < 32; ++i) {
            char hex[3];
            std::snprintf(hex, sizeof(hex), "%02x", e.sha[i]);
            expect += hex;
        }
        if (got != expect) {
            return Error{ErrorCode::CryptoError, "SHA-256 uyuşmuyor: " + e.name};
        }
        const fs::path dest = outputDir / e.name;
        std::ofstream out(dest, std::ios::binary | std::ios::trunc);
        if (!out) return Error{ErrorCode::IoError, "Yazılamadı: " + e.name};
        out.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(e.size));
    }
    Logger::info(".fkgames çıkarıldı: " + std::to_string(entries.value().size()));
    return true;
}

Result<bool> FkGamesFormat::createFromDirectory(const fs::path& sourceDir,
                                                const fs::path& outputPath,
                                                const PackWriteOptions& options) const {
    return FkGamesWriter{}.write(sourceDir, outputPath, options);
}

Result<bool> FkGamesReader::open(const fs::path& path) {
    auto buf = FileIo::readAll(path);
    if (!buf) return buf.error();
    auto entries = parse(buf.value());
    if (!entries) return entries.error();
    return true;
}

} // namespace fkgames
