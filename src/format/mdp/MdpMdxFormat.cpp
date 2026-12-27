#include "format/mdp/MdpMdxFormat.h"
#include <map>
#include <fstream>

#include "format/mdp/MdpReader.h"
#include "util/Logger.h"

#include <algorithm>
#include <cctype>

namespace fkgames {

namespace {
std::string lowerExt(const fs::path& p) {
    auto e = p.extension().string();
    for (auto& c : e) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return e;
}
}

PackFormatCapabilities MdpMdxFormat::capabilities() const {
    PackFormatCapabilities c;
    c.canListEntries = true;
    c.canExtract = true;
    c.canCreate = false;
    c.canVerifySignature = true;
    c.notes = "Ruby istemcisi Type 2 MDP/MDX doğrulandı. Type 1 henüz desteklenmiyor.";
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
    auto pair = resolvePair(path);
    if (!pair) return pair.error();
    mdp::MdxReader idx;
    auto entries = idx.read(pair.value().first);
    if (!entries) return entries.error();

    std::vector<PackEntryInfo> out;
    out.reserve(entries.value().size());
    for (const auto& e : entries.value()) {
        PackEntryInfo info;
        info.virtualPath = e.name.empty() ? ("file_" + std::to_string(e.id)) : e.name;
        info.rawSize = 0; // Type 2 için MDP'den doldurulacak; Type 1 desteklenmiyor
        info.storedSize = e.objectSize;
        info.flags = e.type;
        out.push_back(std::move(info));
    }
    return out;
}

Result<bool> MdpMdxFormat::extractAll(const fs::path& path, const fs::path& outputDir) const {
    auto pair = resolvePair(path);
    if (!pair) return pair.error();
    mdp::MdxReader idx;
    auto records = idx.read(pair.value().first);
    if (!records) return records.error();

    mdp::MdpReader data;
    auto blocks = data.read(pair.value().second);
    if (!blocks) return blocks.error();

    // Build offset -> block map for Type 2
    std::map<std::uint32_t, const mdp::MdpEntry*> byOffset;
    for (const auto& b : blocks.value()) {
        byOffset[static_cast<std::uint32_t>(b.offset)] = &b;
    }

    fs::create_directories(outputDir);
    int extracted = 0;
    for (const auto& rec : records.value()) {
        if (rec.type != 2) continue; // Type 1 not solved
        auto it = byOffset.find(rec.offset);
        if (it == byOffset.end()) continue;
        const auto& block = *it->second;
        std::string safeName = rec.name.empty() ? ("file_" + std::to_string(rec.id)) : rec.name;
        fs::path outPath = outputDir / safeName;
        fs::create_directories(outPath.parent_path());
        std::ofstream out(outPath, std::ios::binary);
        if (!out) return Error{ErrorCode::IoError, "Yazılamadı: " + outPath.string()};
        out.write(reinterpret_cast<const char*>(block.data.data()),
                  static_cast<std::streamsize>(block.data.size()));
        if (!out) return Error{ErrorCode::IoError, "Yazma hatası: " + outPath.string()};
        ++extracted;
    }
    if (extracted == 0)
        return Error{ErrorCode::FormatUnsupported, "Çıkarılabilir Type 2 dosya bulunamadı."};
    return true;
}

Result<bool> MdpMdxFormat::createFromDirectory(
    const fs::path& /*sourceDir*/, const fs::path& /*outputPath*/,
    const PackWriteOptions& /*options*/) const {
    return Error{ErrorCode::NotImplemented, "MDP/MDX yazma henüz desteklenmiyor."};
}

} // namespace fkgames
