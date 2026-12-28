#include "security/license/LicenseGate.h"
#include "engine/BatchProcessor.h"

#include "format/eter/EixEpkReader.h"
#include "format/fkgames/FkGamesReader.h"

namespace fkgames {

Result<std::vector<BatchItemResult>> BatchProcessor::extractMany(
    const std::vector<fs::path>& packs, const fs::path& outputRoot,
    ProgressFn progress) const {
    std::string licErr;
    if (!security::LicenseGate::instance().requireAuthorized(&licErr))
        return Error{ErrorCode::Unauthorized, licErr};

    if (packs.empty()) {
        return Error{ErrorCode::InvalidArgument, "Toplu işlem listesi boş."};
    }
    std::error_code ec;
    fs::create_directories(outputRoot, ec);
    if (ec) return Error{ErrorCode::IoError, "Çıktı klasörü oluşturulamadı."};

    std::vector<BatchItemResult> results;
    for (std::size_t i = 0; i < packs.size(); ++i) {
        const auto& eix = packs[i];
        if (progress) progress(i, packs.size(), eix.filename().string());
        BatchItemResult item;
        item.path = eix;
        const auto out = outputRoot / eix.stem();
        const auto ext = eix.extension().string();
        if (ext == ".fkgames" || ext == ".FKGAMES") {
            FkGamesFormat fmt;
            auto extracted = fmt.extractAll(eix, out);
            item.success = static_cast<bool>(extracted);
            item.message = extracted ? "çıkarıldı" : extracted.error().message;
            results.push_back(item);
            continue;
        }
        auto epk = eix;
        epk.replace_extension(".epk");
        EixEpkReader reader;
        auto opened = reader.open(eix, epk);
        if (!opened) {
            item.success = false;
            item.message = opened.error().message;
            results.push_back(item);
            continue;
        }
        auto extracted = reader.extractAll(out);
        item.success = static_cast<bool>(extracted);
        item.message = extracted ? "çıkarıldı" : extracted.error().message;
        results.push_back(item);
    }
    if (progress) progress(packs.size(), packs.size(), "bitti");
    return results;
}

} // namespace fkgames
