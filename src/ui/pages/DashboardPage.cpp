#include "ui/I18n.h"
#include "ui/Theme.h"
#include "ui/Messages.h"
#include "ui/pages/DashboardPage.h"

#include "engine/PackSession.h"
#include "profile/ProjectProfile.h"
#include "util/Logger.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>

namespace fkgames::ui {

static QPushButton* actionCard(QWidget* parent, const QString& iconPath,
                               const QString& title, const QString& hint) {
    auto* btn = new QPushButton(parent);
    btn->setObjectName(QStringLiteral("DashCard"));
    btn->setMinimumHeight(168);
    btn->setIcon(QIcon(iconPath));
    btn->setIconSize(QSize(64, 64));
    btn->setText(title + QStringLiteral("\n") + hint);
    btn->setToolTip(hint);
    return btn;
}

DashboardPage::DashboardPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 14, 16, 14);
    root->setSpacing(12);

    auto* hero = new QFrame(this);
    hero->setObjectName(QStringLiteral("HeroFrame"));
    hero->setMinimumHeight(230);
    auto* heroLay = new QGridLayout(hero);
    heroLay->setContentsMargins(0, 0, 0, 0);
    auto* banner = new QLabel(hero);
    banner->setObjectName(QStringLiteral("ThemeBanner"));
    banner->setScaledContents(true);
    banner->setMinimumHeight(230);
    banner->setPixmap(QPixmap(QStringLiteral(":/brand/banner-") + currentThemeId() + QStringLiteral(".jpg")));
    heroLay->addWidget(banner, 0, 0);

    auto* welcomeBox = new QWidget(hero);
    welcomeBox->setObjectName(QStringLiteral("HeroText"));
    welcomeBox->setAttribute(Qt::WA_TranslucentBackground);
    auto* welcomeLay = new QVBoxLayout(welcomeBox);
    welcomeLay->setContentsMargins(28, 28, 300, 28);
    auto* welcome = new QLabel(tr2("FKGames Pack Studio'ya hoş geldiniz", "Welcome to FKGames Pack Studio"), welcomeBox);
    welcome->setObjectName(QStringLiteral("HeroTitle"));
    auto* welcomeSub = new QLabel(
        tr2("EIX/EPK paketlerini açın, çıkarın ve oluşturun.",
            "Open, extract and create EIX/EPK packages."),
        welcomeBox);
    welcomeSub->setObjectName(QStringLiteral("HeroSub"));
    welcomeSub->setWordWrap(true);
    welcomeLay->addStretch();
    welcomeLay->addWidget(welcome);
    welcomeLay->addWidget(welcomeSub);
    welcomeLay->addStretch();
    heroLay->addWidget(welcomeBox, 0, 0);
    root->addWidget(hero);

    auto* bar = new QFrame(this);
    bar->setObjectName(QStringLiteral("ProfileBar"));
    auto* barLay = new QHBoxLayout(bar);
    barLay->setContentsMargins(16, 10, 16, 10);
    profileName_ = new QLabel(this);
    profileName_->setObjectName(QStringLiteral("ProfileName"));
    profileHint_ = new QLabel(tr2("Aktif profil", "Active profile"), this);
    profileHint_->setObjectName(QStringLiteral("ProfileHint"));
    packDir_ = new QLabel(this);
    packDir_->setObjectName(QStringLiteral("PageSubtitle"));
    profileCount_ = new QLabel(this);
    auto* settingsBtn = new QPushButton(msg("Profil Ayarları"), this);
    settingsBtn->setObjectName(QStringLiteral("SecondaryButton"));
    connect(settingsBtn, &QPushButton::clicked, this, [this]() { emit requestNavigate(9); });
    barLay->addWidget(profileName_);
    barLay->addWidget(profileHint_);
    barLay->addWidget(packDir_, 1);
    barLay->addWidget(profileCount_);
    barLay->addWidget(settingsBtn);
    root->addWidget(bar);

    auto* body = new QHBoxLayout();
    body->setSpacing(12);

    auto* actions = new QFrame(this);
    actions->setObjectName(QStringLiteral("Panel"));
    auto* actionsLay = new QVBoxLayout(actions);
    auto* quickHead = new QLabel(tr2("Hızlı İşlemler", "Quick Actions"), this);
    quickHead->setObjectName(QStringLiteral("QuickTitle"));
    actionsLay->addWidget(quickHead);
    auto* cards = new QHBoxLayout();
    cards->setSpacing(12);
    const struct {
        const char* icon;
        const char* title;
        const char* titleEn;
        const char* hint;
        const char* hintEn;
        int page;
    } items[] = {
        {":/brand/card-open.png", "Paket Aç", "Open Package", "EIX/EPK aç", "Open EIX/EPK", 3},
        {":/brand/card-create.png", "Paket Oluştur", "Create Package", "Yeni paket", "New package", 4},
        {":/brand/card-convert.png", "Paket Dönüştür", "Convert", ".fkgames v1", ".fkgames v1", 5},
    };
    for (const auto& a : items) {
        auto* card = actionCard(this, QString::fromUtf8(a.icon), tr2(a.title, a.titleEn), tr2(a.hint, a.hintEn));
        card->setObjectName(QStringLiteral("DashCard_%1").arg(a.page));
        const int page = a.page;
        connect(card, &QPushButton::clicked, this, [this, page]() { emit requestNavigate(page); });
        cards->addWidget(card, 1);
    }
    actionsLay->addLayout(cards);
    auto* more = new QHBoxLayout();
    const struct { const char* title; const char* titleEn; int page; } extras[] = {
        {"Karşılaştır", "Compare", 7},
        {"Toplu İşlem", "Batch", 8},
        {"Analiz", "Analysis", 2},
    };
    for (const auto& e : extras) {
        auto* b = new QPushButton(tr2(e.title, e.titleEn), this);
        b->setObjectName(QStringLiteral("DashExtra_%1").arg(e.page));
        const int page = e.page;
        connect(b, &QPushButton::clicked, this, [this, page]() { emit requestNavigate(page); });
        more->addWidget(b);
    }
    actionsLay->addLayout(more);
    body->addWidget(actions, 3);

    auto* recent = new QFrame(this);
    recent->setObjectName(QStringLiteral("Panel"));
    recent->setMinimumWidth(280);
    auto* recentLay = new QVBoxLayout(recent);
    auto* recentTitle = new QLabel(tr2("Son İşlemler", "Recent Operations"), this);
    recentTitle->setObjectName(QStringLiteral("RecentTitle"));
    recentLay->addWidget(recentTitle);
    recentList_ = new QListWidget(this);
    recentLay->addWidget(recentList_, 1);
    body->addWidget(recent, 2);
    root->addLayout(body, 1);

    statusDir_ = new QLabel(this);
    statusCount_ = new QLabel(this);
    statusDir_->hide();
    statusCount_->hide();
    refresh();
}

void DashboardPage::refresh() {
    const auto* prof = ProfileManager::instance().active();
    if (prof) {
        profileName_->setText(QString::fromStdString(prof->displayName));
        packDir_->setText(QString::fromStdString(prof->packDirectory.string()));
        statusDir_->setText(msg("Paket Klasörü      %1").arg(QString::fromStdString(prof->packDirectory.string())));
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
    if (auto* h = findChild<QLabel*>(QStringLiteral("HeroTitle")))
        h->setText(tr2("FKGames Pack Studio'ya hoş geldiniz", "Welcome to FKGames Pack Studio"));
    if (auto* s = findChild<QLabel*>(QStringLiteral("HeroSub")))
        s->setText(tr2("EIX/EPK paketlerini açın, çıkarın ve oluşturun.", "Open, extract and create EIX/EPK packages."));
    if (auto* q = findChild<QLabel*>(QStringLiteral("QuickTitle")))
        q->setText(tr2("Hızlı İşlemler", "Quick Actions"));
    if (auto* r = findChild<QLabel*>(QStringLiteral("RecentTitle")))
        r->setText(tr2("Son İşlemler", "Recent Operations"));
    if (auto* h2 = findChild<QLabel*>(QStringLiteral("ProfileHint")))
        h2->setText(tr2("Aktif profil", "Active profile"));
    const struct { int page; const char* title; const char* titleEn; const char* hint; const char* hintEn; } cards[] = {
        {3, "Paket Aç", "Open Package", "EIX/EPK aç", "Open EIX/EPK"},
        {4, "Paket Oluştur", "Create Package", "Yeni paket", "New package"},
        {5, "Paket Dönüştür", "Convert", ".fkgames v1", ".fkgames v1"},
    };
    for (const auto& c : cards) {
        if (auto* b = findChild<QPushButton*>(QStringLiteral("DashCard_%1").arg(c.page)))
            b->setText(tr2(c.title, c.titleEn) + QStringLiteral("\n") + tr2(c.hint, c.hintEn));
    }
    const struct { int page; const char* title; const char* titleEn; } extras[] = {
        {7, "Karşılaştır", "Compare"},
        {8, "Toplu İşlem", "Batch"},
        {2, "Analiz", "Analysis"},
    };
    for (const auto& e : extras) {
        if (auto* b = findChild<QPushButton*>(QStringLiteral("DashExtra_%1").arg(e.page)))
            b->setText(tr2(e.title, e.titleEn));
    }
    if (auto* b = findChild<QPushButton*>(QStringLiteral("SecondaryButton")))
        b->setText(tr2("Profil Ayarları", "Profile settings"));
}

} // namespace fkgames::ui
