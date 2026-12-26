#include "ui/I18n.h"
#include "ui/Messages.h"
#include "ui/pages/ConvertPage.h"
#include "ui/widgets/Confirm.h"

#include "format/eter/EixEpkReader.h"
#include "format/fkgames/FkGamesWriter.h"
#include "ui/widgets/StatusBanner.h"
#include "util/Logger.h"
#include "util/NameEncoding.h"

#include <QByteArray>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QThread>
#include <string>
#include <QVBoxLayout>


namespace {

// QByteArray geçici nesnesinden string_view üretmez.
// toUtf8() sonucu sahip olunan std::string'e kopyalanır.
std::string utf8Log(const QString& text) {
    const QByteArray bytes = text.toUtf8();
    return std::string(bytes.constData(), static_cast<std::size_t>(bytes.size()));
}

} // namespace

namespace fkgames::ui {

ConvertPage::ConvertPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    auto* title = new QLabel(msg("Paket Dönüştür"), this);
    title->setObjectName(QStringLiteral("PageTitle"));
    auto* sub = new QLabel(
        QStringLiteral("Desteklenen paket formatlarını FKGames özel paket formatına dönüştürün."),
        this);
    sub->setObjectName(QStringLiteral("PageSubtitle"));
    sub->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(sub);


    eix_ = new QLineEdit(this);
    eix_->setPlaceholderText(tr2("Kaynak .eix", "Source .eix"));
    out_ = new QLineEdit(this);
    out_->setPlaceholderText(tr2("Çıktı .fkgames", "Output .fkgames"));
    auto* pickEix = new QPushButton(msg("EIX seç"), this);
    auto* pickOut = new QPushButton(tr2("Kaydet", "Save"), this);
    auto* go = new QPushButton(tr2("Dönüştür", "Convert"), this);
    go->setObjectName(QStringLiteral("PrimaryButton"));

    auto* r1 = new QHBoxLayout();
    r1->addWidget(eix_, 1);
    r1->addWidget(pickEix);
    auto* r2 = new QHBoxLayout();
    r2->addWidget(out_, 1);
    r2->addWidget(pickOut);
    root->addLayout(r1);
    root->addLayout(r2);
    root->addWidget(go, 0, Qt::AlignLeft);
    root->addStretch();

    connect(pickEix, &QPushButton::clicked, this, [this]() {
        const auto p = QFileDialog::getOpenFileName(this, QStringLiteral("EIX"), {},
                                                    QStringLiteral("EIX (*.eix);;Tüm Dosyalar (*.*)"));
        if (!p.isEmpty()) {
            eix_->setText(p);
            const QFileInfo info(p);
            if (out_->text().trimmed().isEmpty())
                out_->setText(info.dir().filePath(info.completeBaseName() + ".fkgames"));
        }
    });
    connect(pickOut, &QPushButton::clicked, this, [this]() {
        const auto p = QFileDialog::getSaveFileName(this, QStringLiteral(".fkgames"), {},
                                                    QStringLiteral("FKGames (*.fkgames)"));
        if (!p.isEmpty()) out_->setText(p);
    });
    connect(go, &QPushButton::clicked, this, [this, go]() {
        if (eix_->text().isEmpty() || out_->text().isEmpty()) {
            QMessageBox::warning(this, tr2("Dönüştür", "Convert"),
                                 QStringLiteral("Kaynak ve çıktı seçin."));
            return;
        }
        const QString eix = eix_->text();
        const QString out = out_->text();
        if (QFileInfo::exists(out)) {
            if (!confirmAction(this, msg("Üzerine yaz"),
                               QStringLiteral("Hedef dosya var:\n%1").arg(out))) return;
        }
        if (!confirmAction(this, tr2("Dönüştür", "Convert"),
                           QStringLiteral("Kaynak: %1\nÇıktı: %2").arg(eix, out))) return;
        go->setEnabled(false);
        auto* result = new QString;
        auto* thread = QThread::create([eix, out, result]() {
            try {
                fkgames::EixEpkReader reader;
                const QFileInfo info(eix);
                const auto epk = info.dir().filePath(info.completeBaseName() +
                                                     QStringLiteral(".epk"));
                if (!QFileInfo::exists(epk)) {
                    *result = QStringLiteral("HATA: Aynı klasörde eşleşen EPK bulunamadı:\n%1").arg(epk);
                    fkgames::Logger::error(utf8Log(*result));
                    return;
                }
                auto opened = reader.open(std::filesystem::path(eix.toStdWString()),
                                          std::filesystem::path(epk.toStdWString()));
                if (!opened) {
                    *result = QString::fromStdString("HATA: " + opened.error().message);
                    fkgames::Logger::error(utf8Log(*result));
                    return;
                }
                std::vector<fkgames::FkFile> files;
                for (const auto& rec : reader.index().records) {
                    if (rec.type != 2) {
                        *result = QStringLiteral("HATA: Yalnızca Type 2 desteklenir. id=%1").arg(rec.id);
                        fkgames::Logger::error(utf8Log(*result));
                        return;
                    }
                    auto data = reader.extractEntry(rec.id);
                    if (!data) {
                        *result = QString::fromStdString("HATA: " + data.error().message);
                        fkgames::Logger::error(utf8Log(*result));
                        return;
                    }
                    fkgames::FkFile f;
                    f.name = fkgames::decodePackNameToUtf8(rec.name);
                    f.data = std::move(data.value());
                    files.push_back(std::move(f));
                }
                auto written = fkgames::FkGamesWriter{}.writeFiles(
                    files, std::filesystem::path(out.toStdWString()));
                if (!written) {
                    *result = QString::fromStdString("HATA: " + written.error().message);
                    fkgames::Logger::error(utf8Log(*result));
                    return;
                }
                const QFileInfo writtenInfo(out);
                if (!writtenInfo.exists() || writtenInfo.size() <= 0) {
                    *result = QStringLiteral("HATA: Çıktı dosyası oluşmadı: %1").arg(out);
                    fkgames::Logger::error(utf8Log(*result));
                    return;
                }
                *result = QStringLiteral("%1 dosya yazıldı.\n%2\nBoyut: %3 bayt. İstemci bu dosyayı okumaz.")
                              .arg(files.size())
                              .arg(out)
                              .arg(writtenInfo.size());
                fkgames::Logger::info(utf8Log(*result));
            } catch (const std::exception& ex) {
                *result = QStringLiteral("HATA: %1").arg(QString::fromUtf8(ex.what()));
            }
        });
        connect(thread, &QThread::finished, this, [this, go, thread, result]() {
            go->setEnabled(true);
            if (result->startsWith(QStringLiteral("HATA:"))) {
                QMessageBox::warning(this, tr2("Dönüştür", "Convert"), *result);
            } else {
                QMessageBox::information(this, tr2("Dönüştür", "Convert"), *result);
            }
            delete result;
            thread->deleteLater();
        });
        thread->start();
    });
}

void ConvertPage::retranslate() {
    if (auto* title = findChild<QLabel*>(QStringLiteral("PageTitle")))
        title->setText(tr2("Paket Dönüştür", "Convert"));
    if (auto* sub = findChild<QLabel*>(QStringLiteral("PageSubtitle")))
        sub->setText(tr2("Desteklenen paket formatlarını FKGames özel paket formatına dönüştürün.",
                         "Convert a supported pack to the FKGames format."));
    const auto buttons = findChildren<QPushButton*>();
    for (auto* b : buttons) {
        const auto tx = b->text();
        if (tx.contains(QStringLiteral("EIX")) || tx.contains(QStringLiteral("Select")))
            b->setText(tr2("EIX seç", "Select EIX"));
        else if (tx.contains(tr2("Kaydet", "Save")) || tx == QStringLiteral("Save"))
            b->setText(tr2("Kaydet", "Save"));
        else if (tx.contains(tr2("Dönüştür", "Convert")) || tx == QStringLiteral("Convert"))
            b->setText(tr2("Dönüştür", "Convert"));
    }
}

} // namespace fkgames::ui
