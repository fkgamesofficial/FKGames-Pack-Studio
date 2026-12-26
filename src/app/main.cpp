#include "app/Application.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"
#include "ui/I18n.h"
#include "util/Language.h"
#include <QSettings>
#include "ui/widgets/SplashScreen.h"
#include "util/Logger.h"

#include <QFile>

using namespace fkgames;

static void loadDarkTheme(QApplication& app) {
    QFile f(QStringLiteral(":/styles/dark.qss"));
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(f.readAll()));
    }
}

int main(int argc, char* argv[]) {
    Application app(argc, argv);
    {
        QSettings prefs(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
        setEnglishCore(prefs.value(QStringLiteral("language")).toString() == QStringLiteral("en"));
    }
    ui::SplashScreen splash;
    splash.show();
    splash.setStage(10, ui::tr2("FKGames Pack Studio başlatılıyor...", "FKGames Pack Studio is starting..."));
    if (!app.initialize()) {
        splash.setStage(100, ui::tr2("Başlatma hatası.", "Startup error."));
        return 1;
    }
    splash.setStage(45, ui::tr2("Profiller ve formatlar yüklendi.", "Profiles and formats loaded."));
    ui::applyTheme(ui::currentThemeId());
    splash.setStage(70, ui::tr2("Arayüz hazırlanıyor...", "Preparing interface..."));
    MainWindow w;
    splash.setStage(100, ui::tr2("Hazır.", "Ready."));
    splash.close();
    w.show();
    Logger::info(ui::isEnglish() ? "Main window opened." : "Ana pencere açıldı.");
    return app.exec();
}
