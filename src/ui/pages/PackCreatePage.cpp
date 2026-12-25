#include "ui/pages/PackCreatePage.h"
#include "ui/widgets/Confirm.h"

#include "format/eter/EixEpkWriter.h"
#include "ui/widgets/StatusBanner.h"
#include "util/Logger.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QFileDialog>
#include <QDir>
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

PackCreatePage::PackCreatePage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    auto* title = new QLabel(QStringLiteral("Paket Oluştur"), this);
    title->setObjectName(QStringLiteral("PageTitle"));
    auto* sub = new QLabel(
        QStringLiteral("Bir klasördeki dosyalardan yeni Metin2 EIX/EPK paketi oluşturun."),
        this);
    sub->setObjectName(QStringLiteral("PageSubtitle"));
    sub->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(sub);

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
    addRow(QStringLiteral("Kaynak klasör"), sourceEdit_, QStringLiteral("Klasör..."),
           &PackCreatePage::pickSource);
    addRow(QStringLiteral("Çıktı .eix yolu"), outputEdit_, QStringLiteral("Kaydet..."),
           &PackCreatePage::pickOutput);
    epkEdit_ = new QLineEdit(this);
    epkEdit_->setReadOnly(true);
    epkEdit_->setPlaceholderText(QStringLiteral("Eş EPK otomatik oluşturulur"));
    root->addWidget(epkEdit_);

    auto* enc = new QCheckBox(
        QStringLiteral("AES-256-GCM (uygulanmadı)"), this);
    enc->setChecked(false);
    enc->setEnabled(false);
    enc->setToolTip(QStringLiteral(
        "AES uygulanmadı. Type 2 XTEA kullanır. Bu kutu işlemi değiştirmez."));
    root->addWidget(enc);

    packBtn_ = new QPushButton(QStringLiteral("Paketle"), this);
    packBtn_->setToolTip(QStringLiteral("Type 2 EIX/EPK oluştur"));
    root->addWidget(packBtn_, 0, Qt::AlignLeft);
    status_ = new QLabel(QStringLiteral("Hazır değil: klasör ve çıktı seçin."), this);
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
    const auto dir = QFileDialog::getExistingDirectory(this, QStringLiteral("Kaynak klasör"));
    if (!dir.isEmpty()) {
        sourceEdit_->setText(dir);
        if (!outputManual_) {
            const QFileInfo info(dir);
            const auto base = QDir(info.dir().absolutePath()).filePath(info.fileName());
            outputEdit_->setText(base + ".eix");
            epkEdit_->setText(base + ".epk");
        }
    }
}

void PackCreatePage::pickOutput() {
    const auto path = QFileDialog::getSaveFileName(
        this, QStringLiteral("EIX kaydet"), QString(), QStringLiteral("EIX (*.eix)"));
    if (!path.isEmpty()) {
        auto out = path;
        if (!out.endsWith(".eix", Qt::CaseInsensitive)) out += ".eix";
        outputManual_ = true;
        outputEdit_->setText(out);
        QString epk = out;
        if (epk.endsWith(".eix", Qt::CaseInsensitive)) epk.chop(4);
        epk += ".epk";
        epkEdit_->setText(epk);
    }
}

void PackCreatePage::startCreate() {
    if (busy_) return;
    const auto src = sourceEdit_->text().trimmed();
    auto out = outputEdit_->text().trimmed();
    if (src.isEmpty() || out.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Paket Oluştur"),
                             QStringLiteral("Kaynak klasör ve EIX yolu gerekli."));
        return;
    }
    if (!out.endsWith(".eix", Qt::CaseInsensitive)) out += ".eix";
    QString epk = out;
    if (epk.endsWith(".eix", Qt::CaseInsensitive)) epk.chop(4);
    epk += ".epk";
    outputEdit_->setText(out);
    epkEdit_->setText(epk);
    if (QFileInfo::exists(out) || QFileInfo::exists(epk)) {
        if (!confirmAction(this, QStringLiteral("Üzerine yaz"),
                           QStringLiteral("Hedef dosya var:\n%1\n%2").arg(out, epk))) return;
    }
    if (!confirmAction(this, QStringLiteral("Paket Oluştur"),
                       QStringLiteral("Kaynak: %1\nEIX: %2\nEPK: %3").arg(src, out, epk))) return;
    setBusy(true);
    status_->setText(QStringLiteral("Yazılıyor..."));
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
    QMessageBox::warning(this, QStringLiteral("Paket Oluştur"), message);
}

void PackCreatePage::setBusy(bool busy) {
    busy_ = busy;
    packBtn_->setEnabled(!busy);
    sourceEdit_->setEnabled(!busy);
    outputEdit_->setEnabled(!busy);
    epkEdit_->setEnabled(!busy);
}

} // namespace fkgames::ui
