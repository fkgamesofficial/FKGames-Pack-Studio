#include "ui/HelpCenter.h"
#include "ui/I18n.h"
#include "ui/Theme.h"
#include "ui/widgets/NavMotion.h"
#include "util/Language.h"
#include "ui/Messages.h"
#include "ui/MainWindow.h"

#include "engine/PackSession.h"
#include "profile/ProjectProfile.h"
#include "ui/pages/AnalysisPage.h"
#include "ui/pages/BatchPage.h"
#include "ui/pages/ComparePage.h"
#include "ui/pages/ConvertPage.h"
#include "ui/pages/DashboardPage.h"
#include "ui/pages/LogPage.h"
#include "ui/pages/PackCreatePage.h"
#include "ui/pages/PackExplorerPage.h"
#include "ui/pages/SecurityPage.h"
#include "ui/pages/SettingsPage.h"
#include "ui/pages/UnpackPage.h"

#include <QClipboard>
#include <QComboBox>
#include <QDesktopServices>
#include <QFrame>
#include <QGuiApplication>
#include <QUrl>
#include <QHBoxLayout>
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QTimer>
#include <QtGlobal>
#include <QLabel>
#include <QListWidget>
#include <QMenuBar>
#include <QMessageBox>
#include <QCoreApplication>
#include <QProcess>
#include <QPushButton>
#include <QScreen>
#include <QSettings>
#include <QSize>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QStackedWidget>
#include <QStyle>
#include <QVBoxLayout>

namespace fkgames {

class ThemeLogoBar final : public QWidget {
public:
    explicit ThemeLogoBar(QWidget* parent = nullptr) : QWidget(parent) {
        setObjectName(QStringLiteral("TopLogo"));
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setMinimumHeight(300);
    }

    void setSource(const QPixmap& pixmap) {
        source_ = pixmap;
        fitToWidth();
        update();
    }

    void fitToWidth() {
        const int w = qMax(1, width());
        if (source_.isNull() || source_.width() <= 0)
            return;
        // Full logo, no crop. Height follows the original image ratio.
        const int ideal = qRound(w * (double(source_.height()) / double(source_.width())));
        const int capped = qBound(300, ideal, 460);
        if (height() != capped)
            setFixedHeight(capped);
    }

protected:
    void resizeEvent(QResizeEvent* event) override {
        QWidget::resizeEvent(event);
        fitToWidth();
    }

    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        const QRect target = rect();
        const QColor fill = palette().color(QPalette::Window);
        painter.fillRect(target, fill);
        if (source_.isNull() || target.width() <= 0 || target.height() <= 0)
            return;
        // Fit the whole logo. Never crop the emblem or the wordmark.
        const QPixmap scaled = source_.scaled(target.size(), Qt::KeepAspectRatio,
                                              Qt::SmoothTransformation);
        const int x = (target.width() - scaled.width()) / 2;
        const int y = (target.height() - scaled.height()) / 2;
        painter.drawPixmap(x, y, scaled);
    }

private:
    QPixmap source_;
};



using ui::msg;
using ui::tr2;

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("FKGames Pack Studio v%1").arg(QCoreApplication::applicationVersion()));
    setWindowIcon(QIcon(QStringLiteral(":/brand/logo-256.png")));
    resize(1520, 940);
    if (auto* screen = QGuiApplication::primaryScreen()) {
        const auto geo = screen->availableGeometry();
        move(geo.center() - rect().center());
    }
    buildUi();
    buildMenu();
    menuBar()->hide();
    updateStatusBar();
    refreshPackTabs();
}

void MainWindow::addNavItem(const QString& text, int standardIcon) {
    auto* item = new QListWidgetItem(text, nav_);
    item->setIcon(style()->standardIcon(static_cast<QStyle::StandardPixmap>(standardIcon)));
}

void MainWindow::buildUi() {
    auto* central = new QWidget(this);
    central->setObjectName(QStringLiteral("AppShell"));
    auto* shell = new QVBoxLayout(central);
    shell->setContentsMargins(10, 10, 10, 8);
    shell->setSpacing(8);
    auto* top = new ThemeLogoBar(central);
    topLogoBar_ = top;
    top->setObjectName(QStringLiteral("TopBar"));
    top->setFixedHeight(340);
    shell->addWidget(top);
    updateThemeLogo();
    auto* body = new QWidget(central);
    auto* layout = new QHBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    shell->addWidget(body, 1);

    auto* navFrame = new QFrame(central);
    navFrame->setObjectName(QStringLiteral("NavFrame"));
    navFrame->setFixedWidth(248);
    auto* navLay = new QVBoxLayout(navFrame);
    navLay->setContentsMargins(10, 10, 10, 12);
    navLay->setSpacing(4);

    auto* brand = new QLabel(tr2("FKGames\nPack Studio", "FKGames\nPack Studio"), navFrame);
    brand->setObjectName(QStringLiteral("NavBrand"));
    brand->setAlignment(Qt::AlignCenter);
    navLay->addWidget(brand);

    nav_ = new QListWidget(navFrame);
    nav_->setObjectName(QStringLiteral("NavList"));
    nav_->setIconSize(QSize(16, 16));
    addNavItem(msg("Genel Bakış"), QStyle::SP_DirHomeIcon);
    addNavItem(msg("Dosya Yöneticisi"), QStyle::SP_DirIcon);
    addNavItem(msg("Paket Analizi"), QStyle::SP_FileDialogContentsView);
    addNavItem(msg("Paket Aç"), QStyle::SP_DialogOpenButton);
    addNavItem(msg("Paket Oluştur"), QStyle::SP_FileDialogNewFolder);
    addNavItem(msg("Paket Dönüştür"), QStyle::SP_BrowserReload);
    addNavItem(msg("Şifreleme"), QStyle::SP_MessageBoxInformation);
    addNavItem(msg("Karşılaştır"), QStyle::SP_FileDialogDetailedView);
    addNavItem(msg("Toplu İşlemler"), QStyle::SP_FileDialogListView);
    addNavItem(msg("Ayarlar"), QStyle::SP_FileDialogInfoView);
    addNavItem(msg("İşlem Kayıtları"), QStyle::SP_FileIcon);
    const QStringList navTips = {
        QStringLiteral("Programın genel durumunu görüntüleyin ve sık kullanılan işlemlere hızlıca erişin."),
        QStringLiteral("Paket içindeki dosyaları görüntüleyin, ekleyin, silin, değiştirin, yeniden adlandırın ve yeni paket olarak kaydedin."),
        msg("Paket yapısını, teknik özelliklerini, dosya kayıtlarını ve desteklenen format bilgilerini inceleyin."),
        QStringLiteral("EIX/EPK paketlerini açın, içeriklerini görüntüleyin ve seçtiğiniz dosyaları veya tüm paketi dışarı çıkarın."),
        msg("Bir klasördeki dosyalardan yeni Metin2 EIX/EPK paketi oluşturun."),
        QStringLiteral("Desteklenen paket formatlarını FKGames özel paket formatına dönüştürün."),
        QStringLiteral("Paketlerin şifreleme ve koruma işlemlerini gerçekleştirin."),
        msg("İki paketi karşılaştırarak eklenen, silinen ve değiştirilen dosyaları bulun."),
        msg("Birden fazla paket üzerinde aynı işlemleri toplu olarak gerçekleştirin."),
        QStringLiteral("Program, profil ve işlem tercihlerini yönetin."),
        msg("Gerçekleştirilen işlemleri, uyarıları ve hata kayıtlarını görüntüleyin."),
    };
    for (int i = 0; i < navTips.size() && i < nav_->count(); ++i)
        nav_->item(i)->setToolTip(navTips[i]);
    nav_->setCurrentRow(0);
    new ui::NavMotion(nav_, nav_);
    navLay->addWidget(nav_, 1);

    auto* ver = new QLabel(tr2("FKGames Pack Studio\nProfesyonel Paket Araçları", "FKGames Pack Studio\nProfessional Pack Tools"), navFrame);
    ver->setObjectName(QStringLiteral("BrandSub"));
    ver->setAlignment(Qt::AlignCenter);
    navLay->addWidget(ver);
    layout->addWidget(navFrame);

    auto* content = new QWidget(central);
    auto* contentLay = new QVBoxLayout(content);
    contentLay->setContentsMargins(0, 0, 0, 0);
    contentLay->setSpacing(0);

    auto* header = new QFrame(content);
    header->setObjectName(QStringLiteral("PageHeader"));
    auto* headerLay = new QHBoxLayout(header);
    headerLay->setContentsMargins(18, 10, 18, 10);
    pageTitle_ = new QLabel(msg("Genel Bakış"), header);
    pageTitle_->setObjectName(QStringLiteral("HeaderTitle"));
    auto* ready = new QLabel(QStringLiteral("●  Hazır"), header);
    ready->setObjectName(QStringLiteral("ReadyDot"));
    auto* helpBtn = new QPushButton(QStringLiteral("❓  Yardım"), header);
    helpBtn->setObjectName(QStringLiteral("HeaderButton"));
    auto* discordBtn = new QPushButton(header);
    discordBtn->setObjectName(QStringLiteral("DiscordButton"));
    discordBtn->setText(QString());
    discordBtn->setIcon(QIcon(QStringLiteral(":/brand/discord.png")));
    discordBtn->setIconSize(QSize(28, 28));
    discordBtn->setFixedSize(42, 42);
    discordBtn->setCursor(Qt::PointingHandCursor);
    discordBtn->setToolTip(QStringLiteral("Discord: FKGamesOfficial"));
    discordBtn->setAccessibleName(QStringLiteral("Discord: FKGamesOfficial"));
    connect(discordBtn, &QPushButton::clicked, this, []() {
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://discord.gg/wsTXZMfReQ")));
    });
    auto* lang = new QComboBox(header);
    lang->addItem(QIcon(QStringLiteral(":/brand/flag-tr.png")), QStringLiteral("Türkçe"), QStringLiteral("tr"));
    lang->addItem(QIcon(QStringLiteral(":/brand/flag-en-combo.png")), QStringLiteral("English"), QStringLiteral("en"));
    lang->setIconSize(QSize(22, 15));
    lang->setObjectName(QStringLiteral("HeaderButton"));
    QSettings prefs(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    const QString savedLang = prefs.value(QStringLiteral("language"), QStringLiteral("tr")).toString();
    const int langIndex = lang->findData(savedLang);
    if (langIndex >= 0) lang->setCurrentIndex(langIndex);
    connect(lang, &QComboBox::currentIndexChanged, this, [this, lang](int) {
        QSettings s(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
        s.setValue(QStringLiteral("language"), lang->currentData().toString());
        applyLanguage(lang->currentData().toString());
        QMessageBox::information(this, QStringLiteral("FKGames Pack Studio"),
            tr2("Dil kaydedildi: %1", "Language saved: %1").arg(lang->currentText()));
    });
    applyLanguage(savedLang);
    headerLay->addWidget(pageTitle_);
    headerLay->addStretch();
    headerLay->addWidget(ready);
    headerLay->addWidget(lang);
    auto* themeBox = new QComboBox(header);
    themeBox->setObjectName(QStringLiteral("ThemeBox"));
    themeBox->setMinimumWidth(180);
    for (const auto& th : ui::themes()) themeBox->addItem(th.nameEn, th.id);
    const int savedThemeIndex = themeBox->findData(ui::currentThemeId());
    if (savedThemeIndex >= 0) themeBox->setCurrentIndex(savedThemeIndex);
    connect(themeBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, themeBox](int) {
        const QString requestedThemeId = themeBox->currentData().toString();
        const QString requestedThemeName = themeBox->currentText();
        const QString activeThemeId = ui::currentThemeId();

        // Choosing an item is only a preview of the request: restore the
        // committed selection immediately and do not apply or persist anything.
        const QSignalBlocker blocker(themeBox);
        const int activeIndex = themeBox->findData(activeThemeId);
        if (activeIndex >= 0)
            themeBox->setCurrentIndex(activeIndex);

        if (requestedThemeId.isEmpty() || requestedThemeId == activeThemeId)
            return;

        QMessageBox confirmation(
            QMessageBox::Question,
            QStringLiteral("FKGames Pack Studio"),
            tr2("Tema seçildi: %1\nYeniden başlatılacaktır, onaylıyor musun?",
                "Theme selected: %1\nThe application will restart. Do you want to continue?")
                .arg(requestedThemeName),
            QMessageBox::Yes | QMessageBox::No,
            this);
        confirmation.setButtonText(QMessageBox::Yes, tr2("Evet", "Yes"));
        confirmation.setButtonText(QMessageBox::No, tr2("Hayır", "No"));
        confirmation.setDefaultButton(QMessageBox::No);
        const auto answer = confirmation.exec();

        // No (or closing the dialog) leaves the current theme and saved
        // preference completely untouched.
        if (answer != QMessageBox::Yes)
            return;

        QSettings settings(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
        settings.setValue(QStringLiteral("theme"), requestedThemeId);
        if (QProcess::startDetached(QCoreApplication::applicationFilePath(), {})) {
            QCoreApplication::quit();
            return;
        }

        // If restarting fails, roll back the preference as well.
        settings.setValue(QStringLiteral("theme"), activeThemeId);
        QMessageBox::warning(
            this, QStringLiteral("FKGames Pack Studio"),
            tr2("Uygulama yeniden başlatılamadı. Önceki tema korundu.",
                "The application could not be restarted. The previous theme was kept."));
    });
    headerLay->addWidget(themeBox);
    headerLay->addWidget(helpBtn);
    headerLay->addWidget(discordBtn);
    contentLay->addWidget(header);
    connect(helpBtn, &QPushButton::clicked, this, [this]() {
        auto* dlg = new HelpCenter(HelpCenter::Guide, this);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        dlg->open();
    });

    tabBar_ = new QWidget(content);
    tabBar_->setObjectName(QStringLiteral("PackTabBar"));
    tabLayout_ = new QHBoxLayout(tabBar_);
    tabLayout_->setContentsMargins(10, 6, 10, 6);
    tabLayout_->setSpacing(6);
    closeAllBtn_ = new QPushButton(QStringLiteral("Tüm Paketleri Kapat"), tabBar_);
    closeAllBtn_->setObjectName(QStringLiteral("SecondaryButton"));
    closeAllBtn_->setEnabled(false);
    connect(closeAllBtn_, &QPushButton::clicked, this, &MainWindow::onCloseAllPacks);
    contentLay->addWidget(tabBar_);

    stack_ = new QStackedWidget(content);
    dashboard_ = new ui::DashboardPage(stack_);
    stack_->addWidget(dashboard_);
    stack_->addWidget(new ui::PackExplorerPage(stack_));
    stack_->addWidget(new ui::AnalysisPage(stack_));
    stack_->addWidget(new ui::UnpackPage(stack_));
    stack_->addWidget(new ui::PackCreatePage(stack_));
    stack_->addWidget(new ui::ConvertPage(stack_));
    stack_->addWidget(new ui::SecurityPage(stack_));
    stack_->addWidget(new ui::ComparePage(stack_));
    stack_->addWidget(new ui::BatchPage(stack_));
    settings_ = new ui::SettingsPage(stack_);
    stack_->addWidget(settings_);
    logPage_ = new ui::LogPage(stack_);
    applyLanguage(prefs.value(QStringLiteral("language"), QStringLiteral("tr")).toString());
    stack_->addWidget(logPage_);
    contentLay->addWidget(stack_, 1);
    layout->addWidget(content, 1);
    auto* foot = new QLabel(QStringLiteral("FKGames Pack Studio  //  v%1").arg(QCoreApplication::applicationVersion()), central);
    foot->setObjectName(QStringLiteral("EditionLabel"));
    foot->setAlignment(Qt::AlignRight);
    shell->addWidget(foot);
    setCentralWidget(central);

    statusProfile_ = new QLabel(this);
    statusBar()->addWidget(statusProfile_, 1);
    statusBar()->showMessage(tr2("Hazır", "Ready"));

    connect(nav_, &QListWidget::currentRowChanged, this, &MainWindow::onNavChanged);
    connect(dashboard_, &ui::DashboardPage::requestNavigate, this,
            [this](int idx) { nav_->setCurrentRow(idx); });
    connect(settings_, &ui::SettingsPage::profilesChanged, this, [this]() {
        dashboard_->refresh();
        updateStatusBar();
    });
}


void MainWindow::applyLanguage(const QString& code) {
    const bool en = code == QStringLiteral("en");
    setEnglishCore(en);
    if (auto* ready = findChild<QLabel*>(QStringLiteral("ReadyDot")))
        ready->setText(en ? QStringLiteral("●  Ready") : QStringLiteral("●  Hazır"));
    if (auto* helpBtn = findChild<QPushButton*>(QStringLiteral("HeaderButton"))) {
        // first HeaderButton is help
    }
    const auto helps = findChildren<QPushButton*>(QStringLiteral("HeaderButton"));
    if (!helps.isEmpty()) helps.first()->setText(en ? QStringLiteral("❓  Help") : QStringLiteral("❓  Yardım"));
    const QStringList nav = en
        ? QStringList{QStringLiteral("Overview"), QStringLiteral("File Manager"),
                      QStringLiteral("Pack Analysis"), QStringLiteral("Unpack"),
                      QStringLiteral("Create Pack"), QStringLiteral("Convert"),
                      QStringLiteral("Encryption"), QStringLiteral("Compare"),
                      QStringLiteral("Batch"), QStringLiteral("Settings"),
                      QStringLiteral("Logs")}
        : QStringList{msg("Genel Bakış"), msg("Dosya Yöneticisi"),
                      msg("Paket Analizi"), msg("Paket Aç"),
                      msg("Paket Oluştur"), msg("Paket Dönüştür"),
                      msg("Şifreleme"), msg("Karşılaştır"),
                      msg("Toplu İşlemler"), msg("Ayarlar"),
                      msg("İşlem Kayıtları")};
    for (int i = 0; i < nav.size() && i < nav_->count(); ++i)
        nav_->item(i)->setText(nav[i]);
    const QStringList subs = en
        ? QStringList{
            QStringLiteral("View status and open common actions."),
            QStringLiteral("View, add, remove, replace and rename files, then save a new pack."),
            QStringLiteral("Inspect pack structure, records and supported format information."),
            QStringLiteral("Open EIX/EPK or .fkgames, list files and extract selected or all."),
            QStringLiteral("Create a Type 2 EIX/EPK pair or a single .fkgames from a folder."),
            QStringLiteral("Convert a supported pack to the FKGames format."),
            QStringLiteral("Encryption is not implemented. AES is not available."),
            QStringLiteral("Compare two packs of the same format and list added, removed and changed files."),
            QStringLiteral("Extract every EIX/EPK and .fkgames pack in a folder."),
            QStringLiteral("Manage profiles and folder preferences."),
            QStringLiteral("View operation, warning and error logs.")}
        : QStringList{
            QStringLiteral("Programın genel durumunu görüntüleyin ve sık kullanılan işlemlere hızlıca erişin."),
            QStringLiteral("Paket içindeki dosyaları görüntüleyin, ekleyin, silin, değiştirin, yeniden adlandırın ve yeni paket olarak kaydedin."),
            msg("Paket yapısını, teknik özelliklerini, dosya kayıtlarını ve desteklenen format bilgilerini inceleyin."),
            QStringLiteral("EIX/EPK veya .fkgames paketlerini açın, içeriklerini görüntüleyin ve seçtiğiniz dosyaları veya tüm paketi dışarı çıkarın."),
            QStringLiteral("Bir klasörden Type 2 EIX/EPK çifti veya tek .fkgames paketi oluşturun."),
            QStringLiteral("Desteklenen paket formatlarını FKGames özel paket formatına dönüştürün."),
            QStringLiteral("Şifreleme uygulanmadı. AES kullanılamaz."),
            QStringLiteral("Aynı formattaki iki paketi karşılaştırın. Eklenen, silinen ve değişen dosyaları görün."),
            QStringLiteral("Klasördeki EIX/EPK ve .fkgames paketlerinin tamamını çıkarın."),
            QStringLiteral("Program, profil ve işlem tercihlerini yönetin."),
            msg("Gerçekleştirilen işlemleri, uyarıları ve hata kayıtlarını görüntüleyin.")};
    if (stack_) {
        for (int i = 0; i < stack_->count(); ++i) {
            if (auto* page = stack_->widget(i)) {
                QMetaObject::invokeMethod(page, "retranslate", Qt::DirectConnection);
            }
        }
        for (int i = 0; i < stack_->count() && i < subs.size(); ++i) {
            auto* page = stack_->widget(i);
            if (!page) continue;
            if (auto* title = page->findChild<QLabel*>(QStringLiteral("PageTitle")))
                title->setText(nav[i]);
            if (auto* sub = page->findChild<QLabel*>(QStringLiteral("PageSubtitle")))
                sub->setText(subs[i]);
        }
    }
    if (auto* themeBox = findChild<QComboBox*>(QStringLiteral("ThemeBox"))) {
        const QString selectedTheme = themeBox->currentData().toString();
        themeBox->blockSignals(true);
        for (int i = 0; i < ui::themes().size() && i < themeBox->count(); ++i) {
            const auto& theme = ui::themes().at(i);
            themeBox->setItemText(i, en ? theme.nameEn : theme.nameTr);
        }
        const int selectedIndex = themeBox->findData(selectedTheme);
        if (selectedIndex >= 0) themeBox->setCurrentIndex(selectedIndex);
        themeBox->blockSignals(false);
    }
    if (pageTitle_) {
        const int row = nav_->currentRow();
        if (row >= 0 && row < nav.size()) pageTitle_->setText(nav[row]);
    }
    menuBar()->clear();
    buildMenu();
    statusBar()->showMessage(en ? QStringLiteral("Ready") : QStringLiteral("Hazır"));
    updateThemeLogo();
    if (auto* brand = findChild<QLabel*>(QStringLiteral("BrandSub")))
        brand->setText(en
            ? QStringLiteral("FKGames Pack Studio\nProfessional Pack Tools")
            : QStringLiteral("FKGames Pack Studio\nProfesyonel Paket Araçları"));
}


int MainWindow::topBarWidth() const {
    auto* top = findChild<QFrame*>(QStringLiteral("TopBar"));
    if (top && top->width() > 20) return top->width();
    return qMax(960, width() - 20);
}

void MainWindow::updateThemeLogo() {
    auto* mark = topLogoBar_;
    if (!mark) return;
    QString id = ui::currentThemeId();
    if (id.isEmpty()) id = QStringLiteral("obsidian");
    QPixmap src(QStringLiteral(":/brand/logo-%1.png").arg(id));
    if (src.isNull()) src.load(QStringLiteral(":/brand/logo-obsidian.png"));
    if (src.isNull()) return;
    mark->setSource(src);
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    updateThemeLogo();
}

void MainWindow::buildMenu() {
    QSettings prefs(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    const bool en = prefs.value(QStringLiteral("language")).toString() == QStringLiteral("en");
    auto* fileMenu = menuBar()->addMenu(en ? QStringLiteral("File") : QStringLiteral("Dosya"));
    fileMenu->addAction(en ? QStringLiteral("Settings") : msg("Ayarlar"), this, [this]() { nav_->setCurrentRow(9); });
    fileMenu->addSeparator();
    fileMenu->addAction(en ? QStringLiteral("Exit") : QStringLiteral("Çıkış"), this, &QWidget::close);

    auto* ops = menuBar()->addMenu(en ? QStringLiteral("Actions") : QStringLiteral("İşlemler"));
    ops->addAction(en ? QStringLiteral("Pack Analysis") : msg("Paket Analizi"), this, [this]() { nav_->setCurrentRow(2); });
    ops->addAction(en ? QStringLiteral("Unpack") : msg("Paket Aç"), this, [this]() { nav_->setCurrentRow(3); });
    ops->addAction(en ? QStringLiteral("Create Pack") : msg("Paket Oluştur"), this, [this]() { nav_->setCurrentRow(4); });
    ops->addAction(en ? QStringLiteral("Convert") : msg("Paket Dönüştür"), this, [this]() { nav_->setCurrentRow(5); });

    auto* tools = menuBar()->addMenu(en ? QStringLiteral("Tools") : QStringLiteral("Araçlar"));
    tools->addAction(en ? QStringLiteral("Compare") : msg("Karşılaştır"), this, [this]() { nav_->setCurrentRow(7); });
    tools->addAction(en ? QStringLiteral("Encryption") : msg("Şifreleme"), this, [this]() { nav_->setCurrentRow(6); });
    tools->addAction(en ? QStringLiteral("Batch") : msg("Toplu İşlemler"), this, [this]() { nav_->setCurrentRow(8); });

    auto* help = menuBar()->addMenu(en ? QStringLiteral("❓  Help") : QStringLiteral("❓  Yardım"));
    help->addAction(tr2("Yardım Merkezi", "Help Center"), this, [this]() {
        auto* dlg = new HelpCenter(HelpCenter::Welcome, this);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        dlg->open();
    });
    help->addAction(tr2("Kayıtlar", "Logs"), this, [this]() {
        if (nav_) nav_->setCurrentRow(nav_->count() - 1);
    });
}

void MainWindow::refreshPackTabs() {
    while (QLayoutItem* item = tabLayout_->takeAt(0)) {
        if (item->widget() && item->widget() != closeAllBtn_) {
            item->widget()->deleteLater();
        }
        delete item;
    }
    const auto& sessions = PackSessionManager::instance().sessions();
    if (sessions.empty()) {
        tabBar_->hide();
        return;
    }
    tabBar_->show();
    for (const auto& s : sessions) {
        auto* chip = new QPushButton(
            QString::fromStdString(s.displayName) + QStringLiteral("  ×"), tabBar_);
        chip->setObjectName(QStringLiteral("PackTab"));
        const QString id = QString::fromStdString(s.id);
        connect(chip, &QPushButton::clicked, this, [this, id]() { onCloseSession(id); });
        tabLayout_->addWidget(chip);
    }
    tabLayout_->addStretch();
    tabLayout_->addWidget(closeAllBtn_);
    closeAllBtn_->setEnabled(true);
}

void MainWindow::onCloseSession(const QString& id) {
    auto& mgr = PackSessionManager::instance();
    if (!mgr.hasOpen()) {
        refreshPackTabs();
        return;
    }
    bool dirty = false;
    for (const auto& s : mgr.sessions()) {
        if (QString::fromStdString(s.id) == id && s.dirty) dirty = true;
    }
    if (dirty) {
        const auto answer = QMessageBox::question(
            this, QStringLiteral("Kaydedilmemiş değişiklik"),
            QStringLiteral("Bu pakette kaydedilmemiş değişiklik var."),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        if (answer == QMessageBox::Cancel) return;
        if (answer == QMessageBox::Save) {
            QMessageBox::information(
                this, msg("Kaydet"),
                QStringLiteral("Kaydetme motoru henüz yok. Kapatma yapılmadı."));
            return;
        }
    }
    auto r = mgr.closeCurrent();
    if (!r) {
        QMessageBox::warning(this, QStringLiteral("Paket Kapat"),
                             QString::fromStdString(r.error().message));
    }
    refreshPackTabs();
}

void MainWindow::onCloseAllPacks() {
    auto& mgr = PackSessionManager::instance();
    if (!mgr.hasOpen()) {
        refreshPackTabs();
        return;
    }
    if (mgr.hasUnsaved()) {
        const auto answer = QMessageBox::question(
            this, QStringLiteral("Kaydedilmemiş değişiklik"),
            QStringLiteral("Bir veya daha fazla pakette kaydedilmemiş değişiklik var."),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        if (answer == QMessageBox::Cancel) return;
        if (answer == QMessageBox::Save) {
            QMessageBox::information(
                this, msg("Kaydet"),
                QStringLiteral("Kaydetme motoru henüz yok. Kapatma yapılmadı."));
            return;
        }
    }
    auto r = mgr.closeAll();
    if (!r) {
        QMessageBox::warning(this, QStringLiteral("Tüm Paketleri Kapat"),
                             QString::fromStdString(r.error().message));
    }
    refreshPackTabs();
}

void MainWindow::onNavChanged(int row) {
    if (row >= 0 && row < stack_->count()) {
        stack_->setCurrentIndex(row);
        if (pageTitle_) pageTitle_->setText(nav_->item(row)->text());
        if (row == 0) dashboard_->refresh();
    }
}

void MainWindow::updateStatusBar() {
    const auto* p = ProfileManager::instance().active();
    if (p) {
        statusProfile_->setText(
            QStringLiteral("Profil: %1    |    Paket klasörü: %2")
                .arg(QString::fromStdString(p->displayName),
                     QString::fromStdString(p->packDirectory.string())));
    } else {
        statusProfile_->setText(QStringLiteral("Aktif profil yok"));
    }
}

} // namespace fkgames
