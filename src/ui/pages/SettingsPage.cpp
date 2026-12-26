#include "ui/Theme.h"
#include "ui/I18n.h"
#include "ui/Messages.h"
#include "ui/pages/SettingsPage.h"
#include "ui/widgets/Confirm.h"

#include "profile/ProjectProfile.h"
#include "ui/widgets/StatusBanner.h"
#include "util/Logger.h"

#include <QFileDialog>
#include <QSettings>
#include <QGroupBox>
#include <QMessageBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace fkgames::ui {

SettingsPage::SettingsPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    auto* title = new QLabel(QStringLiteral("Ayarlar ve Profiller"), this);
    title->setObjectName(QStringLiteral("PageTitle"));
    auto* sub = new QLabel(
        QStringLiteral("Program, profil ve işlem tercihlerini yönetin."),
        this);
    sub->setObjectName(QStringLiteral("PageSubtitle"));
    sub->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(sub);
    
    auto* box = new QGroupBox(QStringLiteral("Kayıtlı projeler"), this);
    auto* boxLay = new QVBoxLayout(box);
    list_ = new QListWidget(this);
    boxLay->addWidget(list_);

    auto* row = new QHBoxLayout();
    auto* act = new QPushButton(QStringLiteral("Aktif yap"), this);
    auto* del = new QPushButton(QStringLiteral("Sil"), this);
    del->setObjectName(QStringLiteral("SecondaryButton"));
    row->addWidget(act);
    row->addWidget(del);
    row->addStretch();
    boxLay->addLayout(row);
    root->addWidget(box);

    auto* create = new QGroupBox(QStringLiteral("Yeni profil"), this);
    auto* cLay = new QVBoxLayout(create);
    nameEdit_ = new QLineEdit(this);
    nameEdit_->setPlaceholderText(QStringLiteral("Proje Adı"));
    packDirEdit_ = new QLineEdit(this);
    packDirEdit_->setPlaceholderText(QStringLiteral("Paket klasörü yolu"));
    auto* browse = new QPushButton(QStringLiteral("Klasör seç…"), this);
    browse->setObjectName(QStringLiteral("SecondaryButton"));
    auto* analyze = new QPushButton(QStringLiteral("Klasörü analiz et (uzantı)"), this);
    analyze->setObjectName(QStringLiteral("SecondaryButton"));
    auto* add = new QPushButton(QStringLiteral("Profil oluştur"), this);
    cLay->addWidget(nameEdit_);
    cLay->addWidget(packDirEdit_);
    auto* br = new QHBoxLayout();
    br->addWidget(browse);
    br->addWidget(analyze);
    br->addStretch();
    cLay->addLayout(br);
    cLay->addWidget(add, 0, Qt::AlignLeft);
    root->addWidget(create);
    auto* prefs = new QGroupBox(QStringLiteral("Tercihler"), this);
    auto* pLay = new QVBoxLayout(prefs);
    auto* themeLabel = new QLabel(QStringLiteral("Tema"), this);
    themeLabel->setObjectName(QStringLiteral("SectionTitle"));
    themeBox_ = new QComboBox(this);
    for (const auto& th : themes()) themeBox_->addItem(th.nameTr, th.id);
    const auto savedTheme = currentThemeId();
    const int ti = themeBox_->findData(savedTheme);
    if (ti >= 0) themeBox_->setCurrentIndex(ti);
    pLay->addWidget(themeLabel);
    pLay->addWidget(themeBox_);
    extractDir_ = new QLineEdit(this);
    extractDir_->setPlaceholderText(QStringLiteral("Varsayılan çıkarma klasörü"));
    outputDir_ = new QLineEdit(this);
    outputDir_->setPlaceholderText(QStringLiteral("Varsayılan çıktı klasörü"));
    auto* savePrefs = new QPushButton(QStringLiteral("Tercihleri kaydet"), this);
    pLay->addWidget(extractDir_);
    pLay->addWidget(outputDir_);
    pLay->addWidget(savePrefs, 0, Qt::AlignLeft);
    root->addWidget(prefs);
    root->addStretch();
    connect(themeBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        applyTheme(themeBox_->currentData().toString());
    });
    connect(savePrefs, &QPushButton::clicked, this, [this]() {
        QSettings s(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
        s.setValue(QStringLiteral("extractDir"), extractDir_->text());
        s.setValue(QStringLiteral("outputDir"), outputDir_->text());
        applyTheme(themeBox_->currentData().toString());
        QMessageBox::information(this, tr2("Ayarlar", "Settings"),
                                 tr2("Tercihler kaydedildi.", "Preferences saved."));
    });
    QSettings s(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    extractDir_->setText(s.value(QStringLiteral("extractDir")).toString());
    outputDir_->setText(s.value(QStringLiteral("outputDir")).toString());

    connect(browse, &QPushButton::clicked, this, [this]() {
        const QString dir = QFileDialog::getExistingDirectory(
            this, QStringLiteral("Paket klasörü seç"));
        if (!dir.isEmpty()) {
            packDirEdit_->setText(dir);
        }
    });
    connect(add, &QPushButton::clicked, this, &SettingsPage::onCreateProfile);
    connect(del, &QPushButton::clicked, this, &SettingsPage::onDeleteProfile);
    connect(act, &QPushButton::clicked, this, &SettingsPage::onActivateProfile);
    connect(analyze, &QPushButton::clicked, this, &SettingsPage::onAnalyzeFolder);

    refreshList();
}

void SettingsPage::refreshList() {
    list_->clear();
    for (const auto& p : ProfileManager::instance().profiles()) {
        const bool active = (p.id == ProfileManager::instance().activeId());
        QString line = QString::fromStdString(p.displayName);
        if (active) {
            line += QStringLiteral("  [aktif]");
        }
        line += QStringLiteral(" — ") +
                QString::fromStdString(p.packDirectory.string());
        auto* item = new QListWidgetItem(line, list_);
        item->setData(Qt::UserRole, QString::fromStdString(p.id));
    }
}

void SettingsPage::onCreateProfile() {
    const auto name = nameEdit_->text().trimmed().toStdString();
    const auto dir = packDirEdit_->text().trimmed().toStdString();
    auto r = ProfileManager::instance().create(name, dir);
    if (!r) {
        QMessageBox::warning(this, QStringLiteral("Profil"),
                             QString::fromStdString(r.error().message));
        return;
    }
    auto saved = ProfileManager::instance().saveToDisk();
    if (!saved) {
        QMessageBox::critical(this, QStringLiteral("Profil kaydı"),
                              QString::fromStdString(saved.error().message));
        return;
    }
    nameEdit_->clear();
    refreshList();
    emit profilesChanged();
    Logger::info("Profil oluşturuldu ve kaydedildi: " + name);
}

void SettingsPage::onDeleteProfile() {
    auto* item = list_->currentItem();
    if (!item) {
        return;
    }
    const auto id = item->data(Qt::UserRole).toString().toStdString();
    if (!confirmAction(this, QStringLiteral("Profil sil"),
                       QStringLiteral("Silinecek profil: %1").arg(item->text()))) return;
    ProfileManager::instance().remove(id);
    auto saved = ProfileManager::instance().saveToDisk();
    if (!saved) {
        QMessageBox::critical(this, QStringLiteral("Profil kaydı"),
                              QString::fromStdString(saved.error().message));
    }
    refreshList();
    emit profilesChanged();
}

void SettingsPage::onActivateProfile() {
    auto* item = list_->currentItem();
    if (!item) {
        return;
    }
    const auto id = item->data(Qt::UserRole).toString().toStdString();
    if (!confirmAction(this, QStringLiteral("Aktif profil"),
                       QStringLiteral("Aktif profil olacak: %1").arg(item->text()))) return;
    ProfileManager::instance().setActive(id);
    auto saved = ProfileManager::instance().saveToDisk();
    if (!saved) {
        QMessageBox::critical(this, QStringLiteral("Profil kaydı"),
                              QString::fromStdString(saved.error().message));
    }
    refreshList();
    emit profilesChanged();
}

void SettingsPage::onAnalyzeFolder() {
    const auto dir = packDirEdit_->text().trimmed().toStdString();
    auto r = ProfileManager::instance().analyzePackFolder(dir);
    if (!r) {
        QMessageBox::warning(this, msg("Analiz"),
                             QString::fromStdString(r.error().message));
        return;
    }
    const auto& draft = r.value();
    nameEdit_->setText(QString::fromStdString(draft.displayName));
    QMessageBox::information(
        this, QStringLiteral("Analiz (Aşama 1)"),
        QStringLiteral(
            "Yalnızca dosya uzantılarına bakıldı.\n"
            "Güven skoru: %1 / 100\n"
            "Kaynak ipucu: %2\n\n"
            "Gerçek format onayı ve imza analizi Aşama 2+'da yapılacak. "
            "Emin olunmayan sonuçlar için kullanıcı onayı zorunludur.")
            .arg(draft.formatConfidence)
            .arg(QString::fromStdString(draft.indexMethodHint)));
}

} // namespace fkgames::ui


void SettingsPage::retranslate() {
    if (themeBox_) {
        const int i = themeBox_->currentIndex();
        themeBox_->blockSignals(true);
        themeBox_->clear();
        for (const auto& th : themes())
            themeBox_->addItem(isEnglish() ? th.nameEn : th.nameTr, th.id);
        if (i >= 0) themeBox_->setCurrentIndex(i);
        themeBox_->blockSignals(false);
    }

    if (auto* title = findChild<QLabel*>(QStringLiteral("PageTitle")))
        title->setText(tr2("Ayarlar", "Settings"));
    if (auto* sub = findChild<QLabel*>(QStringLiteral("PageSubtitle")))
        sub->setText(tr2("Program, profil ve işlem tercihlerini yönetin.",
                         "Manage profiles and folder preferences."));
    if (nameEdit_) nameEdit_->setPlaceholderText(tr2("Proje Adı", "Project name"));
    if (packDirEdit_) packDirEdit_->setPlaceholderText(tr2("Paket klasörü yolu", "Pack folder path"));
    if (extractDir_) extractDir_->setPlaceholderText(tr2("Varsayılan çıkarma klasörü", "Default extract folder"));
    if (outputDir_) outputDir_->setPlaceholderText(tr2("Varsayılan çıktı klasörü", "Default output folder"));
}

