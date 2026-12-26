#include "ui/I18n.h"
#include "ui/Messages.h"
#include "ui/pages/ComparePage.h"

#include "compare/PackComparer.h"
#include "ui/widgets/StatusBanner.h"
#include "util/Logger.h"

#include <QCoreApplication>
#include <QFileDialog>
#include <filesystem>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMetaObject>
#include <QPushButton>
#include <QVBoxLayout>

namespace fkgames::ui {

CompareWorker::CompareWorker(QObject* parent) : QObject(parent) {}

void CompareWorker::compare(const QString& a, const QString& b) {
    try {
        fkgames::PackComparer comparer;
        auto diff = comparer.compare(std::filesystem::path(a.toStdWString()), std::filesystem::path(b.toStdWString()));
        if (!diff) {
            emit failed(QString::fromStdString(diff.error().message));
            return;
        }
        QStringList rows;
        int added = 0, removed = 0, modified = 0;
        for (const auto& e : diff.value()) {
            QString kind = msg("aynı");
            if (e.kind == fkgames::DiffKind::Added) { kind = QStringLiteral("eklenen"); ++added; }
            else if (e.kind == fkgames::DiffKind::Removed) { kind = QStringLiteral("silinen"); ++removed; }
            else if (e.kind == fkgames::DiffKind::Modified) { kind = msg("değişen"); ++modified; }
            rows << QStringLiteral("%1  %2").arg(kind, QString::fromStdString(e.path));
        }
        rows.prepend(msg("Eklenen %1, silinen %2, değişen %3")
                         .arg(added).arg(removed).arg(modified));
        emit finishedOk(rows);
    } catch (const std::exception& ex) {
        emit failed(QString::fromUtf8(ex.what()));
    }
}

ComparePage::ComparePage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    auto* title = new QLabel(tr2("Karşılaştır", "Compare"), this);
    title->setObjectName(QStringLiteral("PageTitle"));
    auto* sub = new QLabel(
        msg("İki paketi karşılaştırarak eklenen, silinen ve değiştirilen dosyaları bulun."), this);
    sub->setObjectName(QStringLiteral("PageSubtitle"));
    sub->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(sub);

    auto add = [&](const QString& ph, QLineEdit*& edit, auto slot) {
        auto* row = new QHBoxLayout();
        edit = new QLineEdit(this);
        edit->setPlaceholderText(ph);
        auto* btn = new QPushButton(msg("Seç..."), this);
        btn->setObjectName(QStringLiteral("SecondaryButton"));
        connect(btn, &QPushButton::clicked, this, slot);
        row->addWidget(edit, 1);
        row->addWidget(btn);
        root->addLayout(row);
    };
    add(QStringLiteral("Birinci paket"), aEdit_, &ComparePage::pickA);
    add(msg("İkinci paket"), bEdit_, &ComparePage::pickB);
    btn_ = new QPushButton(tr2("Karşılaştır", "Compare"), this);
    root->addWidget(btn_, 0, Qt::AlignLeft);
    list_ = new QListWidget(this);
    root->addWidget(list_, 1);
    status_ = new QLabel(this);
    root->addWidget(status_);
    connect(btn_, &QPushButton::clicked, this, &ComparePage::startCompare);

    thread_ = new QThread(nullptr);
    worker_ = new CompareWorker();
    worker_->moveToThread(thread_);
    connect(worker_, &CompareWorker::finishedOk, this, &ComparePage::onOk);
    connect(worker_, &CompareWorker::failed, this, &ComparePage::onFailed);
    thread_->start();
}

ComparePage::~ComparePage() {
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

void ComparePage::pickA() {
    const auto p = QFileDialog::getOpenFileName(this, QStringLiteral("Birinci paket"),
                                                QString(), QStringLiteral("Paket (*.eix *.fkgames);;Tüm Dosyalar (*.*)"));
    if (!p.isEmpty()) aEdit_->setText(p);
}
void ComparePage::pickB() {
    const auto p = QFileDialog::getOpenFileName(this, msg("İkinci paket"),
                                                QString(), QStringLiteral("Paket (*.eix *.fkgames);;Tüm Dosyalar (*.*)"));
    if (!p.isEmpty()) bEdit_->setText(p);
}
void ComparePage::startCompare() {
    if (aEdit_->text().isEmpty() || bEdit_->text().isEmpty()) {
        QMessageBox::warning(this, tr2("Karşılaştır", "Compare"),
                             QStringLiteral("İki EIX seçin."));
        return;
    }
    btn_->setEnabled(false);
    status_->setText(QStringLiteral("Karşılaştırılıyor..."));
    QMetaObject::invokeMethod(worker_, "compare", Qt::QueuedConnection,
                              Q_ARG(QString, aEdit_->text()), Q_ARG(QString, bEdit_->text()));
}
void ComparePage::onOk(const QStringList& rows) {
    btn_->setEnabled(true);
    list_->clear();
    list_->addItems(rows);
    status_->setText(tr2("Tamam", "OK"));
    fkgames::Logger::info("Paket karşılaştırma tamam");
}
void ComparePage::onFailed(const QString& message) {
    btn_->setEnabled(true);
    status_->setText(message);
    fkgames::Logger::error(message.toStdString());
    QMessageBox::warning(this, tr2("Karşılaştır", "Compare"), message);
}

void ComparePage::retranslate() {
    if (auto* title = findChild<QLabel*>(QStringLiteral("PageTitle")))
        title->setText(tr2("Karşılaştır", "Compare"));
    if (auto* sub = findChild<QLabel*>(QStringLiteral("PageSubtitle")))
        sub->setText(tr2("Aynı formattaki iki paketi karşılaştırın. Eklenen, silinen ve değişen dosyaları görün.",
                         "Compare two packs of the same format. See added, removed and changed files."));
    if (aEdit_) aEdit_->setPlaceholderText(tr2("Birinci paket", "First pack"));
    if (bEdit_) bEdit_->setPlaceholderText(tr2("İkinci paket", "Second pack"));
    if (btn_) btn_->setText(tr2("Karşılaştır", "Compare"));
}

} // namespace fkgames::ui
