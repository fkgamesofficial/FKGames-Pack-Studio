#include "app/Application.h"
#include "ui/MainWindow.h"
#include "ui/widgets/SplashScreen.h"
#include "ui/I18n.h"
#include "ui/Theme.h"
#include "security/license/LicenseGate.h"
#include "security/integrity/IntegrityManifest.h"
#include "util/Logger.h"
#include "util/Language.h"

#include <QCoreApplication>
#include <QFile>
#include <QInputDialog>
#include <QMessageBox>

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
    splash.setStage(15, ui::tr2("FKGames Pack Studio başlatılıyor...", "FKGames Pack Studio is starting..."));

    if (!app.initialize()) {
        splash.setStage(100, ui::tr2("Başlatma hatası.", "Startup error."));
        return 1;
    }
    splash.setStage(50, ui::tr2("Profiller yüklendi.", "Profiles loaded."));
    ui::applyTheme(ui::currentThemeId());

    // Integrity check BEFORE license gate.
    // Missing protected DLLs must block startup — do not reach the license dialog.
    splash.setStage(60, ui::tr2("Bütünlük kontrolü...", "Verifying integrity..."));
    QString appDir = QCoreApplication::applicationDirPath();
    auto missing = security::IntegrityManifest::missingCriticalFiles(appDir.toStdString());
    if (!missing.empty()) {
        splash.hide();
        QString msg = ui::tr2("Korunan dosyalar eksik veya bozuk:\n",
                              "Protected files are missing or corrupted:\n");
        for (const auto& m : missing) msg += QString::fromStdString(m) + "\n";
        msg += ui::tr2("\nGüvenilir onarım kaynağı mevcut değil. Uygulama kapatılıyor.",
                       "\nNo trusted repair source is available. The application will exit.");
        QMessageBox::critical(nullptr,
            ui::tr2("Bütünlük Hatası", "Integrity Error"), msg);
        return 1;
    }

    // License gate (stub for now)
    splash.setStage(75, ui::tr2("Lisans kontrolü...", "Checking license..."));
    auto& gate = security::LicenseGate::instance();
    QSettings s(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    QString saved = s.value(QStringLiteral("license/stub")).toString();
    if (!saved.isEmpty()) gate.activateLocalStub(saved.toStdString());

    if (!gate.isAuthorized()) {
        splash.hide();
        bool ok = false;
        QString key = QInputDialog::getText(nullptr,
            ui::tr2("Lisans Anahtarı", "License Key"),
            ui::tr2("Geçerli bir lisans anahtarı girin:", "Enter a valid license key:"),
            QLineEdit::Normal, QString(), &ok);
        if (!ok || !gate.activateLocalStub(key.toStdString())) {
            QMessageBox::critical(nullptr,
                ui::tr2("Erişim Engellendi", "Access Denied"),
                ui::tr2("Geçerli lisans olmadan uygulama kullanılamaz.",
                        "The application cannot be used without a valid license."));
            return 1;
        }
        splash.show();
    }

    splash.setStage(95, ui::tr2("Arayüz hazırlanıyor...", "Preparing interface..."));
    MainWindow w;
    splash.setStage(100, ui::tr2("Hazır.", "Ready."));
    splash.close();
    w.show();
    Logger::info(ui::isEnglish() ? "Main window opened (licensed)." : "Ana pencere açıldı (lisanslı).");
    return app.exec();
}
