#include "profile/ProjectProfile.h"

#include "core/Paths.h"
#include "util/Logger.h"
#include "util/Language.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <sstream>

namespace fkgames {

namespace {

std::string makeId() {
    using clock = std::chrono::steady_clock;
    const auto n = clock::now().time_since_epoch().count();
    std::ostringstream oss;
    oss << "prof-" << std::hex << n;
    return oss.str();
}

fs::path profilesFile() {
    return Paths::appDataRoot() / "profiles.json";
}

} // namespace

ProfileManager& ProfileManager::instance() {
    static ProfileManager m;
    return m;
}

const ProjectProfile* ProfileManager::active() const {
    for (const auto& p : profiles_) {
        if (p.id == activeId_) {
            return &p;
        }
    }
    return nullptr;
}

Result<bool> ProfileManager::setActive(const std::string& id) {
    for (const auto& p : profiles_) {
        if (p.id == id) {
            activeId_ = id;
            Logger::info("Aktif profil: " + p.displayName);
            return true;
        }
    }
    return Error{ErrorCode::InvalidArgument, "Profil bulunamadı: " + id};
}

Result<ProjectProfile> ProfileManager::create(const std::string& displayName,
                                              const fs::path& packDir) {
    if (displayName.empty()) {
        return Error{ErrorCode::InvalidArgument, "Proje adı boş olamaz."};
    }
    ProjectProfile p;
    p.id = makeId();
    p.displayName = displayName;
    p.packDirectory = packDir;
    p.encryptFkGamesByDefault = true;
    p.preferredSourceFormat = PackKind::EterPack;
    p.preferredOutputFormat = PackKind::FkGames;
    p.formatConfidence = 0;
    p.userConfirmedFormat = false;
    profiles_.push_back(p);
    if (activeId_.empty()) {
        activeId_ = p.id;
    }
    Logger::info("Yeni profil: " + p.displayName + " (" + p.id + ")");
    return p;
}

Result<bool> ProfileManager::update(const ProjectProfile& profile) {
    for (auto& p : profiles_) {
        if (p.id == profile.id) {
            p = profile;
            return true;
        }
    }
    return Error{ErrorCode::InvalidArgument, "Güncellenecek profil yok."};
}

Result<bool> ProfileManager::remove(const std::string& id) {
    const auto it = std::remove_if(
        profiles_.begin(), profiles_.end(),
        [&](const ProjectProfile& p) { return p.id == id; });
    if (it == profiles_.end()) {
        return Error{ErrorCode::InvalidArgument, "Silinecek profil yok."};
    }
    profiles_.erase(it, profiles_.end());
    if (activeId_ == id) {
        activeId_ = profiles_.empty() ? std::string{} : profiles_.front().id;
    }
    return true;
}

Result<bool> ProfileManager::exportToFile(const std::string& id,
                                          const fs::path& out) const {
    // Aşama 1: minimal düz metin dışa aktarım (JSON şeması Aşama 1+ genişler)
    const ProjectProfile* found = nullptr;
    for (const auto& p : profiles_) {
        if (p.id == id) {
            found = &p;
            break;
        }
    }
    if (!found) {
        return Error{ErrorCode::InvalidArgument, "Profil yok."};
    }
    std::ofstream f(out);
    if (!f) {
        return Error{ErrorCode::IoError, "Yazılamadı: " + out.string()};
    }
    f << "id=" << found->id << "\n";
    f << "name=" << found->displayName << "\n";
    f << "packDir=" << found->packDirectory.string() << "\n";
    f << "encryptDefault=" << (found->encryptFkGamesByDefault ? 1 : 0) << "\n";
    return true;
}

Result<ProjectProfile> ProfileManager::importFromFile(const fs::path& in) {
    std::ifstream f(in);
    if (!f) {
        return Error{ErrorCode::IoError, "Okunamadı: " + in.string()};
    }
    ProjectProfile p;
    p.id = makeId();
    std::string line;
    while (std::getline(f, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const auto key = line.substr(0, eq);
        const auto val = line.substr(eq + 1);
        if (key == "name") {
            p.displayName = val;
        } else if (key == "packDir") {
            p.packDirectory = val;
        } else if (key == "encryptDefault") {
            p.encryptFkGamesByDefault = (val == "1");
        }
    }
    if (p.displayName.empty()) {
        return Error{ErrorCode::FormatCorrupt, "Profil dosyası geçersiz."};
    }
    profiles_.push_back(p);
    return p;
}

Result<bool> ProfileManager::loadFromDisk() {
    const auto path = profilesFile();
    if (!fs::exists(path)) {
        Logger::info("Kayıtlı profil dosyası yok (ilk çalıştırma): " + path.string());
        return true;
    }
    std::ifstream f(path);
    if (!f) {
        return Error{ErrorCode::IoError, "Profil dosyası okunamadı: " + path.string()};
    }

    std::vector<ProjectProfile> loaded;
    std::string loadedActive;
    ProjectProfile current;
    bool inProfile = false;

    std::string line;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty() || line[0] == '#') {
            continue;
        }
        if (line == "---") {
            if (inProfile && !current.id.empty()) {
                loaded.push_back(current);
            }
            current = ProjectProfile{};
            inProfile = true;
            continue;
        }
        const auto eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const auto key = line.substr(0, eq);
        const auto val = line.substr(eq + 1);
        if (key == "active") {
            loadedActive = val;
        } else if (key == "id") {
            current.id = val;
            inProfile = true;
        } else if (key == "name") {
            current.displayName = val;
        } else if (key == "packDir") {
            current.packDirectory = val;
        }
    }
    if (inProfile && !current.id.empty()) {
        loaded.push_back(current);
    }

    profiles_ = std::move(loaded);
    activeId_.clear();
    if (!loadedActive.empty()) {
        for (const auto& p : profiles_) {
            if (p.id == loadedActive) {
                activeId_ = loadedActive;
                break;
            }
        }
    }
    if (activeId_.empty() && !profiles_.empty()) {
        activeId_ = profiles_.front().id;
    }
    Logger::info((isEnglishCore() ? std::string("Profiles loaded (") : std::string("Profiller yüklendi ("))
                 + std::to_string(profiles_.size()) + "): " + path.string());
    return true;
}

Result<bool> ProfileManager::saveToDisk() const {
    std::error_code ec;
    fs::create_directories(Paths::appDataRoot(), ec);
    if (ec) {
        return Error{ErrorCode::IoError,
                     "Profil klasörü oluşturulamadı: " + Paths::appDataRoot().string()};
    }
    const auto path = profilesFile();
    std::ofstream f(path, std::ios::trunc);
    if (!f) {
        return Error{ErrorCode::IoError, "Profil kaydedilemedi: " + path.string()};
    }
    f << "# FKGames Pack Studio profiles\n";
    f << "active=" << activeId_ << "\n";
    for (const auto& p : profiles_) {
        f << "---\n";
        f << "id=" << p.id << "\n";
        f << "name=" << p.displayName << "\n";
        f << "packDir=" << p.packDirectory.string() << "\n";
    }
    if (!f) {
        return Error{ErrorCode::IoError, "Profil yazımı tamamlanamadı: " + path.string()};
    }
    Logger::info("Profiller kaydedildi: " + path.string());
    return true;
}

Result<ProjectProfile> ProfileManager::analyzePackFolder(
    const fs::path& packDir) const {
    if (packDir.empty() || !fs::exists(packDir)) {
        return Error{ErrorCode::InvalidArgument,
                     "Pack klasörü geçersiz veya yok."};
    }
    ProjectProfile draft;
    draft.id = makeId();
    draft.displayName = packDir.filename().string();
    if (draft.displayName.empty()) {
        draft.displayName = "Yeni Proje";
    }
    draft.packDirectory = packDir;
    draft.formatConfidence = 0;
    draft.userConfirmedFormat = false;
    draft.compressionHint = "unknown";
    draft.encryptionHint = "unknown";
    draft.indexMethodHint = "unknown";

    // Uzantı taraması — imza/parse yok (Aşama 2)
    bool sawEix = false;
    bool sawEpk = false;
    bool sawFk = false;
    std::error_code ec;
    if (fs::is_directory(packDir, ec)) {
        for (const auto& ent : fs::directory_iterator(packDir, ec)) {
            if (!ent.is_regular_file()) {
                continue;
            }
            const auto ext = ent.path().extension().string();
            if (ext == ".eix" || ext == ".EIX") {
                sawEix = true;
            }
            if (ext == ".epk" || ext == ".EPK") {
                sawEpk = true;
            }
            if (ext == ".fkgames" || ext == ".FKGAMES") {
                sawFk = true;
            }
        }
    }
    if (sawEix || sawEpk) {
        draft.preferredSourceFormat = PackKind::EterPack;
        draft.indexMethodHint = "eix-epk-extension-only";
        draft.formatConfidence = 25; // yalnızca uzantı; kullanıcı onayı şart
    }
    if (sawFk) {
        draft.preferredSourceFormat = PackKind::FkGames;
        draft.formatConfidence = 30;
    }
    Logger::warning(
        "Otomatik analiz yalnızca uzantıya baktı. Gerçek format onayı "
        "kullanıcıdan alınmalı (Aşama 2+ imza analizi).");
    return draft;
}

} // namespace fkgames
