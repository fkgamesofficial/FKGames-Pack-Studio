#include "ui/HelpCenter.h"

#include "ui/I18n.h"

#include <QHBoxLayout>
#include <QCoreApplication>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace fkgames {

using ui::isEnglish;
using ui::tr2;

HelpCenter::HelpCenter(Section section, QWidget* parent) : QDialog(parent) {
    setWindowTitle(tr2("Yardım Merkezi", "Help Center"));
    resize(860, 560);
    auto* root = new QVBoxLayout(this);
    auto* title = new QLabel(tr2("Yardım Merkezi", "Help Center"), this);
    title->setObjectName(QStringLiteral("PageTitle"));
    root->addWidget(title);

    auto* split = new QHBoxLayout();
    list_ = new QListWidget(this);
    list_->setFixedWidth(230);
    const QStringList titles = {
        tr2("Hoş Geldiniz", "Welcome"),
        tr2("Paket Açma", "Open Pack"),
        tr2("Dosya Çıkarma", "Extract Files"),
        tr2("Paket Oluşturma", "Create Pack"),
        tr2("Paket Düzenleme", "Edit Pack"),
        tr2("Güvenlik ve Şifreleme", "Security and Encryption"),
        tr2("Ayarlar ve Sorun Giderme", "Settings and Troubleshooting")
    };
    list_->addItems(titles);
    body_ = new QTextBrowser(this);
    body_->setOpenExternalLinks(true);
    split->addWidget(list_);
    split->addWidget(body_, 1);
    root->addLayout(split, 1);

    auto* closeBtn = new QPushButton(tr2("Kapat", "Close"), this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    root->addWidget(closeBtn, 0, Qt::AlignRight);

    connect(list_, &QListWidget::currentRowChanged, this, &HelpCenter::showSection);
    const int start = static_cast<int>(section);
    list_->setCurrentRow(start >= 0 && start < titles.size() ? start : 0);
}

void HelpCenter::showSection(int index) {
    if (!body_ || index < 0) return;
    body_->setHtml(QStringLiteral("<h2>%1</h2>%2").arg(titleFor(index), bodyFor(index)));
}

QString HelpCenter::titleFor(int index) const {
    switch (index) {
    case Welcome: return tr2("Hoş Geldiniz", "Welcome");
    case Unpack: return tr2("Paket Açma", "Open Pack");
    case Extract: return tr2("Dosya Çıkarma", "Extract Files");
    case Create: return tr2("Paket Oluşturma", "Create Pack");
    case Edit: return tr2("Paket Düzenleme", "Edit Pack");
    case Security: return tr2("Güvenlik ve Şifreleme", "Security and Encryption");
    default: return tr2("Ayarlar ve Sorun Giderme", "Settings and Troubleshooting");
    }
}

QString HelpCenter::bodyFor(int index) const {
    const bool en = isEnglish();
    switch (index) {
    case Welcome:
        return en
            ? QStringLiteral("<p>FKGames Pack Studio is a Windows desktop tool for inspecting, opening, extracting, editing and rebuilding Metin2 pack files.</p>"
                             "<p><b>Verified in this build:</b> Type 2 EIX/EPK and .fkgames v1.</p>"
                             "<p><b>Not supported yet:</b> MDP, MDX, .pak, extensionless root, Type 0/1/3/4/5/6, AES-256-GCM and Argon2id. These are not listed as available.</p>"
                             "<p>Version: %1. Platform: Windows 64-bit. Technology: C++20 and Qt 6.</p>"
                             "<p><a href=\"https://discord.gg/wsTXZMfReQ\">Discord: FKGamesOfficial</a></p>").arg(QCoreApplication::applicationVersion())
            : QStringLiteral("<p>FKGames Pack Studio, Metin2 paket dosyalarını incelemek, açmak, çıkarmak, düzenlemek ve yeniden oluşturmak için geliştirilmiş bir Windows masaüstü uygulamasıdır.</p>"
                             "<p><b>Bu sürümde doğrulananlar:</b> Type 2 EIX/EPK ve .fkgames v1.</p>"
                             "<p><b>Henüz desteklenmeyenler:</b> MDP, MDX, .pak, uzantısız root, Type 0/1/3/4/5/6, AES-256-GCM ve Argon2id. Bunlar destekleniyor olarak gösterilmez.</p>"
                             "<p>Sürüm: %1. Platform: Windows 64-bit. Teknoloji: C++20 ve Qt 6.</p>"
                             "<p><a href=\"https://discord.gg/wsTXZMfReQ\">Discord: FKGamesOfficial</a></p>").arg(QCoreApplication::applicationVersion());
    case Unpack:
        return en
            ? QStringLiteral("<p>Select an EIX or .fkgames file. The matching EPK is found next to the EIX.</p>"
                             "<p>Supported: Type 2 EIX/EPK and .fkgames v1. Other extensions are refused with an error. No fake file list is shown.</p>")
            : QStringLiteral("<p>Bir EIX veya .fkgames dosyası seçin. Eşleşen EPK, EIX ile aynı klasörde aranır.</p>"
                             "<p>Desteklenenler: Type 2 EIX/EPK ve .fkgames v1. Diğer uzantılar hata ile reddedilir. Sahte dosya listesi gösterilmez.</p>");
    case Extract:
        return en
            ? QStringLiteral("<p>Extract one file, the checked files, or the whole pack. The source pack is not modified.</p>"
                             "<p>Use Select all and Clear selection on the file list.</p>")
            : QStringLiteral("<p>Tek dosya, işaretlenen dosyalar veya tüm paket çıkarılabilir. Kaynak paket değişmez.</p>"
                             "<p>Dosya listesinde Tümünü seç ve Seçimi temizle kullanılır.</p>");
    case Create:
        return en
            ? QStringLiteral("<p>Create a new Type 2 EIX/EPK pair or a .fkgames v1 pack from a folder. The created pack can be opened again.</p>")
            : QStringLiteral("<p>Bir klasörden yeni Type 2 EIX/EPK çifti veya .fkgames v1 paketi oluşturulabilir. Oluşan paket yeniden açılabilir.</p>");
    case Edit:
        return en
            ? QStringLiteral("<p>On supported packs you can add, remove and rename files, then save as a new pack. The original pack stays unchanged.</p>"
                             "<p>This was verified on .fkgames: delete, rename, add, save, reopen.</p>")
            : QStringLiteral("<p>Desteklenen paketlerde dosya ekleme, silme ve yeniden adlandırma yapılabilir. Sonuç yeni paket olarak kaydedilir. Orijinal paket değişmez.</p>"
                             "<p>.fkgames üzerinde doğrulandı: silme, yeniden adlandırma, ekleme, kaydetme ve yeniden açma.</p>");
    case Security:
        return en
            ? QStringLiteral("<p>Source packs are not overwritten. Writes go through a temporary file.</p>"
                             "<p>AES-256-GCM and Argon2id are not implemented. The encryption page stays disabled. Do not treat encryption as available.</p>"
                             "<p>Keep a password safe. This application cannot recover a lost password.</p>")
            : QStringLiteral("<p>Kaynak paketlerin üzerine yazılmaz. Yazma geçici dosya üzerinden yapılır.</p>"
                             "<p>AES-256-GCM ve Argon2id uygulanmadı. Şifreleme sayfası kapalıdır. Şifrelemeyi mevcut saymayın.</p>"
                             "<p>Parolanızı güvenli saklayın. Uygulama kayıp parolayı kurtaramaz.</p>");
    default:
        return en
            ? QStringLiteral("<p>Language, theme and output folders are saved and restored on restart.</p>"
                             "<h3>Pack will not open</h3><p>Confirm it is Type 2 EIX/EPK or .fkgames v1. MDP, .pak and extensionless root are not supported in this build.</p>"
                             "<h3>Invalid pack</h3><p>The file may be truncated or a different format. The reader refuses it and does not invent a file list.</p>"
                             "<h3>Extract failed</h3><p>Check destination permissions and free disk space. The source pack is not modified.</p>"
                             "<h3>Logs</h3><p>Open Help, then Logs, or use the Logs page in the left menu. The page shows real operation, warning and error records. You can export them.</p>"
                             "<h3>Long operation</h3><p>Large packs take time. The work can be cancelled.</p>"
                             "<p><a href=\"https://discord.gg/wsTXZMfReQ\">Discord: FKGamesOfficial</a></p>")
            : QStringLiteral("<p>Dil, tema ve çıktı klasörleri saklanır ve yeniden açılışta geri yüklenir.</p>"
                             "<h3>Paket açılamıyor</h3><p>Dosyanın Type 2 EIX/EPK veya .fkgames v1 olduğunu kontrol edin. MDP, .pak ve uzantısız root bu sürümde desteklenmez.</p>"
                             "<h3>Geçersiz paket</h3><p>Dosya eksik veya farklı format olabilir. Okuyucu reddeder ve sahte liste üretmez.</p>"
                             "<h3>Dosya çıkarılamıyor</h3><p>Hedef klasör izinlerini ve boş disk alanını kontrol edin. Kaynak paket değişmez.</p>"
                             "<h3>Kayıtlar</h3><p>Yardım menüsünden Kayıtlar'ı açın veya sol menüdeki İşlem Kayıtları sayfasını kullanın. Sayfa gerçek işlem, uyarı ve hata kayıtlarını gösterir. Dışa aktarabilirsiniz.</p>"
                             "<h3>İşlem uzun sürüyor</h3><p>Büyük paketlerde süre uzar. İşlem iptal edilebilir.</p>"
                             "<p><a href=\"https://discord.gg/wsTXZMfReQ\">Discord: FKGamesOfficial</a></p>");
    }
}

} // namespace fkgames
