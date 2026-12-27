#include "ui/I18n.h"
#include "ui/Messages.h"
#include "ui/pages/UnpackPage.h"
#include "ui/widgets/Confirm.h"

#include "format/eter/EixEpkReader.h"
#include "format/fkgames/FkGamesReader.h"
#include "format/mdp/MdpMdxFormat.h"
#include "util/NameEncoding.h"
#include "ui/widgets/StatusBanner.h"
#include "util/Logger.h"

#include <QCoreApplication>
#include <QDir>
#include <sstream>
#include <iomanip>
#include <QFile>
#include <QFileDialog>
#include <QSettings>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QMetaObject>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

#include <exception>
#include <filesystem>

namespace fkgames::ui {

namespace {

QString siblingEpk(const QString& eixPath) {
    QFileInfo info(eixPath);
    return info.dir().filePath(info.completeBaseName() + QStringLiteral(".epk"));
}

} // namespace

UnpackWorker::UnpackWorker(QObject* parent) : QObject(parent) {}

void UnpackWorker::requestCancel() { cancel_.requestCancel(); }

void UnpackWorker::openPair(const QString& eixPath, const QString& epkPath) {
    cancel_.reset();
    emit progress(msg("Paket okunuyor"), 5);
    if (cancel_.isCancelled()) {
        emit workFailed(msg("İşlem iptal edildi."));
        return;
    }
    fkgames::EixEpkReader reader;
    auto openResult = reader.open(std::filesystem::path(eixPath.toStdWString()),
                              std::filesystem::path(epkPath.toStdWString()));
    if (!openResult) {
        emit workFailed(QString::fromStdString(openResult.error().message));
        return;
    }
    if (cancel_.isCancelled()) {
        emit workFailed(msg("İşlem iptal edildi."));
        return;
    }
    emit progress(msg("Kayıtlar listeleniyor"), 40);
    auto list = reader.listEntries(&cancel_);
    if (!list) {
        emit workFailed(QString::fromStdString(list.error().message));
        return;
    }
    QStringList rows;
    rows.reserve(static_cast<int>(reader.index().records.size()));
    for (const auto& rec : reader.index().records) {
        if (cancel_.isCancelled()) {
            emit workFailed(msg("İşlem iptal edildi."));
            return;
        }
        rows << QStringLiteral("%1\t%2\t%3\t%4")
                    .arg(rec.id)
                    .arg([&]() -> QString {
                        const auto utf8 = fkgames::decodePackNameToUtf8(rec.name);
                        const QString shown = QString::fromUtf8(utf8.data(), static_cast<qsizetype>(utf8.size()));
                        if (rec.name.find("settingsM") != std::string::npos ||
                            rec.name.find("uidragonsoul") != std::string::npos ||
                            rec.name.find("_DD") != std::string::npos ||
                            rec.name.find(static_cast<char>(0xDD)) != std::string::npos) {
                            std::ostringstream hx;
                            hx << std::hex << std::uppercase << std::setfill('0');
                            for (unsigned char c : rec.name) hx << std::setw(2) << static_cast<unsigned>(c) << ' ';
                            (void)0;
                        }
                        return shown;
                    }())
                    .arg(rec.encryptedSize)
                    .arg(rec.type);
    }
    const QString summary =
        msg("%1 kayıt listelendi. Type 2. Kaynaklar salt okunur.")
            .arg(rows.size());
    emit progress(tr2("Tamam", "OK"), 100);
    emit openCompleted(summary, rows);
}


void UnpackWorker::openMdp(const QString& path) {
    cancel_.reset();
    emit progress(msg("MDP/MDX okunuyor"), 10);
    fkgames::MdpMdxFormat fmt;
    auto list = fmt.listEntries(std::filesystem::path(path.toStdWString()));
    if (!list) {
        emit workFailed(QString::fromStdString(list.error().message));
        return;
    }
    QStringList rows;
    int i = 0;
    for (const auto& e : list.value()) {
        rows << QStringLiteral("%1\t%2\t%3\t%4")
                    .arg(i)
                    .arg(QString::fromStdString(e.virtualPath))
                    .arg(e.rawSize)
                    .arg(e.flags);
        ++i;
    }
    emit openCompleted(msg("%1 kayıt").arg(rows.size()), rows);
}

void UnpackWorker::openFk(const QString& path) {
    cancel_.reset();
    emit progress(msg("FKGames okunuyor"), 10);
    fkgames::FkGamesFormat fmt;
    auto list = fmt.listEntries(std::filesystem::path(path.toStdWString()));
    if (!list) {
        emit workFailed(QString::fromStdString(list.error().message));
        return;
    }
    QStringList rows;
    int i = 0;
    for (const auto& e : list.value()) {
        rows << QStringLiteral("%1\t%2\t%3\t2")
                    .arg(i)
                    .arg(QString::fromStdString(e.virtualPath))
                    .arg(e.rawSize);
        ++i;
    }
    emit openCompleted(msg("%1 kayıt").arg(rows.size()), rows);
}

void UnpackWorker::extractFk(const QString& path, const QString& outputDir) {
    cancel_.reset();
    fkgames::FkGamesFormat fmt;
    auto ok = fmt.extractAll(std::filesystem::path(path.toStdWString()),
                             std::filesystem::path(outputDir.toStdWString()));
    if (!ok) {
        emit workFailed(QString::fromStdString(ok.error().message));
        return;
    }
    emit extractCompleted(msg(".fkgames çıkarıldı: %1").arg(outputDir));
}


void UnpackWorker::extractFkIds(const QString& path, const QStringList& ids, const QString& outputDir) {
    cancel_.reset();
    std::vector<std::size_t> indices;
    indices.reserve(static_cast<std::size_t>(ids.size()));
    for (const auto& id : ids) {
        bool ok = false;
        const auto n = id.toULongLong(&ok);
        if (!ok) {
            emit workFailed(msg("Geçersiz kayıt seçimi."));
            return;
        }
        indices.push_back(static_cast<std::size_t>(n));
    }
    fkgames::FkGamesFormat fmt;
    auto ok = fmt.extractIndices(std::filesystem::path(path.toStdWString()),
                                 std::filesystem::path(outputDir.toStdWString()),
                                 indices);
    if (!ok) {
        emit workFailed(QString::fromStdString(ok.error().message));
        return;
    }
    emit extractCompleted(msg("%1 .fkgames dosyası çıkarıldı: %2").arg(ids.size()).arg(outputDir));
}

void UnpackWorker::extractOne(const QString& eixPath, const QString& epkPath,
                              quint32 id, const QString& outputDir) {
    cancel_.reset();
    emit progress(msg("Kayıt çıkarılıyor"), 10);
    fkgames::EixEpkReader reader;
    auto openResult = reader.open(std::filesystem::path(eixPath.toStdWString()),
                              std::filesystem::path(epkPath.toStdWString()));
    if (!openResult) {
        emit workFailed(QString::fromStdString(openResult.error().message));
        return;
    }
    if (cancel_.isCancelled()) {
        emit workFailed(msg("İşlem iptal edildi."));
        return;
    }
    auto data = reader.extractEntry(id, &cancel_);
    if (!data) {
        emit workFailed(QString::fromStdString(data.error().message));
        return;
    }
    const auto& records = reader.index().records;
    QString name = QStringLiteral("entry_%1.bin").arg(id);
    for (const auto& rec : records) {
        if (rec.id == id) {
            const auto utf8 = fkgames::decodePackNameToUtf8(rec.name);
            name = QString::fromUtf8(utf8.data(), static_cast<qsizetype>(utf8.size()));
            {
                std::ostringstream hx;
                hx << std::hex << std::uppercase << std::setfill('0');
                for (unsigned char c : rec.name) {
                    hx << std::setw(2) << static_cast<unsigned>(c) << ' ';
                }
                (void)hx;
            }
            break;
        }
    }
    if (name.contains(QStringLiteral("..")) || name.startsWith(QLatin1Char('/')) ||
        name.startsWith(QLatin1Char('\\'))) {
        emit workFailed(msg("Güvensiz dosya adı: %1").arg(name));
        return;
    }
    QDir().mkpath(outputDir);
    QFile out(QDir(outputDir).filePath(name));
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        emit workFailed(msg("Yazılamadı: %1").arg(out.fileName()));
        return;
    }
    if (!data.value().empty()) {
        out.write(reinterpret_cast<const char*>(data.value().data()),
                  static_cast<qint64>(data.value().size()));
    }
    out.close();
    emit progress(tr2("Tamam", "OK"), 100);
    emit extractCompleted(msg("%1 çıkarıldı (%2 bayt).")
                       .arg(name)
                       .arg(data.value().size()));
}

void UnpackWorker::extractIds(const QString& eixPath, const QString& epkPath,
                                 const QStringList& ids, const QString& outputDir) {
    cancel_.reset();
    fkgames::EixEpkReader reader;
    auto openResult = reader.open(std::filesystem::path(eixPath.toStdWString()),
                                  std::filesystem::path(epkPath.toStdWString()));
    if (!openResult) {
        emit workFailed(QString::fromStdString(openResult.error().message));
        return;
    }
    QDir().mkpath(outputDir);
    int done = 0;
    for (const auto& idText : ids) {
        if (cancel_.isCancelled()) {
            emit workFailed(msg("İşlem iptal edildi."));
            return;
        }
        const quint32 id = idText.toUInt();
        auto data = reader.extractEntry(id, &cancel_);
        if (!data) {
            emit workFailed(QString::fromStdString(data.error().message));
            return;
        }
        QString name = QStringLiteral("entry_%1.bin").arg(id);
        for (const auto& rec : reader.index().records) {
            if (rec.id == id) {
                const auto utf8 = fkgames::decodePackNameToUtf8(rec.name);
                name = QString::fromUtf8(utf8.data(), static_cast<qsizetype>(utf8.size()));
                break;
            }
        }
        if (name.contains(QStringLiteral("..")) || name.startsWith(QLatin1Char('/')) ||
            name.startsWith(QLatin1Char('\\'))) {
            emit workFailed(msg("Güvensiz dosya adı: %1").arg(name));
            return;
        }
        QFile out(QDir(outputDir).filePath(name));
        if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            emit workFailed(msg("Yazılamadı: %1").arg(out.fileName()));
            return;
        }
        out.write(reinterpret_cast<const char*>(data.value().data()),
                  static_cast<qint64>(data.value().size()));
        ++done;
        emit progress(msg("Seçilenler çıkarılıyor"),
                      ids.isEmpty() ? 100 : (done * 100) / ids.size());
    }
    emit extractCompleted(msg("%1 seçili dosya çıkarıldı: %2").arg(done).arg(outputDir));
}

void UnpackWorker::extractAll(const QString& eixPath, const QString& epkPath,
                              const QString& outputDir) {
    cancel_.reset();
    emit progress(msg("Tümü çıkarılıyor"), 1);
    try {
        fkgames::EixEpkReader reader;
        auto openResult = reader.open(std::filesystem::path(eixPath.toStdWString()),
                                  std::filesystem::path(epkPath.toStdWString()));
        if (!openResult) {
            emit workFailed(QString::fromStdString(openResult.error().message));
            return;
        }
        auto all = reader.extractAll(
            std::filesystem::path(outputDir.toStdWString()), &cancel_,
            [this](std::size_t done, std::size_t total) {
                const int pct = total == 0 ? 0 : static_cast<int>((done * 100) / total);
                emit progress(QStringLiteral("%1 / %2").arg(done).arg(total), pct);
            });
        if (!all) {
            emit workFailed(QString::fromStdString(all.error().message));
            return;
        }
        emit progress(tr2("Tamam", "OK"), 100);
        emit extractCompleted(msg("Tüm kayıtlar çıkarıldı: %1").arg(outputDir));
    } catch (const std::exception& ex) {
        emit workFailed(msg("Toplu çıkarma beklenmeyen hata: %1")
                            .arg(QString::fromUtf8(ex.what())));
    }
}

UnpackPage::UnpackPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);

    auto* title = new QLabel(tr2("Paket Aç", "Open pack"), this);
    title->setObjectName(QStringLiteral("PageTitle"));
    auto* sub = new QLabel(
        QStringLiteral("EIX/EPK paketlerini açın, içeriklerini görüntüleyin ve seçtiğiniz dosyaları veya tüm paketi dışarı çıkarın."), this);
    sub->setObjectName(QStringLiteral("PageSubtitle"));
    sub->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(sub);


    status_ = new QLabel(tr2("Paket seçilmedi.", "No pack selected."), this);
    status_->setObjectName(QStringLiteral("PageSubtitle"));
    root->addWidget(status_);

    pathLabel_ = new QLabel(QStringLiteral("EIX: —"), this);
    pathLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    root->addWidget(pathLabel_);

    progress_ = new QProgressBar(this);
    progress_->setRange(0, 100);
    progress_->setValue(0);
    root->addWidget(progress_);

    auto* buttons = new QHBoxLayout();
    openBtn_ = new QPushButton(tr2("Paket seç ve aç", "Select and open"), this);
    extractBtn_ = new QPushButton(QStringLiteral("Seçileni çıkar"), this);
    extractBtn_->setObjectName(QStringLiteral("SecondaryButton"));
    extractBtn_->setEnabled(false);
    extractAllBtn_ = new QPushButton(QStringLiteral("Tümünü çıkar"), this);
    extractAllBtn_->setObjectName(QStringLiteral("SecondaryButton"));
    extractAllBtn_->setEnabled(false);
    selectAllBtn_ = new QPushButton(tr2("Tümünü seç", "Select all"), this);
    selectAllBtn_->setObjectName(QStringLiteral("SecondaryButton"));
    clearBtn_ = new QPushButton(tr2("Seçimi temizle", "Clear selection"), this);
    clearBtn_->setObjectName(QStringLiteral("SecondaryButton"));
    countLabel_ = new QLabel(tr2("Seçili: 0", "Selected: 0"), this);
    cancelBtn_ = new QPushButton(tr2("İptal", "Cancel"), this);
    cancelBtn_->setObjectName(QStringLiteral("SecondaryButton"));
    cancelBtn_->setEnabled(false);
    buttons->addWidget(openBtn_);
    buttons->addWidget(extractBtn_);
    buttons->addWidget(extractAllBtn_);
    buttons->addWidget(selectAllBtn_);
    buttons->addWidget(clearBtn_);
    buttons->addWidget(countLabel_);
    buttons->addWidget(cancelBtn_);
    buttons->addStretch();
    root->addLayout(buttons);

    list_ = new QListWidget(this);
    root->addWidget(list_, 1);

    connect(openBtn_, &QPushButton::clicked, this, &UnpackPage::pickAndOpen);
    connect(extractBtn_, &QPushButton::clicked, this, &UnpackPage::extractSelected);
    connect(extractAllBtn_, &QPushButton::clicked, this, &UnpackPage::extractEverything);
    connect(selectAllBtn_, &QPushButton::clicked, this, &UnpackPage::selectAll);
    connect(clearBtn_, &QPushButton::clicked, this, &UnpackPage::clearSelection);
    connect(cancelBtn_, &QPushButton::clicked, this, &UnpackPage::cancelWork);
    connect(list_, &QListWidget::itemChanged, this, [this]() {
        int n = 0;
        for (int i = 0; i < list_->count(); ++i)
            if (list_->item(i)->checkState() == Qt::Checked) ++n;
        if (countLabel_) countLabel_->setText(tr2("Seçili: %1", "Selected: %1").arg(n));
    });

    workerThread_ = new QThread(nullptr);
    worker_ = new UnpackWorker();
    worker_->moveToThread(workerThread_);
    connect(worker_, &UnpackWorker::progress, this, &UnpackPage::onProgress,
            Qt::QueuedConnection);
    connect(worker_, &UnpackWorker::openCompleted, this, &UnpackPage::onOpened,
            Qt::QueuedConnection);
    connect(worker_, &UnpackWorker::extractCompleted, this, &UnpackPage::onExtracted,
            Qt::QueuedConnection);
    connect(worker_, &UnpackWorker::workFailed, this, &UnpackPage::onFailed,
            Qt::QueuedConnection);
    workerThread_->start();
}

UnpackPage::~UnpackPage() {
    shutdownWorker();
}

void UnpackPage::shutdownWorker() {
    closing_ = true;
    if (worker_) {
        disconnect(worker_, nullptr, this, nullptr);
        worker_->requestCancel();
    }
    if (!workerThread_) {
        delete worker_;
        worker_ = nullptr;
        return;
    }
    workerThread_->quit();
    if (!workerThread_->wait(8000)) {
        // Do not terminate. Do not delete a running thread.
        QObject::connect(workerThread_, &QThread::finished, qApp,
                         [thread = workerThread_, worker = worker_]() {
                             thread->wait();
                             delete worker;
                             delete thread;
                         },
                         Qt::QueuedConnection);
        workerThread_ = nullptr;
        worker_ = nullptr;
        return;
    }
    delete worker_;
    delete workerThread_;
    worker_ = nullptr;
    workerThread_ = nullptr;
}

void UnpackPage::setBusy(bool busy) {
    busy_ = busy;
    openBtn_->setEnabled(!busy);
    cancelBtn_->setEnabled(busy);
    const bool hasList = list_->count() > 0;
    extractBtn_->setEnabled(!busy && hasList);
    extractAllBtn_->setEnabled(!busy && hasList);
    if (selectAllBtn_) selectAllBtn_->setEnabled(!busy && hasList);
    if (clearBtn_) clearBtn_->setEnabled(!busy && hasList);
}

void UnpackPage::pickAndOpen() {
    const QString selected = QFileDialog::getOpenFileName(
        this, QStringLiteral("Paket seç"), QString(),
        QStringLiteral("Desteklenen (*.eix *.fkgames *.mdp *.mdx);;EIX (*.eix);;FKGames (*.fkgames);;MDP/MDX (*.mdp *.mdx);;Tüm Dosyalar (*.*)"));
    if (selected.isEmpty()) return;
    const bool isFk = selected.endsWith(".fkgames", Qt::CaseInsensitive);
    const bool isEix = selected.endsWith(".eix", Qt::CaseInsensitive);
    const bool isMdp = selected.endsWith(".mdp", Qt::CaseInsensitive) || selected.endsWith(".mdx", Qt::CaseInsensitive);
    if (!isFk && !isEix && !isMdp) {
        QMessageBox::warning(this, tr2("Paket Aç", "Open pack"),
            tr2("Bu dosya desteklenen bir paket değil.\nDesteklenenler: Type 2 EIX/EPK, .fkgames v1 ve Ruby Type 2 MDP/MDX.\nUzantı destek anlamına gelmez.",
                "This file is not a supported pack.\nSupported: Type 2 EIX/EPK, .fkgames v1 and Ruby Type 2 MDP/MDX.\nAn extension is not support."));
        return;
    }
    if (isMdp) {
        if (!confirmAction(this, tr2("Paket Aç", "Open pack"),
                           QStringLiteral("Açılacak MDP/MDX:\n%1").arg(selected))) return;
        eixPath_ = selected;
        epkPath_.clear();
        pathLabel_->setText(QStringLiteral("MDP/MDX: %1").arg(selected));
        list_->clear();
        setBusy(true);
        status_->setText(QStringLiteral("Okunuyor..."));
        QMetaObject::invokeMethod(worker_, "openMdp", Qt::QueuedConnection, Q_ARG(QString, selected));
        return;
    }

    if (isFk) {
        if (!confirmAction(this, tr2("Paket Aç", "Open pack"),
                           QStringLiteral("Açılacak .fkgames:\n%1").arg(selected))) return;
        eixPath_ = selected;
        epkPath_.clear();
        pathLabel_->setText(QStringLiteral("FKGames: %1").arg(selected));
        list_->clear();
        setBusy(true);
        status_->setText(QStringLiteral("Okunuyor..."));
        QMetaObject::invokeMethod(worker_, "openFk", Qt::QueuedConnection, Q_ARG(QString, selected));
        return;
    }
    const QString eix = selected;
    const QString epk = siblingEpk(eix);
    if (!QFileInfo::exists(epk)) {
        const auto msg = QStringLiteral(
            "Aynı klasörde eşleşen EPK bulunamadı:\n%1\n"
            "root.eix için aynı dizinde root.epk olmalıdır.").arg(epk);
        status_->setText(msg);
        QMessageBox::warning(this, tr2("Paket Aç", "Open pack"), msg);
        return;
    }
    if (!confirmAction(this, tr2("Paket Aç", "Open pack"),
                       QStringLiteral("Açılacak paket:\n%1\nEş EPK:\n%2").arg(eix, epk))) {
        return;
    }
    eixPath_ = eix;
    epkPath_ = epk;
    pathLabel_->setText(QStringLiteral("EIX: %1\nEPK: %2").arg(eix, epk));
    list_->clear();
    setBusy(true);
    progress_->setValue(0);
    status_->setText(QStringLiteral("Okunuyor..."));
    QMetaObject::invokeMethod(worker_, "openPair", Qt::QueuedConnection,
                              Q_ARG(QString, eixPath_), Q_ARG(QString, epkPath_));
}

void UnpackPage::extractSelected() {
    QStringList ids;
    for (int i = 0; i < list_->count(); ++i) {
        auto* item = list_->item(i);
        if (item->checkState() == Qt::Checked) ids << item->data(Qt::UserRole).toString();
    }
    if (ids.isEmpty()) {
        if (auto* item = list_->currentItem()) ids << item->data(Qt::UserRole).toString();
    }
    if (ids.isEmpty()) {
        status_->setText(QStringLiteral("Önce bir kayıt seçin."));
        return;
    }
    QSettings prefs(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    const QString start = prefs.value(QStringLiteral("extractDir")).toString();
    const QString dir = QFileDialog::getExistingDirectory(
        this, tr2("Çıkarma klasörü", "Extract folder"), start);
    if (dir.isEmpty()) return;
    if (!confirmAction(this, QStringLiteral("Çıkar"),
                       QStringLiteral("%1 dosya çıkarılacak.\nHedef: %2").arg(ids.size()).arg(dir))) {
        return;
    }
    setBusy(true);
    status_->setText(QStringLiteral("Seçilen kayıtlar çıkarılıyor..."));
    if (eixPath_.endsWith(".fkgames", Qt::CaseInsensitive)) {
        QMetaObject::invokeMethod(worker_, "extractFkIds", Qt::QueuedConnection,
                                  Q_ARG(QString, eixPath_), Q_ARG(QStringList, ids),
                                  Q_ARG(QString, dir));
        return;
    }
    QMetaObject::invokeMethod(worker_, "extractIds", Qt::QueuedConnection,
                              Q_ARG(QString, eixPath_), Q_ARG(QString, epkPath_),
                              Q_ARG(QStringList, ids), Q_ARG(QString, dir));
}

void UnpackPage::selectAll() {
    for (int i = 0; i < list_->count(); ++i) list_->item(i)->setCheckState(Qt::Checked);
    if (countLabel_) countLabel_->setText(tr2("Seçili: %1", "Selected: %1").arg(list_->count()));
}

void UnpackPage::clearSelection() {
    for (int i = 0; i < list_->count(); ++i) list_->item(i)->setCheckState(Qt::Unchecked);
    if (countLabel_) countLabel_->setText(tr2("Seçili: 0", "Selected: 0"));
}

void UnpackPage::extractEverything() {
    QSettings prefs(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    const QString start = prefs.value(QStringLiteral("extractDir")).toString();
    const QString dir = QFileDialog::getExistingDirectory(
        this, tr2("Çıkarma klasörü", "Extract folder"), start);
    if (dir.isEmpty()) return;
    if (!confirmAction(this, QStringLiteral("Tümünü çıkar"),
                       QStringLiteral("Paketteki tüm dosyalar çıkarılacak.\nHedef: %1").arg(dir))) {
        return;
    }
    setBusy(true);
    status_->setText(QStringLiteral("Tüm kayıtlar çıkarılıyor..."));
    if (eixPath_.endsWith(".fkgames", Qt::CaseInsensitive)) {
        QMetaObject::invokeMethod(worker_, "extractFk", Qt::QueuedConnection,
                                  Q_ARG(QString, eixPath_), Q_ARG(QString, dir));
        return;
    }
    QMetaObject::invokeMethod(worker_, "extractAll", Qt::QueuedConnection,
                              Q_ARG(QString, eixPath_), Q_ARG(QString, epkPath_),
                              Q_ARG(QString, dir));
}

void UnpackPage::cancelWork() {
    if (worker_) worker_->requestCancel();
    status_->setText(msg("İptal isteniyor..."));
}

void UnpackPage::onProgress(const QString& stage, int percent) {
    if (closing_) return;
    progress_->setValue(percent);
    status_->setText(stage);
}

void UnpackPage::onOpened(const QString& summary, const QStringList& rows) {
    if (closing_) return;
    list_->clear();
    for (const QString& row : rows) {
        const auto parts = row.split(QLatin1Char('\t'));
        if (parts.size() < 4) continue;
        auto* item = new QListWidgetItem(
            QStringLiteral("%1  |  %2  |  type %3  |  %4 bayt")
                .arg(parts[0], parts[1], parts[3], parts[2]),
            list_);
        item->setData(Qt::UserRole, parts[0]);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
    }
    if (countLabel_) countLabel_->setText(tr2("Seçili: 0", "Selected: 0"));
    setBusy(false);
    status_->setText(summary);
    Logger::info("Paket Aç: " + summary.toStdString());
}

void UnpackPage::onExtracted(const QString& summary) {
    if (closing_) return;
    setBusy(false);
    status_->setText(summary);
    QMessageBox::information(this, tr2("Paket Aç", "Open pack"), summary);
}

void UnpackPage::onFailed(const QString& message) {
    if (closing_) return;
    setBusy(false);
    status_->setText(message);
    QMessageBox::warning(this, tr2("Paket Aç", "Open pack"), message);
}

void UnpackPage::retranslate() {
    if (auto* title = findChild<QLabel*>(QStringLiteral("PageTitle")))
        title->setText(tr2("Paket Aç", "Unpack"));
    if (auto* sub = findChild<QLabel*>(QStringLiteral("PageSubtitle")))
        sub->setText(tr2("EIX/EPK veya .fkgames paketlerini açın, içeriklerini görüntüleyin ve seçtiğiniz dosyaları veya tüm paketi dışarı çıkarın.",
                         "Open EIX/EPK or .fkgames, list files and extract selected or all."));
    if (status_) status_->setText(tr2("Paket seçilmedi.", "No pack selected."));
    if (openBtn_) openBtn_->setText(tr2("Paket seç ve aç", "Select and open"));
    if (selectAllBtn_) selectAllBtn_->setText(tr2("Tümünü seç", "Select all"));
    if (clearBtn_) clearBtn_->setText(tr2("Seçimi temizle", "Clear selection"));
    if (extractBtn_) extractBtn_->setText(tr2("Seçileni çıkar", "Extract selected"));
    if (extractAllBtn_) extractAllBtn_->setText(tr2("Tümünü çıkar", "Extract all"));
    if (countLabel_) countLabel_->setText(tr2("Seçili: %1", "Selected: %1").arg(list_ ? list_->count() : 0));
    if (cancelBtn_) cancelBtn_->setText(tr2("İptal", "Cancel"));
}

} // namespace fkgames::ui
