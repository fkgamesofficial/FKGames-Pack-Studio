#include "security/license/LicenseGate.h"
#include "format/mdp/MdpMdxFormat.h"

#include "format/mdp/MdpReader.h"
#include "util/Logger.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <map>
#include <set>
#include <sstream>

namespace fkgames {

namespace {
std::string lowerExt(const fs::path& p) {
    auto e = p.extension().string();
    for (auto& c : e) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return e;
}

// Path traversal ve mutlak yol engeli. Çıktı dizini dışına yazmayı reddeder.
bool isSafeRelativeName(const std::string& name) {
    if (name.empty()) return false;
    if (name[0] == '/' || name[0] == '\\') return false;
    if (name.size() >= 2 && std::isalpha(static_cast<unsigned char>(name[0])) && name[1] == ':')
        return false; // Windows drive
    for (size_t i = 0; i + 1 < name.size(); ++i) {
        if (name[i] == '.' && name[i + 1] == '.') return false;
    }
    return true;
}

std::string makeSafeName(const std::string& name, std::uint32_t id) {
    if (!name.empty() && isSafeRelativeName(name)) return name;
    return "file_" + std::to_string(id);
}
} // namespace

PackFormatCapabilities MdpMdxFormat::capabilities() const {
    PackFormatCapabilities c;
    c.canListEntries = true;
    c.canExtract = true;
    c.canCreate = false;
    c.canVerifySignature = true;
    c.notes = "Ruby Type 2 MDP/MDX doğrulandı. Type 1 ve indeks dışı bloklar ayrı raporlanır.";
    return c;
}

bool MdpMdxFormat::canHandle(const fs::path& path) const {
    auto ext = lowerExt(path);
    return ext == ".mdp" || ext == ".mdx";
}

FormatProbeResult MdpMdxFormat::probe(
    const fs::path& path, const std::vector<std::uint8_t>& headerWindow) const {
    FormatProbeResult r;
    auto ext = lowerExt(path);
    if (ext != ".mdp" && ext != ".mdx") {
        r.status = FormatProbeStatus::NotApplicable;
        return r;
    }
    bool mdx1 = headerWindow.size() >= 4 && headerWindow[0] == 'M' && headerWindow[1] == 'D' &&
                headerWindow[2] == 'X' && headerWindow[3] == '1';
    bool mcoz = headerWindow.size() >= 4 && headerWindow[0] == 'M' && headerWindow[1] == 'C' &&
                headerWindow[2] == 'O' && headerWindow[3] == 'Z';
    if ((ext == ".mdx" && mdx1) || (ext == ".mdp" && mcoz)) {
        r.status = FormatProbeStatus::Verified;
        r.confidence0to100 = 85;
        r.reason = "Ruby MDP/MDX imzası. Type 2 okuyucu doğrulandı.";
        return r;
    }
    r.status = FormatProbeStatus::Unverified;
    r.confidence0to100 = 20;
    r.reason = "Uzantı .mdp/.mdx ama beklenen imza yok.";
    return r;
}

Result<std::pair<fs::path, fs::path>> MdpMdxFormat::resolvePair(const fs::path& anyPath) {
    fs::path mdx = anyPath;
    fs::path mdp = anyPath;
    auto ext = lowerExt(anyPath);
    if (ext == ".mdx") {
        mdp.replace_extension(".mdp");
    } else if (ext == ".mdp") {
        mdx.replace_extension(".mdx");
    } else {
        return Error{ErrorCode::FormatUnsupported, "MDP/MDX çifti değil."};
    }
    if (!fs::exists(mdx)) return Error{ErrorCode::IoError, "MDX bulunamadı: " + mdx.string()};
    if (!fs::exists(mdp)) return Error{ErrorCode::IoError, "MDP bulunamadı: " + mdp.string()};
    return std::make_pair(mdx, mdp);
}

Result<std::vector<PackEntryInfo>> MdpMdxFormat::listEntries(const fs::path& path) const {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};

    auto pair = resolvePair(path);
    if (!pair) return pair.error();
    mdp::MdxReader idx;
    auto entries = idx.read(pair.value().first);
    if (!entries) return entries.error();

    // Optional: match Type 2 sizes from MDP
    mdp::MdpReader dataReader;
    auto blocks = dataReader.read(pair.value().second);
    std::map<std::uint32_t, std::uint64_t> sizeByOffset;
    if (blocks) {
        for (const auto& b : blocks.value())
            sizeByOffset[static_cast<std::uint32_t>(b.offset)] = b.rawSize;
    }

    std::vector<PackEntryInfo> out;
    out.reserve(entries.value().size());
    std::set<std::string> usedNames;
    for (const auto& e : entries.value()) {
        PackEntryInfo info;
        std::string base = makeSafeName(e.name, e.id);
        // Ensure uniqueness
        std::string finalName = base;
        int suffix = 0;
        while (usedNames.count(finalName)) {
            finalName = base + "_" + std::to_string(++suffix);
        }
        usedNames.insert(finalName);
        info.virtualPath = finalName;
        auto it = sizeByOffset.find(e.offset);
        info.rawSize = (it != sizeByOffset.end() && e.type == 2) ? it->second : 0;
        info.storedSize = e.objectSize;
        info.flags = e.type;
        out.push_back(std::move(info));
    }
    return out;
}

Result<bool> MdpMdxFormat::extractAll(const fs::path& path, const fs::path& outputDir) const {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};

    auto pair = resolvePair(path);
    if (!pair) return pair.error();
    mdp::MdxReader idx;
    auto records = idx.read(pair.value().first);
    if (!records) return records.error();

    mdp::MdpReader data;
    auto blocks = data.read(pair.value().second);
    if (!blocks) return blocks.error();

    std::map<std::uint32_t, const mdp::MdpEntry*> byOffset;
    for (const auto& b : blocks.value())
        byOffset[static_cast<std::uint32_t>(b.offset)] = &b;

    fs::create_directories(outputDir);
    int extracted = 0;
    int skippedType = 0;
    int missingBlock = 0;
    std::set<std::uint32_t> usedOffsets;
    std::set<std::string> usedNames;

    for (const auto& rec : records.value()) {
        if (rec.type != 2) {
            ++skippedType;
            continue;
        }
        auto it = byOffset.find(rec.offset);
        if (it == byOffset.end()) {
            ++missingBlock;
            Logger::warning("MDX Type 2 kaydı için MDP bloğu yok: id=" + std::to_string(rec.id) +
                            " offset=" + std::to_string(rec.offset));
            continue;
        }
        usedOffsets.insert(rec.offset);
        const auto& block = *it->second;
        std::string base = makeSafeName(rec.name, rec.id);
        std::string finalName = base;
        int suffix = 0;
        while (usedNames.count(finalName))
            finalName = base + "_" + std::to_string(++suffix);
        usedNames.insert(finalName);

        fs::path outPath = outputDir / finalName;
        // Final path traversal check
        auto rel = fs::relative(outPath, outputDir);
        if (rel.empty() || rel.string().find("..") != std::string::npos) {
            Logger::error("Güvensiz yol reddedildi: " + finalName);
            return Error{ErrorCode::IoError, "Güvensiz dosya adı reddedildi."};
        }
        fs::create_directories(outPath.parent_path());
        std::ofstream out(outPath, std::ios::binary);
        if (!out) return Error{ErrorCode::IoError, "Yazılamadı: " + outPath.string()};
        out.write(reinterpret_cast<const char*>(block.data.data()),
                  static_cast<std::streamsize>(block.data.size()));
        if (!out) return Error{ErrorCode::IoError, "Yazma hatası: " + outPath.string()};
        ++extracted;
    }

    // Orphan Type 2 blocks (indexed by MDX değil)
    int orphans = 0;
    for (const auto& b : blocks.value()) {
        uint32_t off = static_cast<uint32_t>(b.offset);
        if (usedOffsets.count(off)) continue;
        std::string orphanName = "_orphan_offset_" + std::to_string(off) + ".bin";
        fs::path outPath = outputDir / orphanName;
        std::ofstream out(outPath, std::ios::binary);
        if (out) {
            out.write(reinterpret_cast<const char*>(b.data.data()),
                      static_cast<std::streamsize>(b.data.size()));
            ++orphans;
            Logger::warning("İndeks dışı Type 2 blok çıkarıldı: offset=" + std::to_string(off) +
                            " -> " + orphanName);
        }
    }

    if (extracted == 0 && orphans == 0)
        return Error{ErrorCode::FormatUnsupported, "Çıkarılabilir Type 2 dosya bulunamadı."};

    std::ostringstream msg;
    msg << "Type 2 çıkarıldı: " << extracted
        << ", Type 1/0 atlandı: " << skippedType
        << ", eksik blok: " << missingBlock
        << ", orphan blok: " << orphans;
    Logger::info(msg.str());
    return true;
}

Result<bool> MdpMdxFormat::createFromDirectory(
    const fs::path& /*sourceDir*/, const fs::path& /*outputPath*/,
    const PackWriteOptions& /*options*/) const {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};

    return Error{ErrorCode::NotImplemented, "MDP/MDX yazma henüz desteklenmiyor."};
}

} // namespace fkgames
