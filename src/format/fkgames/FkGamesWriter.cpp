#include "format/fkgames/FkGamesWriter.h"
#include "security/license/LicenseGate.h"
#include <QString>

#include "format/fkgames/FkGamesHeader.h"
#include "util/FileIo.h"
#include "util/Hash.h"
#include "util/Logger.h"

#include <cstring>
#include <fstream>
#ifdef _WIN32
#include <windows.h>
#endif
#include <random>
#include <chrono>
#include <set>

namespace fkgames {

namespace {

void appendU16(std::vector<std::uint8_t>& o, std::uint16_t v) {
    o.push_back(static_cast<std::uint8_t>(v & 0xFF));
    o.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
}
void appendU32(std::vector<std::uint8_t>& o, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) o.push_back(static_cast<std::uint8_t>((v >> (8 * i)) & 0xFF));
}
void appendU64(std::vector<std::uint8_t>& o, std::uint64_t v) {
    for (int i = 0; i < 8; ++i) o.push_back(static_cast<std::uint8_t>((v >> (8 * i)) & 0xFF));
}

std::string fileNameUtf8(const fs::path& p) {
#ifdef _WIN32
    const auto u8 = p.filename().u8string();
    return std::string(u8.begin(), u8.end());
#else
    return p.filename().string();
#endif
}

Result<bool> checkName(const std::string& name) {
    if (name.empty() || name.size() > 240) {
        return Error{ErrorCode::InvalidArgument, "Geçersiz .fkgames dosya adı."};
    }
    if (name.find('\0') != std::string::npos || name.find("..") != std::string::npos ||
        name.find('/') != std::string::npos || name.find('\\') != std::string::npos ||
        name[0] == ':') {
        return Error{ErrorCode::InvalidArgument, "Güvensiz .fkgames dosya adı."};
    }
    return true;
}

} // namespace

Result<bool> FkGamesWriter::writeFiles(const std::vector<FkFile>& files,
                                       const fs::path& outputPath) {
    QString licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr.toStdString()};

    if (files.empty()) return Error{ErrorCode::InvalidArgument, "Paket boş."};
    std::set<std::string> seen;
    for (const auto& f : files) {
        if (auto ok = checkName(f.name); !ok) return ok.error();
        if (!seen.insert(f.name).second) {
            return Error{ErrorCode::InvalidArgument, "Yinelenen ad: " + f.name};
        }
    }

    std::vector<std::uint8_t> index;
    std::vector<std::uint8_t> payload;
    std::vector<std::uint8_t> allForHash;
    const std::uint32_t count = static_cast<std::uint32_t>(files.size());
    // header is 56 bytes; index follows; payload after index
    // first pass: build payload and remember sizes; offsets filled after index size known
    struct Meta { std::string name; std::uint64_t size; std::string sha; };
    std::vector<Meta> metas;
    metas.reserve(files.size());
    for (const auto& f : files) {
        Meta m;
        m.name = f.name;
        m.size = f.data.size();
        m.sha = Hash::sha256Hex(f.data);
        metas.push_back(std::move(m));
        payload.insert(payload.end(), f.data.begin(), f.data.end());
        allForHash.insert(allForHash.end(), f.data.begin(), f.data.end());
    }
    const std::string payloadSha = Hash::sha256Hex(allForHash);

    // index size
    std::size_t indexSize = 0;
    for (const auto& m : metas) indexSize += 2 + m.name.size() + 8 + 8 + 32;
    const std::uint64_t dataStart = 56 + indexSize;

    std::uint64_t cursor = dataStart;
    for (const auto& m : metas) {
        appendU16(index, static_cast<std::uint16_t>(m.name.size()));
        index.insert(index.end(), m.name.begin(), m.name.end());
        appendU64(index, m.size);
        appendU64(index, cursor);
        // store raw 32 hash bytes from hex
        for (std::size_t i = 0; i < 32; ++i) {
            const auto byte = static_cast<std::uint8_t>(
                std::stoi(m.sha.substr(i * 2, 2), nullptr, 16));
            index.push_back(byte);
        }
        cursor += m.size;
    }

    std::vector<std::uint8_t> out;
    out.insert(out.end(), fmt::kFkGamesMagic, fmt::kFkGamesMagic + 8);
    appendU16(out, fmt::kFkGamesVersionMajor);
    appendU16(out, fmt::kFkGamesVersionMinor);
    out.push_back(static_cast<std::uint8_t>(fmt::FkCompression::None));
    out.push_back(static_cast<std::uint8_t>(fmt::FkEncryption::None));
    appendU16(out, 0);
    appendU32(out, count);
    appendU32(out, static_cast<std::uint32_t>(index.size()));
    for (std::size_t i = 0; i < 32; ++i) {
        out.push_back(static_cast<std::uint8_t>(
            std::stoi(payloadSha.substr(i * 2, 2), nullptr, 16)));
    }
    if (out.size() != 56) {
        return Error{ErrorCode::Internal, ".fkgames başlık boyutu hatalı."};
    }
    out.insert(out.end(), index.begin(), index.end());
    out.insert(out.end(), payload.begin(), payload.end());

    const auto seed = static_cast<std::uint32_t>(
        std::chrono::steady_clock::now().time_since_epoch().count());
    std::mt19937 rng(seed);
    const fs::path tmp = outputPath.string() + "." + std::to_string(rng()) + ".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return Error{ErrorCode::IoError, ".fkgames yazılamadı."};
        f.write(reinterpret_cast<const char*>(out.data()),
                static_cast<std::streamsize>(out.size()));
        if (!f) {
            std::error_code clean;
            fs::remove(tmp, clean);
            return Error{ErrorCode::IoError, ".fkgames yazma kesildi."};
        }
    }
    std::error_code ec;
#ifdef _WIN32
    if (!MoveFileExW(tmp.c_str(), outputPath.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        std::error_code clean;
        fs::remove(tmp, clean);
        return Error{ErrorCode::IoError, "Çıktı değiştirilemedi."};
    }
#else
    fs::rename(tmp, outputPath, ec);
    if (ec) {
        std::error_code clean;
        fs::remove(tmp, clean);
        return Error{ErrorCode::IoError, "Çıktı taşınamadı: " + ec.message()};
    }
#endif
    Logger::info(".fkgames yazıldı: " + std::to_string(count) + " dosya");
    return true;
}

Result<bool> FkGamesWriter::write(const fs::path& sourceDir, const fs::path& outputPath,
                                  const PackWriteOptions&) {
    QString licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr.toStdString()};

    if (!fs::is_directory(sourceDir)) {
        return Error{ErrorCode::InvalidArgument, "Kaynak klasör değil."};
    }
    std::vector<FkFile> files;
    for (const auto& e : fs::directory_iterator(sourceDir)) {
        if (!e.is_regular_file()) continue;
        const auto name = fileNameUtf8(e.path());
        if (name.size() >= 4) {
            const auto ext = name.substr(name.size() - 4);
            if (ext == ".eix" || ext == ".epk" || ext == ".EIX" || ext == ".EPK") {
                if (e.path().parent_path() == outputPath.parent_path()) continue;
            }
        }
        if (name.size() >= 8 && name.substr(name.size() - 8) == ".fkgames") continue;
        auto data = FileIo::readAll(e.path());
        if (!data) return data.error();
        files.push_back(FkFile{name, std::move(data.value())});
    }
    return writeFiles(files, outputPath);
}

} // namespace fkgames
