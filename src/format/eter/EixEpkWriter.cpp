#include "security/license/LicenseGate.h"
#include "format/eter/EixEpkWriter.h"

#include "format/eter/EixEpkReader.h"
#include "format/eter/EterKeys.h"
#include "format/eter/McozObject.h"
#include "util/FileIo.h"
#include "util/Logger.h"

#include <algorithm>
#include <cstring>
#include <set>
#include <sstream>
#include <iomanip>

namespace fkgames {

namespace {

constexpr std::uint32_t kEntrySize = 192;
constexpr std::uint32_t kNameBytes = 160;
constexpr std::uint32_t kAlign = 256;

bool samePath(const fs::path& a, const fs::path& b) {
    std::error_code ec;
    if (fs::exists(a) && fs::exists(b)) {
        return fs::equivalent(a, b, ec);
    }
    return a.lexically_normal() == b.lexically_normal();
}

Result<bool> checkName(const std::string& name) {
    if (name.empty() || name.size() >= kNameBytes) {
        return Error{ErrorCode::InvalidArgument, "Dosya adı boş veya 159 baytı aşıyor."};
    }
    if (name.find('\0') != std::string::npos || name.find("..") != std::string::npos ||
        name.find(':') != std::string::npos || name[0] == '/' || name[0] == '\\') {
        return Error{ErrorCode::InvalidArgument, "Güvensiz dosya adı."};
    }
    return true;
}

void putU32(std::uint8_t* p, std::uint32_t v) { std::memcpy(p, &v, 4); }

std::uint32_t alignUp(std::uint32_t v) {
    return (v + (kAlign - 1)) & ~(kAlign - 1);
}

Result<std::vector<std::uint8_t>> buildEpk(
    const std::vector<EterPackFile>& files,
    std::vector<std::uint32_t>& offsets,
    std::vector<std::uint32_t>& aligned,
    std::vector<std::uint32_t>& encrypted,
    CancelToken* cancel) {
    const auto key = eter::verifiedType2Keys().dataKey;
    std::vector<std::uint8_t> epk;
    offsets.assign(files.size(), 0);
    aligned.assign(files.size(), 0);
    encrypted.assign(files.size(), 0);
    for (std::size_t i = 0; i < files.size(); ++i) {
        if (cancel && cancel->isCancelled()) {
            return Error{ErrorCode::Cancelled, "EPK yazımı iptal edildi."};
        }
        if (files[i].data.empty()) {
            return Error{ErrorCode::InvalidArgument,
                         "Boş dosya Type 2 MCOZ ile yazılamaz: " + files[i].name};
        }
        if (files[i].data.size() > 512u * 1024u * 1024u) {
            return Error{ErrorCode::InvalidArgument,
                         "Dosya 512 MiB uygulama tavanını aşıyor: " + files[i].name +
                         " Type 2 alanları uint32; 4 GiB üstü yazılamaz."};
        }
        auto block = eter::encodeMcoz(files[i].data.data(), files[i].data.size(), key);
        if (!block) {
            return Error{block.error().code,
                         block.error().message + " Dosya: " + files[i].name};
        }
        const auto offset = static_cast<std::uint32_t>(epk.size());
        if (offset % kAlign != 0) {
            return Error{ErrorCode::Internal, "EPK offset 256 hizalı değil."};
        }
        epk.insert(epk.end(), block.value().begin(), block.value().end());
        const auto span = alignUp(static_cast<std::uint32_t>(block.value().size()));
        epk.resize(offset + span, 0);
        offsets[i] = offset;
        aligned[i] = span;
        encrypted[i] = static_cast<std::uint32_t>(block.value().size() - 16);
    }
    return epk;
}

Result<std::vector<std::uint8_t>> buildEix(
    const std::vector<EterPackFile>& files,
    const std::vector<std::uint32_t>& offsets,
    const std::vector<std::uint32_t>& aligned,
    const std::vector<std::uint32_t>& encrypted) {
    std::vector<std::uint8_t> index(12 + files.size() * kEntrySize, 0);
    index[0] = 'E';
    index[1] = 'P';
    index[2] = 'K';
    index[3] = 'D';
    putU32(index.data() + 4, 2);
    putU32(index.data() + 8, static_cast<std::uint32_t>(files.size()));
    for (std::size_t i = 0; i < files.size(); ++i) {
        auto* rec = index.data() + 12 + i * kEntrySize;
        putU32(rec, files[i].id);
        std::memcpy(rec + 4, files[i].name.data(), files[i].name.size());
        putU32(rec + 0xAC, aligned[i]);
        putU32(rec + 0xB0, encrypted[i]);
        putU32(rec + 0xB4, 0);
        putU32(rec + 0xB8, offsets[i]);
        rec[0xBC] = 2;
    }
    return eter::encodeMcoz(index.data(), index.size(), eter::verifiedType2Keys().indexKey);
}

Result<bool> publishPair(const fs::path& eixOut, const fs::path& epkOut,
                         const std::vector<std::uint8_t>& eix,
                         const std::vector<std::uint8_t>& epk) {
    const auto eixTmp = eixOut.string() + ".tmp";
    const auto epkTmp = epkOut.string() + ".tmp";
    const auto eixBak = eixOut.string() + ".bak";
    const auto epkBak = epkOut.string() + ".bak";
    auto cleanupTmp = [&]() {
        std::error_code ec;
        fs::remove(eixTmp, ec);
        fs::remove(epkTmp, ec);
    };
    if (auto w = FileIo::writeAll(eixTmp, eix); !w) return w.error();
    if (auto w = FileIo::writeAll(epkTmp, epk); !w) {
        cleanupTmp();
        return w.error();
    }
    EixEpkReader reader;
    auto opened = reader.open(eixTmp, epkTmp);
    if (!opened) {
        cleanupTmp();
        return opened.error();
    }
    std::error_code ec;
    const bool hadEix = fs::exists(eixOut);
    const bool hadEpk = fs::exists(epkOut);
    if (hadEix) fs::rename(eixOut, eixBak, ec);
    if (ec) {
        cleanupTmp();
        return Error{ErrorCode::IoError, "EIX yedeklenemedi."};
    }
    ec.clear();
    if (hadEpk) fs::rename(epkOut, epkBak, ec);
    if (ec) {
        if (hadEix) fs::rename(eixBak, eixOut, ec);
        cleanupTmp();
        return Error{ErrorCode::IoError, "EPK yedeklenemedi."};
    }
    ec.clear();
    fs::rename(eixTmp, eixOut, ec);
    if (ec) {
        if (hadEix) fs::rename(eixBak, eixOut, ec);
        if (hadEpk) fs::rename(epkBak, epkOut, ec);
        cleanupTmp();
        return Error{ErrorCode::IoError, "EIX yayınlanamadı."};
    }
    ec.clear();
    fs::rename(epkTmp, epkOut, ec);
    if (ec) {
        fs::remove(eixOut, ec);
        if (hadEix) fs::rename(eixBak, eixOut, ec);
        if (hadEpk) fs::rename(epkBak, epkOut, ec);
        cleanupTmp();
        return Error{ErrorCode::IoError, "EPK yayınlanamadı, geri alındı."};
    }
    if (hadEix) fs::remove(eixBak, ec);
    if (hadEpk) fs::remove(epkBak, ec);
    return true;
}

} // namespace

Result<bool> EixEpkWriter::write(const fs::path& sourceDir, const fs::path& eixOut,
                                 const fs::path& epkOut, const PackWriteOptions& options) {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};

    if (!fs::is_directory(sourceDir)) {
        return Error{ErrorCode::InvalidArgument, "Kaynak klasör değil."};
    }
    std::vector<EterPackFile> files;
    std::vector<std::string> emptyNames;
    for (const auto& e : fs::recursive_directory_iterator(sourceDir)) {
        if (!e.is_regular_file()) continue;
        auto data = FileIo::readAll(e.path());
        if (!data) return data.error();
        EterPackFile f;
        const auto rel = fs::relative(e.path(), sourceDir);
#ifdef _WIN32
        {
            const auto u8 = rel.generic_u8string();
            f.name.assign(u8.begin(), u8.end());
        }
#else
        f.name = rel.generic_string();
#endif
        if (data.value().empty()) emptyNames.push_back(f.name);
        if (f.name.find("settingsM") != std::string::npos ||
            f.name.find("uidragonsoul") != std::string::npos ||
            f.name.find("_DD") != std::string::npos) {
            std::ostringstream hx;
            hx << std::hex << std::uppercase << std::setfill('0');
            for (unsigned char c : f.name) hx << std::setw(2) << static_cast<unsigned>(c) << ' ';
            (void)hx;
        }
        f.data = std::move(data.value());
        files.push_back(std::move(f));
    }
    if (!emptyNames.empty()) {
        std::string msg = "Boş dosya Type 2 MCOZ ile yazılamaz. İlk boş dosya: " + emptyNames.front();
        if (emptyNames.size() > 1) {
            msg += " Toplam boş dosya: " + std::to_string(emptyNames.size());
        }
        return Error{ErrorCode::InvalidArgument, msg};
    }
        std::sort(files.begin(), files.end(),
              [](const EterPackFile& a, const EterPackFile& b) { return a.name < b.name; });
    for (std::size_t i = 0; i < files.size(); ++i) files[i].id = static_cast<std::uint32_t>(i);
    return writeFiles(files, eixOut, epkOut, options, nullptr);
}

Result<bool> EixEpkWriter::writeFiles(const std::vector<EterPackFile>& files,
                                      const fs::path& eixOut, const fs::path& epkOut,
                                      const PackWriteOptions&, CancelToken* cancel) {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};
    if (files.empty()) return Error{ErrorCode::InvalidArgument, "Paket boş."};
    if (samePath(eixOut, epkOut)) {
        return Error{ErrorCode::InvalidArgument, "EIX ve EPK aynı yol olamaz."};
    }
    std::set<std::uint32_t> ids;
    std::set<std::string> names;
    for (const auto& f : files) {
        if (auto ok = checkName(f.name); !ok) return ok.error();
        if (!names.insert(f.name).second) {
            return Error{ErrorCode::InvalidArgument, "Yinelenen dosya adı."};
        }
        if (!ids.insert(f.id).second) {
            return Error{ErrorCode::InvalidArgument, "Yinelenen kayıt ID."};
        }
    }
    std::vector<std::uint32_t> offsets, aligned, encrypted;
    auto epk = buildEpk(files, offsets, aligned, encrypted, cancel);
    if (!epk) return epk.error();
    auto eix = buildEix(files, offsets, aligned, encrypted);
    if (!eix) return eix.error();
    return publishPair(eixOut, epkOut, eix.value(), epk.value());
}

Result<bool> EixEpkWriter::repack(const fs::path& eixIn, const fs::path& epkIn,
                                  const std::vector<EterPackEdit>& edits,
                                  const fs::path& eixOut, const fs::path& epkOut,
                                  const PackWriteOptions& options, CancelToken* cancel) {
    if (samePath(eixIn, eixOut) || samePath(epkIn, epkOut)) {
        return Error{ErrorCode::InvalidArgument, "Kaynak paketin üzerine yazılmaz."};
    }
    EixEpkReader reader;
    auto opened = reader.open(eixIn, epkIn);
    if (!opened) return opened.error();
    std::vector<EterPackFile> files;
    std::uint32_t maxId = 0;
    for (const auto& rec : reader.index().records) {
        auto data = reader.extractEntry(rec.id);
        if (!data) return data.error();
        EterPackFile f;
        f.id = rec.id;
        f.name = rec.name;
        f.data = std::move(data.value());
        maxId = std::max(maxId, rec.id);
        files.push_back(std::move(f));
    }
    for (const auto& edit : edits) {
        if (cancel && cancel->isCancelled()) {
            return Error{ErrorCode::Cancelled, "Yeniden paketleme iptal edildi."};
        }
        if (edit.action == EterPackEdit::Action::Remove ||
            edit.action == EterPackEdit::Action::Replace) {
            auto it = std::find_if(files.begin(), files.end(),
                                   [&](const EterPackFile& f) { return f.name == edit.name; });
            if (it == files.end()) {
                return Error{ErrorCode::InvalidArgument, "Düzenlenecek dosya yok: " + edit.name};
            }
            if (edit.action == EterPackEdit::Action::Remove) files.erase(it);
            else it->data = edit.data;
        } else {
            if (std::any_of(files.begin(), files.end(),
                            [&](const EterPackFile& f) { return f.name == edit.name; })) {
                return Error{ErrorCode::InvalidArgument, "Dosya zaten var: " + edit.name};
            }
            EterPackFile f;
            f.id = ++maxId;
            f.name = edit.name;
            f.data = edit.data;
            files.push_back(std::move(f));
        }
    }
    return writeFiles(files, eixOut, epkOut, options, cancel);
}

} // namespace fkgames
