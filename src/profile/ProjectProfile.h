#pragma once

#include "core/Types.h"

#include <filesystem>
#include <string>
#include <vector>

namespace fkgames {

namespace fs = std::filesystem;

/**
 * Tek bir Metin2 files / altyapı profili.
 * X, Y, Z, Anka2, TurkMMO vb. birbirinden bağımsız tutulur.
 */
struct ProjectProfile {
    std::string id;              ///< UUID benzeri sabit kimlik
    std::string displayName;     ///< "Anka2", "TurkMMO X" ...
    std::string notes;

    fs::path packDirectory;      ///< pack/ klasörü
    fs::path clientRoot;         ///< opsiyonel client kökü

    PackKind preferredSourceFormat{PackKind::EterPack};
    PackKind preferredOutputFormat{PackKind::FkGames};

    /// Eter / özel varyasyon ipuçları (Aşama 2+ gerçek analizle doldurulur)
    std::string indexMethodHint;     ///< örn. "eix-v2"
    std::string compressionHint;     ///< örn. "lzo", "unknown"
    std::string encryptionHint;      ///< örn. "xtea", "none", "unknown"

    bool encryptFkGamesByDefault{true};
    int defaultCompressionLevel{3};

    /// Otomatik analiz sonucu güven skoru 0..100 (düşükse kullanıcı onayı)
    int formatConfidence{0};
    bool userConfirmedFormat{false};
};

/**
 * Profil deposu — her projenin ayarı diğerini etkilemez.
 * Aşama 1: bellek + JSON iskeleti; kalıcı kayıt Aşama 1 sonunda basit dosya.
 */
class ProfileManager {
public:
    static ProfileManager& instance();

    const std::vector<ProjectProfile>& profiles() const { return profiles_; }
    const ProjectProfile* active() const;
    std::string activeId() const { return activeId_; }

    Result<bool> setActive(const std::string& id);
    Result<ProjectProfile> create(const std::string& displayName,
                                  const fs::path& packDir);
    Result<bool> update(const ProjectProfile& profile);
    Result<bool> remove(const std::string& id);

    Result<bool> exportToFile(const std::string& id, const fs::path& out) const;
    Result<ProjectProfile> importFromFile(const fs::path& in);

    Result<bool> loadFromDisk();
    Result<bool> saveToDisk() const;

    /// Pack klasörü tarama iskeleti — gerçek imza analizi Aşama 2+
    Result<ProjectProfile> analyzePackFolder(const fs::path& packDir) const;

private:
    ProfileManager() = default;
    std::vector<ProjectProfile> profiles_;
    std::string activeId_;
};

} // namespace fkgames
