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
#include <QLabel>
#include <QListWidget>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QSize>
#include <QStatusBar>
#include <QStackedWidget>
#include <QStyle>
#include <QVBoxLayout>

namespace fkgames {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("FKGames Pack Studio v2.2.0"));
    setWindowIcon(QIcon(QStringLiteral(":/brand/logo-256.png")));
    resize(1440, 900);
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
    auto* layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto* navFrame = new QFrame(central);
    navFrame->setObjectName(QStringLiteral("NavFrame"));
    navFrame->setFixedWidth(248);
    auto* navLay = new QVBoxLayout(navFrame);
    navLay->setContentsMargins(10, 10, 10, 12);
    navLay->setSpacing(4);

    auto* logo = new QLabel(navFrame);
    logo->setPixmap(QIcon(QStringLiteral(":/brand/logo-256.png")).pixmap(196, 196));
    logo->setAlignment(Qt::AlignCenter);
    logo->setFixedHeight(200);
    navLay->addWidget(logo);

    nav_ = new QListWidget(navFrame);
    nav_->setObjectName(QStringLiteral("NavList"));
    nav_->setIconSize(QSize(16, 16));
    addNavItem(QStringLiteral("Genel Bakış"), QStyle::SP_DirHomeIcon);
    addNavItem(QStringLiteral("Dosya Yöneticisi"), QStyle::SP_DirIcon);
    addNavItem(QStringLiteral("Paket Analizi"), QStyle::SP_FileDialogContentsView);
    addNavItem(QStringLiteral("Paket Aç"), QStyle::SP_DialogOpenButton);
    addNavItem(QStringLiteral("Paket Oluştur"), QStyle::SP_FileDialogNewFolder);
    addNavItem(QStringLiteral("Paket Dönüştür"), QStyle::SP_BrowserReload);
    addNavItem(QStringLiteral("Şifreleme"), QStyle::SP_MessageBoxInformation);
    addNavItem(QStringLiteral("Karşılaştır"), QStyle::SP_FileDialogDetailedView);
    addNavItem(QStringLiteral("Toplu İşlemler"), QStyle::SP_FileDialogListView);
    addNavItem(QStringLiteral("Ayarlar"), QStyle::SP_FileDialogInfoView);
    addNavItem(QStringLiteral("İşlem Kayıtları"), QStyle::SP_FileIcon);
    const QStringList navTips = {
        QStringLiteral("Programın genel durumunu görüntüleyin ve sık kullanılan işlemlere hızlıca erişin."),
        QStringLiteral("Paket içindeki dosyaları görüntüleyin, ekleyin, silin, değiştirin, yeniden adlandırın ve yeni paket olarak kaydedin."),
        QStringLiteral("Paket yapısını, teknik özelliklerini, dosya kayıtlarını ve desteklenen format bilgilerini inceleyin."),
        QStringLiteral("EIX/EPK paketlerini açın, içeriklerini görüntüleyin ve seçtiğiniz dosyaları veya tüm paketi dışarı çıkarın."),
        QStringLiteral("Bir klasördeki dosyalardan yeni Metin2 EIX/EPK paketi oluşturun."),
        QStringLiteral("Desteklenen paket formatlarını FKGames özel paket formatına dönüştürün."),
        QStringLiteral("Paketlerin şifreleme ve koruma işlemlerini gerçekleştirin."),
        QStringLiteral("İki paketi karşılaştırarak eklenen, silinen ve değiştirilen dosyaları bulun."),
        QStringLiteral("Birden fazla paket üzerinde aynı işlemleri toplu olarak gerçekleştirin."),
        QStringLiteral("Program, profil ve işlem tercihlerini yönetin."),
        QStringLiteral("Gerçekleştirilen işlemleri, uyarıları ve hata kayıtlarını görüntüleyin."),
    };
    for (int i = 0; i < navTips.size() && i < nav_->count(); ++i)
        nav_->item(i)->setToolTip(navTips[i]);
    nav_->setCurrentRow(0);
    navLay->addWidget(nav_, 1);

    auto* ver = new QLabel(QStringLiteral("FKGames Pack Studio\nProfesyonel Paket Araçları"), navFrame);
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
    pageTitle_ = new QLabel(QStringLiteral("Genel Bakış"), header);
    pageTitle_->setObjectName(QStringLiteral("HeaderTitle"));
    auto* ready = new QLabel(QStringLiteral("●  Hazır"), header);
    ready->setObjectName(QStringLiteral("ReadyDot"));
    auto* helpBtn = new QPushButton(QStringLiteral("Yardım"), header);
    helpBtn->setObjectName(QStringLiteral("HeaderButton"));
    auto* lang = new QComboBox(header);
    lang->addItem(QStringLiteral("Türkçe"), QStringLiteral("tr"));
    lang->addItem(QStringLiteral("English"), QStringLiteral("en"));
    lang->setObjectName(QStringLiteral("HeaderButton"));
    headerLay->addWidget(pageTitle_);
    headerLay->addStretch();
    headerLay->addWidget(ready);
    headerLay->addWidget(lang);
    headerLay->addWidget(helpBtn);
    contentLay->addWidget(header);
    connect(helpBtn, &QPushButton::clicked, this, [this]() {
        QMessageBox::information(
            this, QStringLiteral("FKGames Pack Studio"),
            QStringLiteral("FKGames Pack Studio v2.2.0\n"
                           "Type 2 EIX/EPK hazır.\n"
                           ".fkgames v1 dönüştürme hazır. AES ve istemci okuma yok."));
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
    stack_->addWidget(logPage_);
    contentLay->addWidget(stack_, 1);
    layout->addWidget(content, 1);
    setCentralWidget(central);

    statusProfile_ = new QLabel(this);
    statusBar()->addWidget(statusProfile_, 1);
    statusBar()->showMessage(QStringLiteral("Hazır"));

    connect(nav_, &QListWidget::currentRowChanged, this, &MainWindow::onNavChanged);
    connect(dashboard_, &ui::DashboardPage::requestNavigate, this,
            [this](int idx) { nav_->setCurrentRow(idx); });
    connect(settings_, &ui::SettingsPage::profilesChanged, this, [this]() {
        dashboard_->refresh();
        updateStatusBar();
    });
}

void MainWindow::buildMenu() {
    auto* fileMenu = menuBar()->addMenu(QStringLiteral("Dosya"));
    fileMenu->addAction(QStringLiteral("Ayarlar"), this, [this]() { nav_->setCurrentRow(9); });
    fileMenu->addSeparator();
    fileMenu->addAction(QStringLiteral("Çıkış"), this, &QWidget::close);

    auto* ops = menuBar()->addMenu(QStringLiteral("İşlemler"));
    ops->addAction(QStringLiteral("Paket Analizi"), this, [this]() { nav_->setCurrentRow(2); });
    ops->addAction(QStringLiteral("Paket Aç"), this, [this]() { nav_->setCurrentRow(3); });
    ops->addAction(QStringLiteral("Paket Oluştur"), this, [this]() { nav_->setCurrentRow(4); });
    ops->addAction(QStringLiteral("Paket Dönüştür"), this, [this]() { nav_->setCurrentRow(5); });

    auto* tools = menuBar()->addMenu(QStringLiteral("Araçlar"));
    tools->addAction(QStringLiteral("Karşılaştır"), this, [this]() { nav_->setCurrentRow(7); });
    tools->addAction(QStringLiteral("Şifreleme"), this, [this]() { nav_->setCurrentRow(6); });
    tools->addAction(QStringLiteral("Toplu İşlemler"), this, [this]() { nav_->setCurrentRow(8); });

    auto* help = menuBar()->addMenu(QStringLiteral("Yardım"));
    help->addAction(QStringLiteral("Discord: FKGamesOfficial"), this, []() {
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://discord.gg/wsTXZMfReQ")));
    });
    help->addAction(QStringLiteral("Hakkında"), this, [this]() {
        QMessageBox::information(
            this, QStringLiteral("FKGames Pack Studio"),
            QStringLiteral("FKGames Pack Studio v2.2.0\nSalt okunur analiz hazır.\n"
                           "Type 2 EIX/EPK ve .fkgames v1 hazır. AES ve istemci okuma yok."));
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
                this, QStringLiteral("Kaydet"),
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
                this, QStringLiteral("Kaydet"),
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
