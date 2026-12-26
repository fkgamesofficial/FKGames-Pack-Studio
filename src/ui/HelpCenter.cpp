#include "ui/HelpCenter.h"

#include "ui/I18n.h"

#include <QClipboard>
#include <QFile>
#include <QGuiApplication>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSysInfo>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace fkgames {

using ui::isEnglish;
using ui::tr2;

namespace {

constexpr const char* kVersion = "3.0.0";

QString statusLine(const QString& name, const QString& open, const QString& list,
                   const QString& extract, const QString& create, const QString& edit,
                   const QString& crypto) {
    return QStringLiteral("<tr><td>%1</td><td>%2</td><td>%3</td><td>%4</td><td>%5</td><td>%6</td><td>%7</td></tr>")
        .arg(name, open, list, extract, create, edit, crypto);
}

} // namespace

HelpCenter::HelpCenter(Section section, QWidget* parent) : QDialog(parent) {
    setWindowTitle(tr2("Yardım Merkezi", "Help Center"));
    resize(760, 560);
    build(section);
}

void HelpCenter::build(Section section) {
    auto* root = new QVBoxLayout(this);
    auto* title = new QLabel(sectionTitle(section), this);
    title->setObjectName(QStringLiteral("PageTitle"));
    root->addWidget(title);

    if (section == BugReport) {
        auto* intro = new QLabel(sectionBody(BugReport), this);
        intro->setWordWrap(true);
        root->addWidget(intro);
        auto* form = new QFormLayout();
        auto* bugTitle = new QLineEdit(this);
        auto* operation = new QLineEdit(this);
        auto* details = new QPlainTextEdit(this);
        details->setPlaceholderText(tr2("Ne yaptınız, ne oldu?", "What did you do, and what happened?"));
        form->addRow(tr2("Hata başlığı", "Bug title"), bugTitle);
        form->addRow(tr2("İşlem", "Operation"), operation);
        form->addRow(tr2("Açıklama", "Description"), details);
        root->addLayout(form);
        auto* meta = new QLabel(
            tr2("Sürüm: %1\nSistem: %2", "Version: %1\nSystem: %2")
                .arg(QString::fromLatin1(kVersion), QSysInfo::prettyProductName()),
            this);
        meta->setWordWrap(true);
        root->addWidget(meta);
        auto* row = new QHBoxLayout();
        auto* viewLogs = new QPushButton(tr2("Hata kayıtlarını görüntüle", "View logs"), this);
        auto* exportBtn = new QPushButton(tr2("Raporu dışa aktar", "Export report"), this);
        auto* copyBtn = new QPushButton(tr2("Raporu kopyala", "Copy report"), this);
        row->addWidget(viewLogs);
        row->addWidget(exportBtn);
        row->addWidget(copyBtn);
        root->addLayout(row);
        auto buildReport = [bugTitle, operation, details]() {
            return QStringLiteral("FKGames Pack Studio bug report\nVersion: %1\nSystem: %2\nTitle: %3\nOperation: %4\n\n%5\n")
                .arg(QString::fromLatin1(kVersion),
                     QSysInfo::prettyProductName(),
                     bugTitle->text(),
                     operation->text(),
                     details->toPlainText());
        };
        connect(viewLogs, &QPushButton::clicked, this, [this]() {
            QMessageBox::information(this, tr2("Kayıtlar", "Logs"),
                tr2("İşlem kayıtları ana penceredeki İşlem Kayıtları sayfasındadır. Parola veya dosya içeriği rapora eklenmez.",
                    "Operation logs are on the Logs page. Passwords and file contents are not included."));
        });
        connect(exportBtn, &QPushButton::clicked, this, [this, buildReport]() {
            const QString path = QFileDialog::getSaveFileName(this, tr2("Raporu kaydet", "Save report"),
                                                              QStringLiteral("fkgames-bug-report.txt"));
            if (path.isEmpty()) return;
            QFile file(path);
            if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                QMessageBox::warning(this, tr2("Hata", "Error"),
                                     tr2("Rapor yazılamadı.", "The report could not be written."));
                return;
            }
            file.write(buildReport().toUtf8());
            QMessageBox::information(this, tr2("Kaydedildi", "Saved"),
                                     tr2("Rapor yerel dosyaya yazıldı. Otomatik gönderim yoktur.",
                                         "The report was written locally. There is no automatic send."));
        });
        connect(copyBtn, &QPushButton::clicked, this, [buildReport]() {
            QGuiApplication::clipboard()->setText(buildReport());
        });
        return;
    }

    auto* body = new QTextBrowser(this);
    body->setOpenExternalLinks(true);
    body->setHtml(sectionBody(section));
    root->addWidget(body, 1);
    auto* closeBtn = new QPushButton(tr2("Kapat", "Close"), this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    root->addWidget(closeBtn, 0, Qt::AlignRight);
}

QString HelpCenter::sectionTitle(Section section) const {
    switch (section) {
    case Guide: return tr2("Kullanım Kılavuzu", "User Guide");
    case Formats: return tr2("Desteklenen Dosya Formatları", "Supported File Formats");
    case Security: return tr2("Güvenlik ve Şifreleme", "Security and Encryption");
    case Troubleshoot: return tr2("Sorun Giderme", "Troubleshooting");
    case BugReport: return tr2("Hata Bildirimi", "Bug Report");
    case Updates: return tr2("Güncelleme Kontrolü", "Check for Updates");
    case About: return tr2("Hakkında", "About");
    }
    return {};
}

QString HelpCenter::sectionBody(Section section) const {
    const bool en = isEnglish();
    if (section == Guide) {
        return en
            ? QStringLiteral("<p>Welcome to FKGames Pack Studio. This application is a pack management tool for opening, inspecting, editing, extracting and rebuilding Metin2 pack files.</p>"
                             "<h3>Unpack</h3><p>Select a supported pack and view its contents. Verified: Type 2 EIX/EPK and .fkgames v1.</p>"
                             "<h3>Extract</h3><p>Extract one file, selected files, or the whole pack. The source pack is not modified.</p>"
                             "<h3>Create</h3><p>Create a new Type 2 EIX/EPK pair or a .fkgames v1 pack from a folder.</p>"
                             "<h3>Edit</h3><p>On supported formats you can add, remove and replace files, then save as a new pack.</p>"
                             "<h3>Compare</h3><p>Compare two packs by path, size and content hash.</p>"
                             "<h3>Encryption</h3><p>Not available in this build. AES-256-GCM and Argon2id are not implemented.</p>"
                             "<h3>Settings</h3><p>Language, theme and output folders are stored and restored on restart.</p>")
            : QStringLiteral("<p>FKGames Pack Studio'ya hoş geldiniz. Bu uygulama, Metin2 paket dosyalarını açmak, incelemek, düzenlemek, çıkarmak ve yeniden oluşturmak için geliştirilmiş kapsamlı bir paket yönetim aracıdır.</p>"
                             "<h3>Paket Açma</h3><p>Desteklenen paketi seçip içeriğini görüntüleyin. Doğrulananlar: Type 2 EIX/EPK ve .fkgames v1.</p>"
                             "<h3>Dosya Çıkarma</h3><p>Tek dosya, seçilen dosyalar veya tüm paket çıkarılabilir. Kaynak paket değişmez.</p>"
                             "<h3>Paket Oluşturma</h3><p>Bir klasörden yeni Type 2 EIX/EPK çifti veya .fkgames v1 paketi oluşturulabilir.</p>"
                             "<h3>Paket Düzenleme</h3><p>Desteklenen formatlarda dosya ekleme, silme ve değiştirme, ardından yeni paket olarak kaydetme çalışır.</p>"
                             "<h3>Paket Karşılaştırma</h3><p>İki paket yol, boyut ve içerik hash'i ile karşılaştırılır.</p>"
                             "<h3>Şifreleme</h3><p>Bu sürümde yok. AES-256-GCM ve Argon2id uygulanmadı.</p>"
                             "<h3>Ayarlar</h3><p>Dil, tema ve çıktı klasörleri saklanır ve yeniden açılışta geri yüklenir.</p>");
    }
    if (section == Formats) {
        const QString yes = en ? QStringLiteral("Supported") : QStringLiteral("Destekleniyor");
        const QString no = en ? QStringLiteral("Not supported") : QStringLiteral("Henüz desteklenmiyor");
        const QString partial = en ? QStringLiteral("Partial") : QStringLiteral("Kısmen destekleniyor");
        QString table = en
            ? QStringLiteral("<p>Format support is decided by the file structure, not the extension.</p>"
                             "<table border='1' cellspacing='0' cellpadding='4'><tr><th>Format</th><th>Open</th><th>List</th><th>Extract</th><th>Create</th><th>Edit</th><th>Encrypt</th></tr>")
            : QStringLiteral("<p>Format desteği, uzantıya göre değil, dosya yapısının çözülmesine göre belirlenir.</p>"
                             "<table border='1' cellspacing='0' cellpadding='4'><tr><th>Format</th><th>Açma</th><th>Liste</th><th>Çıkarma</th><th>Oluşturma</th><th>Düzenleme</th><th>Şifreleme</th></tr>");
        table += statusLine(QStringLiteral("EIX/EPK Type 2"), yes, yes, yes, yes, yes, no);
        table += statusLine(QStringLiteral(".fkgames v1"), yes, yes, yes, yes, partial, no);
        table += statusLine(QStringLiteral("root / locale"), no, no, no, no, no, no);
        table += statusLine(QStringLiteral("root.pak"), no, no, no, no, no, no);
        table += statusLine(QStringLiteral(".mdp / .mdx"), no, no, no, no, no, no);
        table += statusLine(QStringLiteral(".anka2 / .x2 / .y"), no, no, no, no, no, no);
        table += QStringLiteral("</table>");
        table += en
            ? QStringLiteral("<p>Unknown formats are not listed as supported. A missing key or unverified structure is a hard stop.</p>")
            : QStringLiteral("<p>Bilinmeyen formatlar destekleniyor olarak listelenmez. Eksik anahtar veya doğrulanmamış yapı destek anlamına gelmez.</p>");
        return table;
    }
    if (section == Security) {
        return en
            ? QStringLiteral("<p>FKGames Pack Studio keeps source packs unchanged and writes through temporary files. Encryption is shown as available only when it is implemented and tested.</p>"
                             "<p>AES-256-GCM, Argon2id, HKDF and encrypted .fkgames are not implemented in this build. The encryption page stays disabled.</p>"
                             "<p>Keep your password safe. If you lose it, an encrypted pack cannot be recovered. FKGames Pack Studio cannot recover a lost password.</p>")
            : QStringLiteral("<p>FKGames Pack Studio kaynak paketleri değiştirmez ve yazmayı geçici dosya üzerinden yapar. Şifreleme yalnızca uygulandıysa ve test edildiyse kullanılabilir gösterilir.</p>"
                             "<p>AES-256-GCM, Argon2id, HKDF ve şifreli .fkgames bu sürümde uygulanmadı. Şifreleme sayfası kapalı kalır.</p>"
                             "<p>Parolanızı güvenli bir yerde saklayın. Parolanızı kaybetmeniz durumunda şifrelenmiş paketinizin içeriğine erişemeyebilirsiniz. FKGames Pack Studio parolanızı sizin yerinize kurtaramaz.</p>");
    }
    if (section == Troubleshoot) {
        return en
            ? QStringLiteral("<h3>Pack will not open</h3><p>Confirm it is Type 2 EIX/EPK or .fkgames v1. Other extensions are not readers yet.</p>"
                             "<h3>Invalid pack</h3><p>The file may be truncated or a different format. The reader refuses it instead of guessing.</p>"
                             "<h3>Password error</h3><p>Encrypted packs are not supported in this build, so a password cannot unlock them.</p>"
                             "<h3>Extract failed</h3><p>Check the destination folder permissions and free disk space.</p>"
                             "<h3>Overwrite warning</h3><p>The target already has a file. Confirm before replacing it.</p>"
                             "<h3>Long operation</h3><p>Large packs take time. The work runs off the UI thread and can be cancelled.</p>"
                             "<h3>Unexpected close</h3><p>Export the logs from the Logs page and include them in a local bug report.</p>")
            : QStringLiteral("<h3>Paket açılamıyor</h3><p>Dosyanın Type 2 EIX/EPK veya .fkgames v1 olduğunu kontrol edin. Diğer uzantılar henüz okuyucu değildir.</p>"
                             "<h3>Geçersiz paket</h3><p>Dosya eksik veya farklı bir format olabilir. Okuyucu tahmin etmez, reddeder.</p>"
                             "<h3>Parola hatası</h3><p>Şifreli paket bu sürümde desteklenmez. Parola ile açılamaz.</p>"
                             "<h3>Dosya çıkarılamıyor</h3><p>Hedef klasör izinlerini ve boş disk alanını kontrol edin.</p>"
                             "<h3>Üzerine yazma uyarısı</h3><p>Hedefte aynı dosya var. Değiştirmeden önce onay istenir.</p>"
                             "<h3>İşlem uzun sürüyor</h3><p>Büyük paketlerde süre uzar. İşlem arayüzü kilitlemez ve iptal edilebilir.</p>"
                             "<h3>Uygulama kapandı</h3><p>İşlem Kayıtları sayfasından kaydı dışa aktarın ve yerel hata raporuna ekleyin.</p>");
    }
    if (section == Updates) {
        return en
            ? QStringLiteral("<p>Current version: 3.0.0</p>"
                             "<p>Update checking is not connected. This build does not contact GitHub Releases and will not claim that you are up to date.</p>"
                             "<p>No automatic install is performed.</p>")
            : QStringLiteral("<p>Mevcut sürüm: 3.0.0</p>"
                             "<p>Güncelleme kontrolü bağlı değil. Bu sürüm GitHub Releases'a bakmaz ve güncel olduğunuzu söylemez.</p>"
                             "<p>Otomatik kurulum yapılmaz.</p>");
    }
    if (section == About) {
        return en
            ? QStringLiteral("<h2>FKGames Pack Studio</h2><p>Metin2 Pack Management Platform</p>"
                             "<p>FKGames Pack Studio is a desktop application for managing, inspecting, editing and rebuilding Metin2 pack files.</p>"
                             "<p>Developer: FKGames<br>Version: 3.0.0<br>Platform: Windows 64-bit<br>Technology: C++, Qt<br>Languages: Turkish / English</p>"
                             "<p>© FKGames. All rights reserved.</p>")
            : QStringLiteral("<h2>FKGames Pack Studio</h2><p>Metin2 Paket Yönetim Platformu</p>"
                             "<p>FKGames Pack Studio, Metin2 paket dosyalarını yönetmek, incelemek, düzenlemek ve güvenli şekilde yeniden oluşturmak amacıyla geliştirilen profesyonel bir masaüstü yazılımıdır.</p>"
                             "<p>Geliştirici: FKGames<br>Sürüm: 3.0.0<br>Platform: Windows 64-bit<br>Teknoloji: C++, Qt<br>Dil desteği: Türkçe / English</p>"
                             "<p>© FKGames. Tüm hakları saklıdır.</p>");
    }
    return {};
}

} // namespace fkgames
