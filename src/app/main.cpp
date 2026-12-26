#include "app/Application.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"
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
    ui::SplashScreen splash;
    splash.show();
    splash.setStage(10, QStringLiteral("FKGames Pack Studio başlatılıyor..."));
    if (!app.initialize()) {
        splash.setStage(100, QStringLiteral("Başlatma hatası."));
        return 1;
    }
    splash.setStage(45, QStringLiteral("Profiller ve formatlar yüklendi."));
    ui::applyTheme(ui::currentThemeId());
    splash.setStage(70, QStringLiteral("Arayüz hazırlanıyor..."));
    MainWindow w;
    splash.setStage(100, QStringLiteral("Hazır."));
    splash.close();
    w.show();
    Logger::info("Ana pencere açıldı.");
    return app.exec();
}
