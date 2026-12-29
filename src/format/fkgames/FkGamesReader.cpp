#include "security/license/LicenseGate.h"
#include "format/fkgames/FkGamesReader.h"
#include "format/fkgames/FkGamesWriter.h"

#include "format/fkgames/FkGamesHeader.h"
#include "util/FileIo.h"
#include "util/Hash.h"
#include "util/Logger.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#ifndef _WIN32
#include <fcntl.h>
#include <unistd.h>
#endif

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
        if (e.name.empty() || e.name.find("..") != std::string::npos ||
            e.name.find('/') != std::string::npos || e.name.find('\\') != std::string::npos ||
            e.name.find(':') != std::string::npos || e.name[0] == '/' || e.name[0] == '\\') {
            return Error{ErrorCode::InvalidArgument, "Güvensiz kayıt adı."};
        }
        if (e.size > buf.size() || e.offset > static_cast<std::uint64_t>(buf.size()) - e.size) {
            return Error{ErrorCode::FormatCorrupt, "Veri ofseti taşmış."};
        }
        for (const auto& prev : entries) {
            const auto a1 = e.offset;
            const auto a2 = e.offset + e.size;
            const auto b1 = prev.offset;
            const auto b2 = prev.offset + prev.size;
            if (a1 < b2 && b1 < a2 && e.size > 0 && prev.size > 0) {
                return Error{ErrorCode::FormatCorrupt, "Çakışan veri aralığı."};
            }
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

namespace {
constexpr std::uint64_t kMaxFkGamesBytes = 2ull * 1024ull * 1024ull * 1024ull;
Result<std::vector<std::uint8_t>> readLimited(const fs::path& path) {
    std::error_code ec;
    const auto sz = fs::file_size(path, ec);
    if (ec) return Error{ErrorCode::IoError, "Boyut alınamadı: " + path.string()};
    if (sz > kMaxFkGamesBytes) {
        return Error{ErrorCode::FormatCorrupt, "Dosya 2 GiB sınırını aşıyor."};
    }
    return FileIo::readAll(path);
}
}

Result<std::vector<PackEntryInfo>> FkGamesFormat::listEntries(const fs::path& path) const {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};

    auto buf = readLimited(path);
    if (!buf) return buf.error();
    auto entries = parse(buf.value());
    if (!entries) return entries.error();
    std::vector<PackEntryInfo> out;
    for (const auto& e : entries.value()) {
        PackEntryInfo info;
        info.virtualPath = e.name;
        info.rawSize = e.size;
        info.storedSize = e.size;
        std::string hex;
        for (int b = 0; b < 32; ++b) {
            char h[3];
            std::snprintf(h, sizeof(h), "%02x", e.sha[b]);
            hex += h;
        }
        info.contentHashHex = hex;
        out.push_back(std::move(info));
    }
    return out;
}

namespace {
Result<bool> writeEntries(const std::vector<std::uint8_t>& buf,
                          const std::vector<Entry>& entries,
                          const fs::path& outputDir,
                          const std::vector<std::size_t>* only) {
    std::error_code ec;
    fs::create_directories(outputDir, ec);
    if (ec) return Error{ErrorCode::IoError, "Çıktı klasörü yok."};
    std::size_t written = 0;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        if (only != nullptr) {
            bool want = false;
            for (auto idx : *only) if (idx == i) want = true;
            if (!want) continue;
        }
        const auto& e = entries[i];
        if (e.size > buf.size() || e.offset > static_cast<std::uint64_t>(buf.size()) - e.size) {
            return Error{ErrorCode::FormatCorrupt, "Veri ofseti taşmış."};
        }
        const auto* data = buf.data() + e.offset;
        const auto got = Hash::sha256Hex(data, static_cast<std::size_t>(e.size));
        std::string expect;
        for (int b = 0; b < 32; ++b) {
            char hex[3];
            std::snprintf(hex, sizeof(hex), "%02x", e.sha[b]);
            expect += hex;
        }
        if (got != expect) {
            return Error{ErrorCode::CryptoError, "SHA-256 uyuşmuyor: " + e.name};
        }
        if (e.name.empty() || e.name.size() > 240 ||
            e.name.find("..") != std::string::npos ||
            e.name.find(':') != std::string::npos ||
            e.name.find('/') != std::string::npos ||
            e.name.find('\\') != std::string::npos ||
            e.name[0] == '/' || e.name[0] == '\\') {
            return Error{ErrorCode::InvalidArgument, "Güvensiz çıktı yolu: " + e.name};
        }
        const fs::path root = outputDir.lexically_normal();
        const fs::path dest = (root / e.name).lexically_normal();
        auto destStr = dest.generic_string();
        auto rootStr = root.generic_string();
        if (!rootStr.empty() && rootStr.back() != '/') rootStr.push_back('/');
        if (destStr.rfind(rootStr, 0) != 0) {
            return Error{ErrorCode::InvalidArgument, "Güvensiz çıktı yolu: " + e.name};
        }
        std::error_code sec;
        // Walk every component from the output root up to the file and reject any symlink.
        fs::path walk = root;
        for (const auto& part : dest.lexically_relative(root)) {
            walk /= part;
            if (fs::is_symlink(walk, sec)) {
                return Error{ErrorCode::InvalidArgument, "Sembolik bağlantı reddedildi: " + e.name};
            }
        }
        // Also reject if the output directory itself or any of its parents is a symlink.
        for (fs::path up = root; !up.empty() && up != up.root_path(); up = up.parent_path()) {
            if (fs::is_symlink(up, sec)) {
                return Error{ErrorCode::InvalidArgument, "Sembolik bağlantı reddedildi: " + e.name};
            }
        }
#ifdef _WIN32
        std::ofstream out(dest, std::ios::binary | std::ios::trunc);
        if (!out) return Error{ErrorCode::IoError, "Yazılamadı: " + e.name};
        out.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(e.size));
#else
        // Open the output directory itself with O_DIRECTORY|O_NOFOLLOW, then create the
        // file through that directory fd with openat + O_NOFOLLOW. This closes the
        // TOCTOU window for both the directory and the final component.
        int dirfd = ::open(root.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
        if (dirfd < 0) {
            return Error{ErrorCode::InvalidArgument, "Çıktı klasörü güvenli açılamadı: " + e.name};
        }
        int fd = ::openat(dirfd, e.name.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0644);
        ::close(dirfd);
        if (fd < 0) return Error{ErrorCode::InvalidArgument, "Güvenli yazma reddedildi: " + e.name};
        const auto* p = reinterpret_cast<const char*>(data);
        std::size_t left = static_cast<std::size_t>(e.size);
        while (left > 0) {
            const auto n = ::write(fd, p, left);
            if (n < 0) { ::close(fd); return Error{ErrorCode::IoError, "Yazılamadı: " + e.name}; }
            p += n; left -= static_cast<std::size_t>(n);
        }
        ::close(fd);
#endif
        ++written;
    }
    if (only != nullptr && written != only->size()) {
        return Error{ErrorCode::InvalidArgument, "Seçilen kayıt bulunamadı."};
    }
    Logger::info(".fkgames çıkarıldı: " + std::to_string(written));
    return true;
}
} // namespace

Result<std::vector<std::uint8_t>> FkGamesFormat::readEntry(const fs::path& path,
                                                             const std::string& name) const {
    auto buf = readLimited(path);
    if (!buf) return buf.error();
    auto entries = parse(buf.value());
    if (!entries) return entries.error();
    for (const auto& e : entries.value()) {
        if (e.name != name) continue;
        if (e.offset + e.size > buf.value().size()) {
            return Error{ErrorCode::FormatCorrupt, "Veri ofseti taşmış."};
        }
        const auto* data = buf.value().data() + e.offset;
        const auto got = Hash::sha256Hex(data, static_cast<std::size_t>(e.size));
        std::string expect;
        for (int b = 0; b < 32; ++b) {
            char hex[3];
            std::snprintf(hex, sizeof(hex), "%02x", e.sha[b]);
            expect += hex;
        }
        if (got != expect) return Error{ErrorCode::CryptoError, "SHA-256 uyuşmuyor: " + e.name};
        return std::vector<std::uint8_t>(data, data + e.size);
    }
    return Error{ErrorCode::InvalidArgument, "Kayıt yok: " + name};
}

Result<bool> FkGamesFormat::extractAll(const fs::path& path, const fs::path& outputDir) const {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};

    auto buf = readLimited(path);
    if (!buf) return buf.error();
    auto entries = parse(buf.value());
    if (!entries) return entries.error();
    return writeEntries(buf.value(), entries.value(), outputDir, nullptr);
}

Result<bool> FkGamesFormat::extractIndices(const fs::path& path, const fs::path& outputDir,
                                           const std::vector<std::size_t>& indices) const {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};

    if (indices.empty()) return Error{ErrorCode::InvalidArgument, "Seçim boş."};
    auto buf = readLimited(path);
    if (!buf) return buf.error();
    auto entries = parse(buf.value());
    if (!entries) return entries.error();
    return writeEntries(buf.value(), entries.value(), outputDir, &indices);
}

Result<bool> FkGamesFormat::createFromDirectory(const fs::path& sourceDir,
                                                const fs::path& outputPath,
                                                const PackWriteOptions& options) const {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};

    return FkGamesWriter{}.write(sourceDir, outputPath, options);
}

Result<bool> FkGamesReader::open(const fs::path& path) {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};
    auto buf = readLimited(path);
    if (!buf) return buf.error();
    auto entries = parse(buf.value());
    if (!entries) return entries.error();
    return true;
}

} // namespace fkgames
