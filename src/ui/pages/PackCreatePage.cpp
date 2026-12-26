#include "ui/I18n.h"
#include "ui/Messages.h"
#include "ui/pages/PackCreatePage.h"
#include "ui/widgets/Confirm.h"

#include "format/eter/EixEpkWriter.h"
#include "format/fkgames/FkGamesWriter.h"
#include "ui/widgets/StatusBanner.h"
#include "util/Logger.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QFileDialog>
#include <QSettings>
#include <QDir>
#include <filesystem>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace fkgames::ui {

PackCreateWorker::PackCreateWorker(QObject* parent) : QObject(parent) {}

void PackCreateWorker::create(const QString& sourceDir, const QString& eixOut,
                               const QString& epkOut) {
    try {
        fkgames::EixEpkWriter writer;
        auto result = writer.write(sourceDir.toStdString(), eixOut.toStdString(),
                                   epkOut.toStdString(), {});
        if (!result) {
            emit failed(QString::fromStdString(result.error().message));
            return;
        }
        emit finishedOk(QStringLiteral("Type 2 paket yazıldı:\n%1\n%2").arg(eixOut, epkOut));
    } catch (const std::exception& ex) {
        emit failed(QString::fromUtf8(ex.what()));
    }
}

void PackCreateWorker::createFk(const QString& sourceDir, const QString& fkOut) {
    try {
        fkgames::FkGamesWriter writer;
        auto result = writer.write(std::filesystem::path(sourceDir.toStdWString()),
                                   std::filesystem::path(fkOut.toStdWString()), {});
        if (!result) {
            emit failed(QString::fromStdString(result.error().message));
            return;
        }
        emit finishedOk(QStringLiteral(".fkgames yazıldı:\n%1").arg(fkOut));
    } catch (const std::exception& ex) {
        emit failed(QString::fromUtf8(ex.what()));
    }
}

PackCreatePage::PackCreatePage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    auto* title = new QLabel(msg("Paket Oluştur"), this);
    title->setObjectName(QStringLiteral("PageTitle"));
    auto* sub = new QLabel(
        msg("Bir klasördeki dosyalardan yeni Metin2 EIX/EPK paketi oluşturun."),
        this);
    sub->setObjectName(QStringLiteral("PageSubtitle"));
    sub->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(sub);
    formatBox_ = new QComboBox(this);
    formatBox_->addItem(QStringLiteral("EIX/EPK Type 2"), QStringLiteral("eix"));
    formatBox_->addItem(QStringLiteral(".fkgames v1"), QStringLiteral("fkgames"));
    root->addWidget(formatBox_);
    connect(formatBox_, &QComboBox::currentIndexChanged, this, [this](int) {
        const bool fk = formatBox_->currentData().toString() == QStringLiteral("fkgames");
        epkEdit_->setVisible(!fk);
        outputEdit_->setPlaceholderText(fk ? msg("Çıktı .fkgames yolu")
                                           : msg("Çıktı .eix yolu"));
        if (!outputManual_ && !sourceEdit_->text().isEmpty()) pickSource();
    });

    auto addRow = [&](const QString& ph, QLineEdit*& edit, const QString& btnText,
                      auto slot) {
        auto* row = new QHBoxLayout();
        edit = new QLineEdit(this);
        edit->setPlaceholderText(ph);
        auto* btn = new QPushButton(btnText, this);
        btn->setObjectName(QStringLiteral("SecondaryButton"));
        connect(btn, &QPushButton::clicked, this, slot);
        row->addWidget(edit, 1);
        row->addWidget(btn);
        root->addLayout(row);
    };
    addRow(msg("Kaynak klasör"), sourceEdit_, msg("Klasör..."),
           &PackCreatePage::pickSource);
    addRow(msg("Çıktı .eix yolu"), outputEdit_, msg("Kaydet..."),
           &PackCreatePage::pickOutput);
    epkEdit_ = new QLineEdit(this);
    epkEdit_->setReadOnly(true);
    epkEdit_->setPlaceholderText(msg("Eş EPK otomatik oluşturulur"));
    root->addWidget(epkEdit_);

    auto* enc = new QCheckBox(
        msg("AES-256-GCM (uygulanmadı)"), this);
    enc->setChecked(false);
    enc->setEnabled(false);
    enc->setToolTip(QStringLiteral(
        "AES uygulanmadı. Type 2 XTEA kullanır. Bu kutu işlemi değiştirmez."));
    root->addWidget(enc);

    packBtn_ = new QPushButton(tr2("Paketle", "Pack"), this);
    packBtn_->setToolTip(msg("Type 2 EIX/EPK oluştur"));
    root->addWidget(packBtn_, 0, Qt::AlignLeft);
    status_ = new QLabel(msg("Hazır değil: klasör ve çıktı seçin."), this);
    root->addWidget(status_);
    root->addStretch();
    connect(packBtn_, &QPushButton::clicked, this, &PackCreatePage::startCreate);

    thread_ = new QThread(nullptr);
    worker_ = new PackCreateWorker();
    worker_->moveToThread(thread_);
    connect(worker_, &PackCreateWorker::finishedOk, this, &PackCreatePage::onOk);
    connect(worker_, &PackCreateWorker::failed, this, &PackCreatePage::onFailed);
    thread_->start();
}

PackCreatePage::~PackCreatePage() { shutdownWorker(); }

void PackCreatePage::shutdownWorker() {
    if (!thread_) return;
    disconnect(worker_, nullptr, this, nullptr);
    thread_->quit();
    if (!thread_->wait(8000)) {
        QObject::connect(thread_, &QThread::finished, qApp,
                         [thread = thread_, worker = worker_]() {
                             thread->wait();
                             delete worker;
                             delete thread;
                         },
                         Qt::QueuedConnection);
        thread_ = nullptr;
        worker_ = nullptr;
        return;
    }
    delete worker_;
    delete thread_;
    worker_ = nullptr;
    thread_ = nullptr;
}

void PackCreatePage::pickSource() {
    const auto dir = QFileDialog::getExistingDirectory(this, msg("Kaynak klasör"));
    if (!dir.isEmpty()) {
        sourceEdit_->setText(dir);
        if (!outputManual_) {
            QSettings prefs(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
            const QString outDir = prefs.value(QStringLiteral("outputDir")).toString();
            const QFileInfo info(dir);
            const QString folder = outDir.isEmpty() ? info.dir().absolutePath() : outDir;
            const auto base = QDir(folder).filePath(info.fileName());
            const bool fk = formatBox_ && formatBox_->currentData().toString() == QStringLiteral("fkgames");
            outputEdit_->setText(base + (fk ? ".fkgames" : ".eix"));
            epkEdit_->setText(fk ? QString() : base + ".epk");
            epkEdit_->setVisible(!fk);
        }
    }
}

void PackCreatePage::pickOutput() {
    const bool fk = formatBox_ && formatBox_->currentData().toString() == QStringLiteral("fkgames");
    const auto path = QFileDialog::getSaveFileName(
        this, fk ? QStringLiteral(".fkgames kaydet") : QStringLiteral("EIX kaydet"), QString(),
        fk ? QStringLiteral("FKGames (*.fkgames)") : QStringLiteral("EIX (*.eix)"));
    if (!path.isEmpty()) {
        auto out = path;
        if (fk) {
            if (!out.endsWith(".fkgames", Qt::CaseInsensitive)) out += ".fkgames";
            outputManual_ = true;
            outputEdit_->setText(out);
            epkEdit_->clear();
            epkEdit_->setVisible(false);
        } else {
            if (!out.endsWith(".eix", Qt::CaseInsensitive)) out += ".eix";
            outputManual_ = true;
            outputEdit_->setText(out);
            QString epk = out;
            if (epk.endsWith(".eix", Qt::CaseInsensitive)) epk.chop(4);
            epk += ".epk";
            epkEdit_->setText(epk);
            epkEdit_->setVisible(true);
        }
    }
}

void PackCreatePage::startCreate() {
    if (busy_) return;
    const auto src = sourceEdit_->text().trimmed();
    auto out = outputEdit_->text().trimmed();
    if (src.isEmpty() || out.isEmpty()) {
        QMessageBox::warning(this, msg("Paket Oluştur"),
                             msg("Kaynak klasör ve EIX yolu gerekli."));
        return;
    }
    const bool fk = formatBox_ && formatBox_->currentData().toString() == QStringLiteral("fkgames");
    if (fk) {
        if (!out.endsWith(".fkgames", Qt::CaseInsensitive)) out += ".fkgames";
        outputEdit_->setText(out);
        if (QFileInfo::exists(out)) {
            if (!confirmAction(this, msg("Üzerine yaz"),
                               QStringLiteral("Hedef dosya var:\n%1").arg(out))) return;
        }
        if (!confirmAction(this, msg("Paket Oluştur"),
                           QStringLiteral("Kaynak: %1\n.fkgames: %2").arg(src, out))) return;
        setBusy(true);
        status_->setText(msg("Yazılıyor..."));
        QMetaObject::invokeMethod(worker_, "createFk", Qt::QueuedConnection,
                                  Q_ARG(QString, src), Q_ARG(QString, out));
        return;
    }
    if (!out.endsWith(".eix", Qt::CaseInsensitive)) out += ".eix";
    QString epk = out;
    if (epk.endsWith(".eix", Qt::CaseInsensitive)) epk.chop(4);
    epk += ".epk";
    outputEdit_->setText(out);
    epkEdit_->setText(epk);
    if (QFileInfo::exists(out) || QFileInfo::exists(epk)) {
        if (!confirmAction(this, msg("Üzerine yaz"),
                           QStringLiteral("Hedef dosya var:\n%1\n%2").arg(out, epk))) return;
    }
    if (!confirmAction(this, msg("Paket Oluştur"),
                       QStringLiteral("Kaynak: %1\nEIX: %2\nEPK: %3").arg(src, out, epk))) return;
    setBusy(true);
    status_->setText(msg("Yazılıyor..."));
    QMetaObject::invokeMethod(worker_, "create", Qt::QueuedConnection,
                              Q_ARG(QString, src), Q_ARG(QString, out), Q_ARG(QString, epk));
}

void PackCreatePage::onOk(const QString& summary) {
    setBusy(false);
    status_->setText(summary);
    fkgames::Logger::info(summary.toStdString());
}

void PackCreatePage::onFailed(const QString& message) {
    setBusy(false);
    status_->setText(message);
    fkgames::Logger::error(message.toStdString());
    QMessageBox::warning(this, msg("Paket Oluştur"), message);
}

void PackCreatePage::setBusy(bool busy) {
    busy_ = busy;
    packBtn_->setEnabled(!busy);
    sourceEdit_->setEnabled(!busy);
    outputEdit_->setEnabled(!busy);
    epkEdit_->setEnabled(!busy);
}

} // namespace fkgames::ui


void PackCreatePage::retranslate() {
    if (auto* title = findChild<QLabel*>(QStringLiteral("PageTitle")))
        title->setText(tr2("Paket Oluştur", "Create Pack"));
    if (auto* sub = findChild<QLabel*>(QStringLiteral("PageSubtitle")))
        sub->setText(tr2("Bir klasörden Type 2 EIX/EPK çifti veya tek .fkgames paketi oluşturun.",
                         "Create a Type 2 EIX/EPK pair or a single .fkgames from a folder."));
    if (sourceEdit_) sourceEdit_->setPlaceholderText(tr2("Kaynak klasör", "Source folder"));
    if (outputEdit_) outputEdit_->setPlaceholderText(tr2("Çıktı yolu", "Output path"));
    if (epkEdit_) epkEdit_->setPlaceholderText(tr2("Eş EPK otomatik oluşturulur", "Matching EPK is created automatically"));
    if (packBtn_) packBtn_->setText(tr2("Paketle", "Pack"));
    if (formatBox_) {
        const int i = formatBox_->currentIndex();
        formatBox_->setItemText(0, tr2("EIX/EPK Type 2", "EIX/EPK Type 2"));
        formatBox_->setItemText(1, tr2(".fkgames v1", ".fkgames v1"));
        formatBox_->setCurrentIndex(i);
    }
}

