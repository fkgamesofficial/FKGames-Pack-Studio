#include "ui/I18n.h"
#include "ui/Messages.h"
#include "ui/pages/DashboardPage.h"

#include "engine/PackSession.h"
#include "profile/ProjectProfile.h"
#include "util/Logger.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

namespace fkgames::ui {

static QPushButton* actionCard(QWidget* parent, const QString& iconPath,
                               const QString& title, const QString& hint) {
    auto* btn = new QPushButton(parent);
    btn->setObjectName(QStringLiteral("DashCard"));
    btn->setMinimumHeight(168);
    btn->setIcon(QIcon(iconPath));
    btn->setIconSize(QSize(72, 72));
    btn->setText(title + QStringLiteral("\n") + hint);
    btn->setToolTip(hint);
    return btn;
}

DashboardPage::DashboardPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 14, 18, 14);
    root->setSpacing(12);

    auto* pageTitle = new QLabel(msg("Genel Bakış"), this);
    pageTitle->setObjectName(QStringLiteral("PageTitle"));
    auto* pageSub = new QLabel(
        QStringLiteral("Programın genel durumunu görüntüleyin ve sık kullanılan işlemlere hızlıca erişin."),
        this);
    pageSub->setObjectName(QStringLiteral("PageSubtitle"));
    pageSub->setWordWrap(true);
    root->addWidget(pageTitle);
    root->addWidget(pageSub);

    auto* profileHead = new QLabel(msg("  Aktif Profil"), this);
    profileHead->setObjectName(QStringLiteral("SectionTitle"));
    root->addWidget(profileHead);

    auto* bar = new QFrame(this);
    bar->setObjectName(QStringLiteral("ProfileBar"));
    auto* barLay = new QHBoxLayout(bar);
    barLay->setContentsMargins(16, 12, 16, 12);
    barLay->setSpacing(16);

    auto* nameBox = new QVBoxLayout();
    profileName_ = new QLabel(this);
    profileName_->setObjectName(QStringLiteral("ProfileName"));
    profileHint_ = new QLabel(QStringLiteral("Aktif profiliniz"), this);
    profileHint_->setObjectName(QStringLiteral("PageSubtitle"));
    nameBox->addWidget(profileName_);
    nameBox->addWidget(profileHint_);
    barLay->addLayout(nameBox, 1);

    auto* dirBox = new QVBoxLayout();
    auto* dirTitle = new QLabel(msg("Paket Klasörü"), this);
    dirTitle->setObjectName(QStringLiteral("PageSubtitle"));
    packDir_ = new QLabel(this);
    dirBox->addWidget(dirTitle);
    dirBox->addWidget(packDir_);
    barLay->addLayout(dirBox, 2);

    auto* countBox = new QVBoxLayout();
    auto* countTitle = new QLabel(msg("Kayıtlı Profil"), this);
    countTitle->setObjectName(QStringLiteral("PageSubtitle"));
    profileCount_ = new QLabel(this);
    countBox->addWidget(countTitle);
    countBox->addWidget(profileCount_);
    barLay->addLayout(countBox, 1);

    auto* settingsBtn = new QPushButton(msg("Profil Ayarları"), this);
    settingsBtn->setObjectName(QStringLiteral("SecondaryButton"));
    connect(settingsBtn, &QPushButton::clicked, this, [this]() { emit requestNavigate(9); });
    barLay->addWidget(settingsBtn);
    root->addWidget(bar);

    auto* quickHead = new QLabel(msg("  Hızlı İşlemler"), this);
    quickHead->setObjectName(QStringLiteral("SectionTitle"));
    root->addWidget(quickHead);

    auto* cards = new QHBoxLayout();
    cards->setSpacing(12);
    const struct {
        const char* icon;
        const char* title;
        const char* hint;
        int page;
        bool enabled;
    } actions[] = {
        {":/brand/card-open.png", "Paket Aç", "Bir paket dosyası açın", 3, true},
        {":/brand/card-create.png", "Paket Oluştur", "Yeni paket oluşturun", 4, true},
        {":/brand/card-convert.png", "Paket Dönüştür", ".fkgames v1, istemci yok", 5, true},
        {":/brand/card-compare.png", "Karşılaştır", "Paketleri karşılaştırın", 7, true},
        {":/brand/card-security.png", "Şifreleme", "Henüz uygulanmadı", 6, true},
    };
    for (const auto& a : actions) {
        auto* card = actionCard(this, QString::fromUtf8(a.icon),
                                QString::fromUtf8(a.title), QString::fromUtf8(a.hint));
        card->setEnabled(a.enabled);
        if (!a.enabled) card->setToolTip(QString::fromUtf8(a.hint) +
                                         QStringLiteral(""));
        const int page = a.page;
        connect(card, &QPushButton::clicked, this, [this, page]() { emit requestNavigate(page); });
        cards->addWidget(card, 1);
    }
    root->addLayout(cards);

    auto* bottom = new QHBoxLayout();
    bottom->setSpacing(12);

    auto* status = new QFrame(this);
    status->setObjectName(QStringLiteral("Panel"));
    auto* statusLay = new QVBoxLayout(status);
    auto* statusTitle = new QLabel(QStringLiteral("Sistem Durumu"), this);
    statusTitle->setObjectName(QStringLiteral("SectionTitle"));
    statusLay->addWidget(statusTitle);
    auto* ready = new QLabel(QStringLiteral("Type 2\nhazır"), this);
    ready->setObjectName(QStringLiteral("ReadyBadge"));
    statusLay->addWidget(ready);
    statusLay->addWidget(new QLabel(QStringLiteral("Uygulama Sürümü    v2.2.0"), this));
    statusLay->addWidget(new QLabel(QStringLiteral(".fkgames v1 dönüştürme hazır. AES yok"), this));
    statusLay->addWidget(new QLabel(QStringLiteral("Qt Sürümü          6.12.1"), this));
    statusLay->addWidget(new QLabel(QStringLiteral("Platform           Windows 11 (x64)"), this));
    statusDir_ = new QLabel(this);
    statusCount_ = new QLabel(this);
    statusLay->addWidget(statusDir_);
    statusLay->addWidget(statusCount_);
    statusLay->addStretch();
    bottom->addWidget(status, 1);

    auto* recent = new QFrame(this);
    recent->setObjectName(QStringLiteral("Panel"));
    auto* recentLay = new QVBoxLayout(recent);
    auto* recentTitle = new QLabel(msg("Son İşlemler"), this);
    recentTitle->setObjectName(QStringLiteral("SectionTitle"));
    recentLay->addWidget(recentTitle);
    recentList_ = new QListWidget(this);
    recentLay->addWidget(recentList_);
    bottom->addWidget(recent, 1);

    root->addLayout(bottom, 1);
    refresh();
}

void DashboardPage::refresh() {
    const auto* prof = ProfileManager::instance().active();
    if (prof) {
        profileName_->setText(QString::fromStdString(prof->displayName));
        packDir_->setText(QString::fromStdString(prof->packDirectory.string()));
        statusDir_->setText(
            msg("Paket Klasörü      %1")
                .arg(QString::fromStdString(prof->packDirectory.string())));
    } else {
        profileName_->setText(QStringLiteral("(yok)"));
        packDir_->setText(msg("tanımlanmadı"));
        statusDir_->setText(msg("Paket Klasörü      tanımlanmadı"));
    }
    const auto count = ProfileManager::instance().profiles().size();
    profileCount_->setText(QStringLiteral("%1 profil").arg(count));
    statusCount_->setText(msg("Profil Sayısı      %1").arg(count));

    recentList_->clear();
    const auto logs = Logger::snapshot();
    if (logs.empty()) {
        recentList_->addItem(msg("Henüz işlem kaydı yok."));
    } else {
        const int start = logs.size() > 6 ? static_cast<int>(logs.size()) - 6 : 0;
        for (int i = static_cast<int>(logs.size()) - 1; i >= start; --i) {
            recentList_->addItem(
                QStringLiteral("[%1]  %2")
                    .arg(QString::fromStdString(logs[static_cast<size_t>(i)].timestamp),
                         QString::fromStdString(logs[static_cast<size_t>(i)].message)));
        }
    }
}

} // namespace fkgames::ui


void DashboardPage::retranslate() {
    if (auto* title = findChild<QLabel*>(QStringLiteral("PageTitle")))
        title->setText(tr2("Genel Bakış", "Overview"));
    if (auto* sub = findChild<QLabel*>(QStringLiteral("PageSubtitle")))
        sub->setText(tr2("Programın genel durumunu görüntüleyin ve sık kullanılan işlemlere hızlıca erişin.",
                         "View status and open common actions."));
}

