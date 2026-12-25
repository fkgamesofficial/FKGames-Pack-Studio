#include "ui/pages/BatchPage.h"
#include "ui/widgets/Confirm.h"

#include "engine/BatchProcessor.h"
#include "ui/widgets/StatusBanner.h"
#include "util/Logger.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMetaObject>
#include <QPushButton>
#include <QVBoxLayout>

namespace fkgames::ui {

BatchWorker::BatchWorker(QObject* parent) : QObject(parent) {}

void BatchWorker::extractFolder(const QString& folder, const QString& output) {
    try {
        QDir dir(folder);
        const auto eixs = dir.entryInfoList({QStringLiteral("*.eix")}, QDir::Files);
        if (eixs.isEmpty()) {
            emit failed(QStringLiteral("Klasörde .eix yok."));
            return;
        }
        std::vector<std::filesystem::path> packs;
        for (const auto& info : eixs) packs.push_back(info.absoluteFilePath().toStdString());
        fkgames::BatchProcessor batch;
        auto result = batch.extractMany(packs, output.toStdString(), nullptr);
        if (!result) {
            emit failed(QString::fromStdString(result.error().message));
            return;
        }
        QStringList rows;
        for (const auto& item : result.value()) {
            rows << QStringLiteral("%1  %2  %3")
                        .arg(item.success ? QStringLiteral("OK") : QStringLiteral("HATA"),
                             QString::fromStdString(item.path.filename().string()),
                             QString::fromStdString(item.message));
        }
        emit finishedOk(rows);
    } catch (const std::exception& ex) {
        emit failed(QString::fromUtf8(ex.what()));
    }
}

BatchPage::BatchPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    auto* title = new QLabel(QStringLiteral("Toplu İşlemler"), this);
    title->setObjectName(QStringLiteral("PageTitle"));
    auto* sub = new QLabel(
        QStringLiteral("Birden fazla paket üzerinde aynı işlemleri toplu olarak gerçekleştirin."), this);
    sub->setObjectName(QStringLiteral("PageSubtitle"));
    sub->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(sub);

    auto add = [&](const QString& ph, QLineEdit*& edit, const QString& label, auto slot) {
        auto* row = new QHBoxLayout();
        edit = new QLineEdit(this);
        edit->setPlaceholderText(ph);
        auto* btn = new QPushButton(label, this);
        btn->setObjectName(QStringLiteral("SecondaryButton"));
        connect(btn, &QPushButton::clicked, this, slot);
        row->addWidget(edit, 1);
        row->addWidget(btn);
        root->addLayout(row);
    };
    add(QStringLiteral("EIX klasörü"), folderEdit_, QStringLiteral("Klasör..."),
        &BatchPage::pickFolder);
    add(QStringLiteral("Çıktı klasörü"), outputEdit_, QStringLiteral("Çıktı..."),
        &BatchPage::pickOutput);
    btn_ = new QPushButton(QStringLiteral("Toplu işlem başlat"), this);
    root->addWidget(btn_, 0, Qt::AlignLeft);
    list_ = new QListWidget(this);
    root->addWidget(list_, 1);
    status_ = new QLabel(this);
    root->addWidget(status_);
    connect(btn_, &QPushButton::clicked, this, &BatchPage::startBatch);

    thread_ = new QThread(nullptr);
    worker_ = new BatchWorker();
    worker_->moveToThread(thread_);
    connect(worker_, &BatchWorker::finishedOk, this, &BatchPage::onOk);
    connect(worker_, &BatchWorker::failed, this, &BatchPage::onFailed);
    thread_->start();
}

BatchPage::~BatchPage() {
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
        return;
    }
    delete worker_;
    delete thread_;
}

void BatchPage::pickFolder() {
    const auto d = QFileDialog::getExistingDirectory(this, QStringLiteral("EIX klasörü"));
    if (!d.isEmpty()) folderEdit_->setText(d);
}
void BatchPage::pickOutput() {
    const auto d = QFileDialog::getExistingDirectory(this, QStringLiteral("Çıktı klasörü"));
    if (!d.isEmpty()) outputEdit_->setText(d);
}
void BatchPage::startBatch() {
    if (folderEdit_->text().isEmpty() || outputEdit_->text().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Toplu İşlemler"),
                             QStringLiteral("Klasör ve çıktı gerekli."));
        return;
    }
    if (!confirmAction(this, QStringLiteral("Toplu işlem"),
                       QStringLiteral("Kaynak: %1\nHedef: %2")
                           .arg(folderEdit_->text(), outputEdit_->text()))) return;
    btn_->setEnabled(false);
    QMetaObject::invokeMethod(worker_, "extractFolder", Qt::QueuedConnection,
                              Q_ARG(QString, folderEdit_->text()),
                              Q_ARG(QString, outputEdit_->text()));
}
void BatchPage::onOk(const QStringList& rows) {
    btn_->setEnabled(true);
    list_->clear();
    list_->addItems(rows);
    status_->setText(QStringLiteral("Tamam"));
    fkgames::Logger::info("Toplu çıkarma tamam");
}
void BatchPage::onFailed(const QString& message) {
    btn_->setEnabled(true);
    status_->setText(message);
    fkgames::Logger::error(message.toStdString());
    QMessageBox::warning(this, QStringLiteral("Toplu İşlemler"), message);
}

} // namespace fkgames::ui
