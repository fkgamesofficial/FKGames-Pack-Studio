#pragma once

#include "analysis/PackAnalysis.h"

#include <string>
#include <vector>

namespace fkgames {

struct AnalysisHistoryEntry {
    std::string profileId;
    std::string timestampUtc;
    std::string summary;
    std::string reportPath;
};

/**
 * Profil bazlı analiz geçmişi (bellek + basit disk iskeleti).
 * Profil değişince diğer profilin kayıtları silinmez.
 */
class AnalysisHistory {
public:
    static AnalysisHistory& instance();

    void add(AnalysisHistoryEntry entry);
    std::vector<AnalysisHistoryEntry> forProfile(
        const std::string& profileId) const;
    const std::vector<AnalysisHistoryEntry>& all() const { return entries_; }

    Result<bool> saveToDisk() const;
    Result<bool> loadFromDisk();

private:
    std::vector<AnalysisHistoryEntry> entries_;
};

} // namespace fkgames
