#include "analysis/AnalysisHistory.h"

#include "core/Paths.h"
#include "util/Logger.h"

#include <fstream>

namespace fkgames {

AnalysisHistory& AnalysisHistory::instance() {
    static AnalysisHistory h;
    return h;
}

void AnalysisHistory::add(AnalysisHistoryEntry entry) {
    entries_.push_back(std::move(entry));
    if (entries_.size() > 200) {
        entries_.erase(entries_.begin(), entries_.begin() + 50);
    }
}

std::vector<AnalysisHistoryEntry> AnalysisHistory::forProfile(
    const std::string& profileId) const {
    std::vector<AnalysisHistoryEntry> out;
    for (const auto& e : entries_) {
        if (e.profileId == profileId) {
            out.push_back(e);
        }
    }
    return out;
}

Result<bool> AnalysisHistory::saveToDisk() const {
    std::error_code ec;
    fs::create_directories(Paths::appDataRoot(), ec);
    const auto path = Paths::appDataRoot() / "analysis_history.log";
    std::ofstream out(path, std::ios::app);
    if (!out) {
        return Error{ErrorCode::IoError, "Analiz geçmişi yazılamadı."};
    }
    if (!entries_.empty()) {
        const auto& e = entries_.back();
        out << e.timestampUtc << '\t' << e.profileId << '\t' << e.summary
            << '\t' << e.reportPath << '\n';
    }
    return true;
}

Result<bool> AnalysisHistory::loadFromDisk() {
    const auto path = Paths::appDataRoot() / "analysis_history.log";
    std::ifstream in(path);
    if (!in) {
        return true;
    }
    // Aşama 2: basit yükleme; tam parse opsiyonel
    Logger::debug("analysis_history.log mevcut.");
    return true;
}

} // namespace fkgames
