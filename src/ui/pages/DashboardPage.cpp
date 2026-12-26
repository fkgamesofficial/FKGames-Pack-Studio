#include "ui/I18n.h"
#include "ui/Theme.h"
#include "ui/Messages.h"
#include "ui/pages/DashboardPage.h"

#include "engine/PackSession.h"
#include "profile/ProjectProfile.h"
#include "util/Logger.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPixmap>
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
    auto* banner = new QLabel(this);
    banner->setObjectName(QStringLiteral("ThemeBanner"));
    banner->setFixedHeight(160);
    banner->setScaledContents(true);
    banner->setPixmap(QPixmap(QStringLiteral(":/brand/banner-") + currentThemeId() + QStringLiteral(".jpg")));
    root->addWidget(banner);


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
    profileHint_ = new QLabel(tr2("Aktif profiliniz", "Active profile"), this);
    profileHint_->setObjectName(QStringLiteral("ProfileHint"));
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
                                tr2(a.title, a.title), tr2(a.hint, a.hint));
        card->setObjectName(QStringLiteral("DashCard_%1").arg(a.page));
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
    auto* statusTitle = new QLabel(tr2("Sistem Durumu", "System status"), this);
    statusTitle->setObjectName(QStringLiteral("StatusTitle"));
    statusTitle->setObjectName(QStringLiteral("SectionTitle"));
    statusLay->addWidget(statusTitle);
    auto* ready = new QLabel(tr2("Type 2\nhazır", "Type 2\nready"), this);
    ready->setObjectName(QStringLiteral("ReadyBadge"));
    ready->setObjectName(QStringLiteral("ReadyBadge"));
    statusLay->addWidget(ready);
    auto* ver = new QLabel(tr2("Uygulama Sürümü    v3.0.0", "Application version    v3.0.0"), this);
    ver->setObjectName(QStringLiteral("VerLabel"));
    statusLay->addWidget(ver);
    auto* fk = new QLabel(tr2(".fkgames v1 dönüştürme hazır. AES yok", ".fkgames v1 ready. AES not available"), this);
    fk->setObjectName(QStringLiteral("FkLabel"));
    statusLay->addWidget(fk);
    auto* qt = new QLabel(tr2("Qt Sürümü          6.12.1", "Qt version         6.12.1"), this);
    qt->setObjectName(QStringLiteral("QtLabel"));
    statusLay->addWidget(qt);
    auto* plat = new QLabel(QStringLiteral("Platform           Windows 11 (x64)"), this);
    plat->setObjectName(QStringLiteral("PlatLabel"));
    statusLay->addWidget(plat);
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

void DashboardPage::retranslate() {
    if (auto* banner = findChild<QLabel*>(QStringLiteral("ThemeBanner")))
        banner->setPixmap(QPixmap(QStringLiteral(":/brand/banner-") + currentThemeId() + QStringLiteral(".jpg")));
    if (auto* title = findChild<QLabel*>(QStringLiteral("PageTitle")))
        title->setText(tr2("Genel Bakış", "Overview"));
    if (auto* sub = findChild<QLabel*>(QStringLiteral("PageSubtitle")))
        sub->setText(tr2("Programın genel durumunu görüntüleyin ve sık kullanılan işlemlere hızlıca erişin.",
                         "View status and open common actions."));
    if (auto* h = findChild<QLabel*>(QStringLiteral("ProfileHint")))
        h->setText(tr2("Aktif profiliniz", "Active profile"));
    if (auto* s = findChild<QLabel*>(QStringLiteral("StatusTitle")))
        s->setText(tr2("Sistem Durumu", "System status"));
    if (auto* r = findChild<QLabel*>(QStringLiteral("ReadyBadge")))
        r->setText(tr2("Type 2\nhazır", "Type 2\nready"));
    if (auto* v = findChild<QLabel*>(QStringLiteral("VerLabel")))
        v->setText(tr2("Uygulama Sürümü    v3.0.0", "Application version    v3.0.0"));
    if (auto* f = findChild<QLabel*>(QStringLiteral("FkLabel")))
        f->setText(tr2(".fkgames v1 dönüştürme hazır. AES yok", ".fkgames v1 ready. AES not available"));
    if (auto* q = findChild<QLabel*>(QStringLiteral("QtLabel")))
        q->setText(tr2("Qt Sürümü          6.12.1", "Qt version         6.12.1"));
    const struct { int page; const char* title; const char* titleEn; const char* hint; const char* hintEn; } cards[] = {
        {3, "Paket Aç", "Unpack", "Bir paket dosyası açın", "Open a pack file"},
        {4, "Paket Oluştur", "Create Pack", "Yeni paket oluşturun", "Create a new pack"},
        {5, "Paket Dönüştür", "Convert", ".fkgames v1, istemci yok", ".fkgames v1, no client"},
        {7, "Karşılaştır", "Compare", "Paketleri karşılaştırın", "Compare packs"},
        {6, "Şifreleme", "Encryption", "Henüz uygulanmadı", "Not implemented"},
    };
    for (const auto& c : cards) {
        if (auto* b = findChild<QPushButton*>(QStringLiteral("DashCard_%1").arg(c.page)))
            b->setText(tr2(c.title, c.titleEn) + QStringLiteral("\n") + tr2(c.hint, c.hintEn));
    }
    if (auto* b = findChild<QPushButton*>(QStringLiteral("SecondaryButton")))
        b->setText(tr2("Profil Ayarları", "Profile settings"));
}

} // namespace fkgames::ui
