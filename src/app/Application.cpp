#include "app/Application.h"

#include "core/Paths.h"
#include "core/Types.h"
#include "format/PackFormatRegistry.h"
#include "profile/ProjectProfile.h"
#include "util/Logger.h"
#include "ui/I18n.h"
#include "util/Language.h"
#include <QSettings>

#include <filesystem>

namespace fkgames {

Application::Application(int& argc, char** argv) : QApplication(argc, argv) {
    setApplicationName(QStringLiteral("FKGames Pack Studio"));
    setOrganizationName(QStringLiteral("FKGames"));
    setApplicationVersion(QStringLiteral("%1.%2.%3")
                              .arg(kVersionMajor)
                              .arg(kVersionMinor)
                              .arg(kVersionPatch));
}

bool Application::initialize() {
    QSettings prefs(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    setEnglishCore(prefs.value(QStringLiteral("language")).toString() == QStringLiteral("en"));
    Logger::info(ui::isEnglish() ? "FKGames Pack Studio is starting..." : "FKGames Pack Studio başlatılıyor...");
    std::error_code ec;
    std::filesystem::create_directories(Paths::logsDir(), ec);
    std::filesystem::create_directories(Paths::workspaceRoot(), ec);

    PackFormatRegistry::instance().registerBuiltins();
    ProfileManager::instance().loadFromDisk();

    Logger::info(ui::isEnglish()
        ? "Type 2 EIX/EPK ready. .fkgames v1 (unencrypted) ready. AES-256-GCM and client reader are not available."
        : "Type 2 EIX/EPK hazır. .fkgames v1 (şifresiz) hazır. AES-256-GCM ve istemci okuma yok.");
    return true;
}

} // namespace fkgames
