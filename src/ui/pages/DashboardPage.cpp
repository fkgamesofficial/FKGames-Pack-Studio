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
#include <QPainter>
#include <QPainterPath>
#include <QFont>
#include <QGraphicsDropShadowEffect>
#include <QResizeEvent>
#include <QPushButton>
#include <QToolButton>
#include <QSizePolicy>
#include <QStyle>
#include <QVBoxLayout>

namespace fkgames::ui {

static void styleHeroText(QLabel* label, bool lightBanner) {
    if (!label) return;
    label->setStyleSheet(lightBanner
        ? QStringLiteral("color: #102033; background: transparent;")
        : QStringLiteral("color: #ffffff; background: transparent;"));
    auto* shadow = new QGraphicsDropShadowEffect(label);
    shadow->setBlurRadius(lightBanner ? 10 : 16);
    shadow->setOffset(0, 1);
    shadow->setColor(lightBanner ? QColor(255, 255, 255, 200) : QColor(0, 0, 0, 220));
    label->setGraphicsEffect(shadow);
}


static QIcon actionIcon(const QString& kind) {
    const auto* theme = findTheme(currentThemeId());
    const QColor accent(theme ? theme->accent : QStringLiteral("#58A6FF"));
    const QColor panel(theme ? theme->panel : QStringLiteral("#202A38"));
    QPixmap pixmap(96, 96);
    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(accent.red(), accent.green(), accent.blue(), 34));
    p.drawRoundedRect(QRectF(5, 5, 86, 86), 22, 22);
    p.setBrush(QColor(panel.red(), panel.green(), panel.blue(), 210));
    p.drawRoundedRect(QRectF(9, 9, 78, 78), 19, 19);
    QPen pen(accent, 5.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    if (kind == QStringLiteral("open")) {
        QPainterPath folder;
        folder.moveTo(23, 35); folder.lineTo(23, 29); folder.quadTo(23, 25, 28, 25);
        folder.lineTo(42, 25); folder.lineTo(49, 32); folder.lineTo(69, 32);
        folder.quadTo(74, 32, 74, 37); folder.lineTo(74, 64);
        folder.quadTo(74, 69, 69, 69); folder.lineTo(27, 69);
        folder.quadTo(22, 69, 22, 64); folder.lineTo(22, 37);
        p.drawPath(folder);
        p.setPen(QPen(accent, 4, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(33, 50, 63, 50);
        p.drawLine(54, 42, 63, 50);
        p.drawLine(54, 58, 63, 50);
    } else if (kind == QStringLiteral("create")) {
        QPainterPath cube;
        cube.moveTo(48, 22); cube.lineTo(72, 35); cube.lineTo(48, 48);
        cube.lineTo(24, 35); cube.closeSubpath();
        cube.moveTo(24, 35); cube.lineTo(24, 62); cube.lineTo(48, 76);
        cube.lineTo(72, 62); cube.lineTo(72, 35);
        cube.moveTo(48, 48); cube.lineTo(48, 76);
        p.drawPath(cube);
        p.drawLine(36, 29, 60, 42);
    } else if (kind == QStringLiteral("convert")) {
        p.drawArc(QRectF(23, 22, 48, 48), 35 * 16, 250 * 16);
        p.drawArc(QRectF(25, 26, 46, 46), 215 * 16, 250 * 16);
        p.drawLine(67, 22, 69, 37); p.drawLine(67, 22, 53, 25);
        p.drawLine(29, 74, 27, 59); p.drawLine(29, 74, 43, 71);
    } else if (kind == QStringLiteral("files")) {
        p.drawRoundedRect(QRectF(23, 25, 43, 48), 5, 5);
        p.drawLine(32, 38, 56, 38);
        p.drawLine(32, 49, 56, 49);
        p.drawLine(32, 60, 48, 60);
        p.drawLine(66, 36, 73, 36);
        p.drawLine(66, 47, 73, 47);
    } else if (kind == QStringLiteral("analysis")) {
        p.drawEllipse(QRectF(22, 21, 38, 38));
        p.drawLine(51, 51, 72, 72);
        p.drawLine(31, 48, 31, 42);
        p.drawLine(41, 48, 41, 34);
        p.drawLine(51, 48, 51, 28);
    } else if (kind == QStringLiteral("compare")) {
        p.drawRoundedRect(QRectF(21, 24, 25, 43), 4, 4);
        p.drawRoundedRect(QRectF(50, 29, 25, 43), 4, 4);
        p.drawLine(27, 36, 39, 36);
        p.drawLine(27, 46, 39, 46);
        p.drawLine(56, 41, 68, 41);
        p.drawLine(56, 51, 68, 51);
        p.drawLine(45, 45, 51, 45);
    } else if (kind == QStringLiteral("security")) {
        p.drawRoundedRect(QRectF(30, 40, 36, 30), 6, 6);
        p.drawArc(QRectF(34, 22, 28, 28), 0, 180 * 16);
    } else if (kind == QStringLiteral("batch")) {
        p.drawRoundedRect(QRectF(22, 28, 34, 40), 4, 4);
        p.drawRoundedRect(QRectF(32, 22, 34, 40), 4, 4);
        p.drawRoundedRect(QRectF(42, 34, 34, 40), 4, 4);
    } else if (kind == QStringLiteral("logs")) {
        p.drawRoundedRect(QRectF(24, 20, 48, 56), 5, 5);
        p.drawLine(34, 36, 62, 36);
        p.drawLine(34, 48, 62, 48);
        p.drawLine(34, 60, 52, 60);
    }
    return QIcon(pixmap);
}

class BannerLabel final : public QLabel {
public:
    explicit BannerLabel(QWidget* parent = nullptr) : QLabel(parent) {}

    void setSourcePixmap(const QPixmap& pixmap) {
        source_ = pixmap;
        updateScaledPixmap();
    }

protected:
    void resizeEvent(QResizeEvent* event) override {
        QLabel::resizeEvent(event);
        updateScaledPixmap();
    }

private:
    void updateScaledPixmap() {
        if (source_.isNull() || width() <= 0 || height() <= 0)
            return;
        const QPixmap scaled = source_.scaled(size(), Qt::KeepAspectRatioByExpanding,
                                              Qt::SmoothTransformation);
        const int x = (scaled.width() - width()) / 2;
        const int y = (scaled.height() - height()) / 2;
        QLabel::setPixmap(scaled.copy(x, y, width(), height()));
    }

    QPixmap source_;
};

static QToolButton* actionCard(QWidget* parent, const QString& iconPath,
                               const QString& title, const QString& hint,
                               QStyle::StandardPixmap fallbackIcon = QStyle::SP_FileIcon) {
    auto* btn = new QToolButton(parent);
    btn->setObjectName(QStringLiteral("DashCard"));
    btn->setMinimumHeight(112);
    btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    btn->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    btn->setIcon(iconPath.startsWith(QStringLiteral("action:"))
        ? actionIcon(iconPath.mid(7))
        : (iconPath.isEmpty() ? parent->style()->standardIcon(fallbackIcon) : QIcon(iconPath)));
    btn->setIconSize(QSize(40, 40));
    btn->setText(title);
    btn->setToolTip(hint);
    return btn;
}

DashboardPage::DashboardPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 14, 16, 14);
    root->setSpacing(12);

    auto* hero = new QFrame(this);
    hero->setObjectName(QStringLiteral("HeroFrame"));
    hero->setFixedHeight(230);
    auto* heroLay = new QGridLayout(hero);
    heroLay->setContentsMargins(0, 0, 0, 0);
    auto* banner = new BannerLabel(hero);
    banner->setObjectName(QStringLiteral("ThemeBanner"));
    banner->setMinimumHeight(230);
    banner->setMaximumHeight(230);
    banner->setSourcePixmap(QPixmap(QStringLiteral(":/brand/banner-") + currentThemeId() + QStringLiteral(".jpg")));
    heroLay->addWidget(banner, 0, 0);
    auto* welcomeBox = new QWidget(hero);
    welcomeBox->setObjectName(QStringLiteral("HeroCopyPanel"));
    welcomeBox->setAttribute(Qt::WA_TranslucentBackground);
    welcomeBox->setFixedSize(560, 230);
    welcomeBox->setStyleSheet(QStringLiteral("QWidget#HeroCopyPanel { background: transparent; border: none; }"));
    auto* welcomeLay = new QVBoxLayout(welcomeBox);
    welcomeLay->setContentsMargins(28, 22, 24, 22);
    auto* welcome = new QLabel(tr2("FKGames Pack Studio'ya Hoş Geldiniz", "Welcome to FKGames Pack Studio"), welcomeBox);
    welcome->setObjectName(QStringLiteral("HeroTitle"));
    auto* welcomeSub = new QLabel(
        tr2("Metin2 EIX/EPK paketlerinizi tek noktadan yönetin. Paketleri açın ve dosyaları çıkarın; içerikleri düzenleyin, paket yapısını inceleyin ve yeni paketler oluşturun.",
            "Manage your Metin2 EIX/EPK packages in one place. Open packages and extract files, organize their contents, inspect package structure, and create new packages."),
        welcomeBox);
    welcomeSub->setObjectName(QStringLiteral("HeroSub"));
    welcomeSub->setWordWrap(true);
    const bool lightBanner = currentThemeId() == QStringLiteral("nova");
    styleHeroText(welcome, lightBanner);
    styleHeroText(welcomeSub, lightBanner);
    welcomeLay->addStretch();
    welcomeLay->addWidget(welcome);
    welcomeLay->addWidget(welcomeSub);
    welcomeLay->addStretch();
    heroLay->addWidget(welcomeBox, 0, 0, Qt::AlignLeft | Qt::AlignVCenter);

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
    actionsLay->setContentsMargins(12, 6, 12, 8);
    actionsLay->setSpacing(4);
    auto* quickHead = new QLabel(tr2("Hızlı İşlemler", "Quick Actions"), this);
    quickHead->setObjectName(QStringLiteral("QuickTitle"));
    quickHead->setAlignment(Qt::AlignCenter);
    quickHead->setFixedHeight(28);
    actionsLay->addWidget(quickHead);
    auto* cards = new QGridLayout();
    cards->setContentsMargins(0, 0, 0, 0);
    cards->setHorizontalSpacing(10);
    cards->setVerticalSpacing(10);
    for (int column = 0; column < 3; ++column)
        cards->setColumnStretch(column, 1);
    for (int row = 0; row < 3; ++row)
        cards->setRowStretch(row, 1);
    const struct {
        const char* icon;
        const char* title;
        const char* titleEn;
        const char* hint;
        const char* hintEn;
        int page;
        QStyle::StandardPixmap fallbackIcon;
    } items[] = {
        {"action:open", "Paket Aç", "Open Package", "EIX/EPK aç", "Open EIX/EPK", 3, QStyle::SP_DialogOpenButton},
        {"action:create", "Paket Oluştur", "Create Package", "Yeni paket", "New package", 4, QStyle::SP_FileDialogNewFolder},
        {"action:convert", "Paket Dönüştür", "Convert", ".fkgames v1", ".fkgames v1", 5, QStyle::SP_BrowserReload},
        {"action:files", "Dosya Yöneticisi", "File Manager", "Paket dosyalarını yönet", "Manage package files", 1, QStyle::SP_DirIcon},
        {"action:analysis", "Paket Analizi", "Pack Analysis", "Paket yapısını incele", "Inspect package structure", 2, QStyle::SP_FileDialogContentsView},
        {"action:compare", "Karşılaştır", "Compare Packs", "İki paketin farklarını bul", "Find differences between two packs", 7, QStyle::SP_FileDialogDetailedView},
        {"action:security", "Şifreleme", "Encryption", "Şifreleme durumu", "Encryption status", 6, QStyle::SP_MessageBoxInformation},
        {"action:batch", "Toplu İşlemler", "Batch", "Klasördeki paketleri çıkar", "Extract packs in a folder", 8, QStyle::SP_FileDialogListView},
        {"action:logs", "İşlem Kayıtları", "Logs", "İşlem kayıtlarını gör", "View operation logs", 10, QStyle::SP_FileIcon},
    };
    for (int i = 0; i < 9; ++i) {
        const auto& item = items[i];
        const QString themedIcon = QString::fromUtf8(item.icon);
        auto* card = actionCard(this, themedIcon, tr2(item.title, item.titleEn),
                                tr2(item.hint, item.hintEn), item.fallbackIcon);
        card->setObjectName(QStringLiteral("DashCard_%1").arg(item.page));
        card->setMinimumHeight(92);
        card->setMaximumHeight(112);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        const int page = item.page;
        connect(card, &QPushButton::clicked, this, [this, page]() { emit requestNavigate(page); });
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        card->setMinimumHeight(108);
        cards->addWidget(card, i / 3, i % 3);
    }
    for (int c = 0; c < 3; ++c) cards->setColumnStretch(c, 1);
    for (int r = 0; r < 3; ++r) cards->setRowStretch(r, 1);
    actionsLay->addLayout(cards);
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
        static_cast<BannerLabel*>(banner)->setSourcePixmap(QPixmap(QStringLiteral(":/brand/banner-") + currentThemeId() + QStringLiteral(".jpg")));
    if (auto* copy = findChild<QWidget*>(QStringLiteral("HeroCopyPanel")))
        copy->setStyleSheet(QStringLiteral("QWidget#HeroCopyPanel { background: transparent; border: none; }"));
    const bool lightBanner = currentThemeId() == QStringLiteral("nova");
    if (auto* h = findChild<QLabel*>(QStringLiteral("HeroTitle"))) {
        h->setText(tr2("FKGames Pack Studio'ya Hoş Geldiniz", "Welcome to FKGames Pack Studio"));
        styleHeroText(h, lightBanner);
    }
    if (auto* s = findChild<QLabel*>(QStringLiteral("HeroSub"))) {
        s->setText(tr2("Metin2 EIX/EPK paketlerinizi tek noktadan yönetin. Paketleri açın ve dosyaları çıkarın; içerikleri düzenleyin, paket yapısını inceleyin ve yeni paketler oluşturun.",
                       "Manage your Metin2 EIX/EPK packages in one place. Open packages and extract files, organize their contents, inspect package structure, and create new packages."));
        styleHeroText(s, lightBanner);
    }
    if (auto* q = findChild<QLabel*>(QStringLiteral("QuickTitle")))
        q->setText(tr2("Hızlı İşlemler", "Quick Actions"));
    if (auto* r = findChild<QLabel*>(QStringLiteral("RecentTitle")))
        r->setText(tr2("Son İşlemler", "Recent Operations"));
    if (auto* h2 = findChild<QLabel*>(QStringLiteral("ProfileHint")))
        h2->setText(tr2("Aktif profil", "Active profile"));
    const struct {
        int page; const char* title; const char* titleEn;
        const char* hint; const char* hintEn; const char* icon;
        QStyle::StandardPixmap fallbackIcon;
    } cards[] = {
        {3, "Paket Aç", "Open Package", "EIX/EPK aç", "Open EIX/EPK", "action:open", QStyle::SP_DialogOpenButton},
        {4, "Paket Oluştur", "Create Package", "Yeni paket", "New package", "action:create", QStyle::SP_FileDialogNewFolder},
        {5, "Paket Dönüştür", "Convert", ".fkgames v1", ".fkgames v1", "action:convert", QStyle::SP_BrowserReload},
        {1, "Dosya Yöneticisi", "File Manager", "Paket dosyalarını yönet", "Manage package files", "action:files", QStyle::SP_DirIcon},
        {2, "Paket Analizi", "Pack Analysis", "Paket yapısını incele", "Inspect package structure", "action:analysis", QStyle::SP_FileDialogContentsView},
        {7, "Karşılaştır", "Compare Packs", "İki paketin farklarını bul", "Find differences between two packs", "action:compare", QStyle::SP_FileDialogDetailedView},
        {6, "Şifreleme", "Security", "Güvenlik araçlarını aç", "Open security tools", "action:analysis", QStyle::SP_MessageBoxInformation},
        {8, "Toplu İşlemler", "Batch Operations", "Birden fazla paketi işle", "Process multiple packages", "action:files", QStyle::SP_FileDialogListView},
        {10, "İşlem Kayıtları", "Operation Logs", "İşlem geçmişini görüntüle", "View operation history", "action:compare", QStyle::SP_FileIcon},
    };
    for (const auto& item : cards) {
        if (auto* b = findChild<QPushButton*>(QStringLiteral("DashCard_%1").arg(item.page))) {
            b->setText(tr2(item.title, item.titleEn));
            b->setToolTip(tr2(item.hint, item.hintEn));
            const QString iconSpec = QString::fromUtf8(item.icon);
            b->setIcon(iconSpec.startsWith(QStringLiteral("action:"))
                ? actionIcon(iconSpec.mid(7))
                : (iconSpec.isEmpty() ? style()->standardIcon(item.fallbackIcon) : QIcon(iconSpec)));
        }
    }
    if (auto* b = findChild<QPushButton*>(QStringLiteral("SecondaryButton")))
        b->setText(tr2("Profil Ayarları", "Profile settings"));
}

} // namespace fkgames::ui
