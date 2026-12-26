#include "ui/I18n.h"
#include "ui/Messages.h"
#include "ui/pages/PackExplorerPage.h"
#include "ui/widgets/Confirm.h"

#include "format/eter/EixEpkReader.h"
#include "format/fkgames/FkGamesReader.h"
#include "format/fkgames/FkGamesWriter.h"
#include "format/eter/EixEpkWriter.h"
#include "ui/widgets/StatusBanner.h"
#include "util/Hash.h"
#include "util/NameEncoding.h"
#include "util/Logger.h"

#include <algorithm>
#include <utility>
#include <QCoreApplication>
#include <QFile>
#include <QDir>
#include <QFileDialog>
#include <filesystem>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMetaObject>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <fstream>
#include <iomanip>
#include <sstream>

namespace fkgames::ui {

namespace {
QString siblingEpk(const QString& eix) {
    QFileInfo info(eix);
    return info.dir().filePath(info.completeBaseName() + QStringLiteral(".epk"));
}

// Tek merkezi dönüşüm: geçerli UTF-8 ise UTF-8, değilse CP1254 tablosu.
// 0xDD → U+0130 (İ). QStringDecoder kullanılmaz (MinGW 6.12.1'de Windows-1254 yok).
// Geçici c_str() yok.
QString displayNameFromRaw(const QByteArray& raw) {
    if (raw.isEmpty()) return {};
    const std::string asStd(raw.constData(), static_cast<std::size_t>(raw.size()));
    const std::string utf8 = fkgames::decodePackNameToUtf8(asStd);
    return QString::fromUtf8(utf8.data(), static_cast<qsizetype>(utf8.size()));
}

std::string diagHex(const char* data, std::size_t n) {
    std::ostringstream oss;
    oss << std::hex << std::uppercase << std::setfill('0');
    for (std::size_t i = 0; i < n; ++i) {
        if (i) oss << ' ';
        oss << std::setw(2)
            << static_cast<unsigned>(static_cast<unsigned char>(data[i]));
    }
    return oss.str();
}

std::string diagCodePoints(const QString& s) {
    std::ostringstream oss;
    oss << std::hex << std::uppercase << std::setfill('0');
    for (int i = 0; i < s.size(); ++i) {
        if (i) oss << ' ';
        oss << "U+" << std::setw(4) << static_cast<unsigned>(s[i].unicode());
    }
    return oss.str();
}

bool diagInteresting(const std::string& raw) {
    for (unsigned char c : raw) {
        if (c >= 0x80) return true;
    }
    return false;
}

void diagWrite(const std::string&) {
    // Teşhis logları varsayılan kapalı.
}

} // namespace

ExplorerWorker::ExplorerWorker(QObject* parent) : QObject(parent) {}

void ExplorerWorker::openPack(const QString& eixPath) {
    try {
        if (eixPath.endsWith(".fkgames", Qt::CaseInsensitive)) {
            fkgames::FkGamesFormat fmt;
            auto list = fmt.listEntries(std::filesystem::path(eixPath.toStdWString()));
            if (!list) { emit failed(QString::fromStdString(list.error().message)); return; }
            std::vector<ExplorerFile> files;
            std::uint32_t id = 0;
            for (const auto& e : list.value()) {
                auto data = fmt.readEntry(std::filesystem::path(eixPath.toStdWString()), e.virtualPath);
                if (!data) { emit failed(QString::fromStdString(data.error().message)); return; }
                ExplorerFile f;
                f.id = id++;
                f.name = QString::fromUtf8(e.virtualPath.data(), static_cast<int>(e.virtualPath.size()));
                f.rawName = e.virtualPath;
                f.rawBytes = QByteArray(e.virtualPath.data(), static_cast<qsizetype>(e.virtualPath.size()));
                f.data = QByteArray(reinterpret_cast<const char*>(data.value().data()),
                                    static_cast<qsizetype>(data.value().size()));
                f.renamed = false;
                files.push_back(std::move(f));
            }
            emit opened(eixPath, QString(), files);
            return;
        }
        const auto epk = siblingEpk(eixPath);
        if (!QFileInfo::exists(epk)) {
            emit failed(QStringLiteral(
                "Aynı klasörde eşleşen EPK bulunamadı:\n%1\n"
                "Seçilen EIX ile aynı isimli EPK gereklidir.").arg(epk));
            return;
        }
        fkgames::EixEpkReader reader;
        auto openResult = reader.open(std::filesystem::path(eixPath.toStdWString()), std::filesystem::path(epk.toStdWString()));
        if (!openResult) {
            emit failed(QString::fromStdString(openResult.error().message));
            return;
        }
        std::vector<ExplorerFile> files;
        for (const auto& rec : reader.index().records) {
            auto data = reader.extractEntry(rec.id);
            if (!data) {
                emit failed(QString::fromStdString(data.error().message));
                return;
            }
            ExplorerFile f;
            f.id = rec.id;
            f.rawName = rec.name;
            f.rawBytes = QByteArray(rec.name.data(), static_cast<qsizetype>(rec.name.size()));
            f.name = displayNameFromRaw(f.rawBytes);
            f.renamed = false;
            if (diagInteresting(rec.name)) {
                const auto utf8 = fkgames::decodePackNameToUtf8(rec.name);
                const bool fffd = f.name.contains(QChar(0xFFFD));
                diagWrite("[NAME-DIAG] id=" + std::to_string(rec.id) +
                          " stage=1 raw-hex=" + diagHex(rec.name.data(), rec.name.size()));
                diagWrite("[NAME-DIAG] id=" + std::to_string(rec.id) +
                          " stage=2 decode-utf8-hex=" + diagHex(utf8.data(), utf8.size()) +
                          " decode-codepoints=" + diagCodePoints(
                              QString::fromUtf8(utf8.data(), static_cast<qsizetype>(utf8.size()))));
                diagWrite("[NAME-DIAG] id=" + std::to_string(rec.id) +
                          " stage=3 worker-qstring-codepoints=" + diagCodePoints(f.name) +
                          " hasFFFD=" + (fffd ? "YES" : "no"));
            }
            f.data = QByteArray(reinterpret_cast<const char*>(data.value().data()),
                                static_cast<int>(data.value().size()));
            files.push_back(std::move(f));
        }
        emit opened(eixPath, epk, files);
    } catch (const std::exception& ex) {
        emit failed(QString::fromUtf8(ex.what()));
    }
}

void ExplorerWorker::savePack(const QString& eixOut, const QString& sourceEix,
                              const std::vector<ExplorerFile>& files) {
    try {
        if (QFileInfo(eixOut).absoluteFilePath() ==
            QFileInfo(sourceEix).absoluteFilePath()) {
            emit failed(QStringLiteral("Kaynak paketin üzerine yazılmaz."));
            return;
        }
        if (eixOut.endsWith(".fkgames", Qt::CaseInsensitive)) {
            std::vector<fkgames::FkFile> out;
            for (const auto& f : files) {
                fkgames::FkFile item;
                item.name = f.name.toUtf8().toStdString();
                item.data.assign(f.data.begin(), f.data.end());
                out.push_back(std::move(item));
            }
            fkgames::FkGamesWriter writer;
            auto result = writer.writeFiles(out, std::filesystem::path(eixOut.toStdWString()));
            if (!result) { emit failed(QString::fromStdString(result.error().message)); return; }
            emit saved(QStringLiteral(".fkgames yazıldı: %1").arg(eixOut));
            return;
        }
        std::vector<fkgames::EterPackFile> out;
        for (const auto& f : files) {
            fkgames::EterPackFile item;
            item.id = f.id;
            // Kullanıcı adı değiştirmediyse orijinal ham baytları aynen yaz.
            if (!f.renamed && !f.rawBytes.isEmpty()) {
                item.name.assign(f.rawBytes.constData(),
                                 static_cast<std::size_t>(f.rawBytes.size()));
            } else if (!f.renamed && !f.rawName.empty()) {
                item.name = f.rawName;
            } else {
                const QByteArray utf8 = f.name.toUtf8();
                item.name.assign(utf8.constData(), static_cast<std::size_t>(utf8.size()));
            }
            item.data.assign(f.data.begin(), f.data.end());
            out.push_back(std::move(item));
        }
        auto epk = eixOut;
        if (epk.endsWith(".eix", Qt::CaseInsensitive)) epk.chop(4);
        epk += ".epk";
        fkgames::EixEpkWriter writer;
        auto result = writer.writeFiles(out, eixOut.toStdString(), epk.toStdString(), {});
        if (!result) {
            emit failed(QString::fromStdString(result.error().message));
            return;
        }
        emit saved(QStringLiteral("Yeni paket yazıldı: %1").arg(eixOut));
    } catch (const std::exception& ex) {
        emit failed(QString::fromUtf8(ex.what()));
    }
}

PackExplorerPage::PackExplorerPage(QWidget* parent) : QWidget(parent) {
    // Qt 6.12: kuyruklu sinyal için hem eleman hem liste, nitelikli ve niteliksiz ad.
    qRegisterMetaType<ExplorerFile>();
    qRegisterMetaType<ExplorerFile>("ExplorerFile");
    qRegisterMetaType<ExplorerFile>("fkgames::ui::ExplorerFile");
    qRegisterMetaType<ExplorerFileList>();
    qRegisterMetaType<ExplorerFileList>("ExplorerFileList");
    qRegisterMetaType<ExplorerFileList>("fkgames::ui::ExplorerFileList");
    qRegisterMetaType<ExplorerFileList>("std::vector<ExplorerFile>");
    qRegisterMetaType<ExplorerFileList>("std::vector<fkgames::ui::ExplorerFile>");
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    auto* title = new QLabel(msg("Dosya Yöneticisi"), this);
    title->setObjectName(QStringLiteral("PageTitle"));
    auto* sub = new QLabel(
        QStringLiteral("Paket içindeki dosyaları görüntüleyin, ekleyin, silin, değiştirin, yeniden adlandırın ve yeni paket olarak kaydedin."),
        this);
    sub->setObjectName(QStringLiteral("PageSubtitle"));
    sub->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(sub);

    auto* openRow = new QHBoxLayout();
    auto* openBtn = new QPushButton(tr2("Paket aç", "Open pack"), this);
    openBtn->setObjectName(QStringLiteral("OpenPackBtn"));
    connect(openBtn, &QPushButton::clicked, this, &PackExplorerPage::openPack);
    openRow->addWidget(openBtn);
    openRow->addStretch();
    root->addLayout(openRow);

    search_ = new QLineEdit(this);
    search_->setPlaceholderText(QStringLiteral("Dosya adı ara"));
    root->addWidget(search_);
    connect(search_, &QLineEdit::textChanged, this, &PackExplorerPage::filterTree);

    tree_ = new QTreeWidget(this);
    tree_->setHeaderLabels({tr2("Yol", "Path"), tr2("Boyut", "Size"),
                            QStringLiteral("Hash")});
    root->addWidget(tree_, 1);

    auto* actions = new QHBoxLayout();
    addBtn_ = new QPushButton(QStringLiteral("Ekle"), this);
    removeBtn_ = new QPushButton(QStringLiteral("Sil"), this);
    replaceBtn_ = new QPushButton(QStringLiteral("Değiştir"), this);
    renameBtn_ = new QPushButton(QStringLiteral("Yeniden adlandır"), this);
    saveBtn_ = new QPushButton(QStringLiteral("Yeni paket olarak kaydet"), this);
    for (auto* b : {addBtn_, removeBtn_, replaceBtn_, renameBtn_}) {
        b->setObjectName(QStringLiteral("SecondaryButton"));
    }
    actions->addWidget(addBtn_);
    actions->addWidget(removeBtn_);
    actions->addWidget(replaceBtn_);
    actions->addWidget(renameBtn_);
    actions->addWidget(saveBtn_);
    actions->addStretch();
    root->addLayout(actions);
    status_ = new QLabel(tr2("Paket seçilmedi.", "No pack selected."), this);
    root->addWidget(status_);

    connect(addBtn_, &QPushButton::clicked, this, &PackExplorerPage::addFile);
    connect(removeBtn_, &QPushButton::clicked, this, &PackExplorerPage::removeFile);
    connect(replaceBtn_, &QPushButton::clicked, this, &PackExplorerPage::replaceFile);
    connect(renameBtn_, &QPushButton::clicked, this, &PackExplorerPage::renameFile);
    connect(saveBtn_, &QPushButton::clicked, this, &PackExplorerPage::savePack);

    thread_ = new QThread(nullptr);
    worker_ = new ExplorerWorker();
    worker_->moveToThread(thread_);
    connect(worker_, &ExplorerWorker::opened, this, &PackExplorerPage::onOpened);
    connect(worker_, &ExplorerWorker::saved, this, &PackExplorerPage::onSaved);
    connect(worker_, &ExplorerWorker::failed, this, &PackExplorerPage::onFailed);
    thread_->start();
    setBusy(false);
}

PackExplorerPage::~PackExplorerPage() { shutdownWorker(); }

void PackExplorerPage::shutdownWorker() {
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

void PackExplorerPage::openPack() {
    const auto eix = QFileDialog::getOpenFileName(
        this, QStringLiteral("Paket seç"), QString(), QStringLiteral("Paket (*.eix *.fkgames);;Tüm Dosyalar (*.*)"));
    if (eix.isEmpty()) return;
    setBusy(true);
    status_->setText(QStringLiteral("Okunuyor..."));
    QMetaObject::invokeMethod(worker_, "openPack", Qt::QueuedConnection, Q_ARG(QString, eix));
}

void PackExplorerPage::onOpened(const QString& eix, const QString& epk,
                                const std::vector<ExplorerFile>& files) {
    sourceEix_ = eix;
    sourceEpk_ = epk;
    files_ = files;
    // Görüntü adı worker'da bir kez üretildi. UI tarafında tekrar çözülmez.
    for (const auto& f : files_) {
        if (f.name.contains(QChar(0xFFFD)) ||
            diagInteresting(std::string(f.rawBytes.constData(),
                                        static_cast<std::size_t>(f.rawBytes.size())))) {
            const bool fffd = f.name.contains(QChar(0xFFFD));
            diagWrite("[NAME-DIAG] id=" + std::to_string(f.id) +
                      " stage=4 onOpened-qstring-codepoints=" + diagCodePoints(f.name) +
                      " raw-hex=" + diagHex(f.rawBytes.constData(),
                                            static_cast<std::size_t>(f.rawBytes.size())) +
                      " hasFFFD=" + (fffd ? "YES" : "no"));
        }
    }
    setBusy(false);
    rebuildTree();
    status_->setText(QStringLiteral("%1 kayıt").arg(files_.size()));
    fkgames::Logger::info("Dosya yöneticisi açtı: " + eix.toStdString());
}

void PackExplorerPage::rebuildTree() {
    tree_->clear();
    const auto filter = search_->text().trimmed();
    for (const auto& f : files_) {
        if (!filter.isEmpty() && !f.name.contains(filter, Qt::CaseInsensitive)) continue;
        auto* item = new QTreeWidgetItem(tree_);
        if (f.name.contains(QChar(0xFFFD)) ||
            diagInteresting(std::string(f.rawBytes.constData(),
                                        static_cast<std::size_t>(f.rawBytes.size())))) {
            const bool fffd = f.name.contains(QChar(0xFFFD));
            diagWrite("[NAME-DIAG] id=" + std::to_string(f.id) +
                      " stage=5 setText-qstring-codepoints=" + diagCodePoints(f.name) +
                      " hasFFFD=" + (fffd ? "YES" : "no"));
        }
        item->setText(0, f.name);
        item->setText(1, QString::number(f.data.size()));
        const auto hash = fkgames::Hash::sha256Hex(
            reinterpret_cast<const std::uint8_t*>(f.data.constData()),
            static_cast<std::size_t>(f.data.size()));
        item->setText(2, QString::fromStdString(hash));
        item->setData(0, Qt::UserRole, f.id);
    }
}

void PackExplorerPage::filterTree(const QString&) { rebuildTree(); }

int PackExplorerPage::selectedRow() const {
    auto* item = tree_->currentItem();
    if (!item) return -1;
    const auto id = item->data(0, Qt::UserRole).toUInt();
    for (int i = 0; i < static_cast<int>(files_.size()); ++i) {
        if (files_[static_cast<std::size_t>(i)].id == id) return i;
    }
    return -1;
}

void PackExplorerPage::addFile() {
    if (sourceEix_.isEmpty()) {
        QMessageBox::information(this, msg("Dosya Yöneticisi"),
                                 QStringLiteral("Önce paket açın."));
        return;
    }
    const auto path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Dosya ekle"), QString(),
        QStringLiteral("Tüm dosyalar (*.*)"));
    if (path.isEmpty()) return;
    const QString name = QFileInfo(path).fileName();
    if (!confirmAction(this, QStringLiteral("Dosya ekle"),
                       QStringLiteral("Eklenecek: %1").arg(name))) {
        return;
    }
    QFile in(path);
    if (!in.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, msg("Dosya Yöneticisi"),
                             QStringLiteral("Dosya okunamadı: %1").arg(path));
        return;
    }
    ExplorerFile f;
    std::uint32_t maxId = 0;
    for (const auto& e : files_) maxId = std::max(maxId, e.id);
    f.id = files_.empty() ? 0 : maxId + 1;
    f.name = name;
    f.renamed = true;
    f.data = in.readAll();
    if (f.data.isEmpty()) {
        QMessageBox::warning(this, msg("Dosya Yöneticisi"),
            QStringLiteral("Boş dosya Type 2 MCOZ ile yazılamaz: %1\n"
                           "Dosya eklendi ama paket kaydı bu kaydı reddeder. "
                           "İçerik ekleyin veya dosyayı çıkarın.").arg(f.name));
    }
    files_.push_back(std::move(f));
    rebuildTree();
    setBusy(false);
}

void PackExplorerPage::removeFile() {
    const int row = selectedRow();
    if (row < 0) return;
    if (!confirmAction(this, QStringLiteral("Dosya sil"),
                       QStringLiteral("Silinecek: %1").arg(files_[static_cast<std::size_t>(row)].name))) return;
    files_.erase(files_.begin() + row);
    rebuildTree();
}

void PackExplorerPage::replaceFile() {
    const int row = selectedRow();
    if (row < 0) return;
    const auto path = QFileDialog::getOpenFileName(this, QStringLiteral("Yeni içerik"));
    if (path.isEmpty()) return;
    if (!confirmAction(this, QStringLiteral("İçerik değiştir"),
                       QStringLiteral("Değiştirilecek: %1\nKaynak: %2")
                           .arg(files_[static_cast<std::size_t>(row)].name, path))) return;
    QFile in(path);
    if (!in.open(QIODevice::ReadOnly)) return;
    files_[static_cast<std::size_t>(row)].data = in.readAll();
    rebuildTree();
}

void PackExplorerPage::renameFile() {
    const int row = selectedRow();
    if (row < 0) return;
    bool ok = false;
    const auto name = QInputDialog::getText(
        this, QStringLiteral("Yeniden adlandır"), QStringLiteral("Yeni ad"),
        QLineEdit::Normal, files_[static_cast<std::size_t>(row)].name, &ok);
    if (!ok || name.trimmed().isEmpty()) return;
    if (!confirmAction(this, QStringLiteral("Yeniden adlandır"),
                       QStringLiteral("%1 → %2").arg(files_[static_cast<std::size_t>(row)].name, name.trimmed()))) return;
    files_[static_cast<std::size_t>(row)].name = name.trimmed();
    files_[static_cast<std::size_t>(row)].renamed = true;
    rebuildTree();
}

void PackExplorerPage::savePack() {
    if (files_.empty()) {
        QMessageBox::warning(this, msg("Dosya Yöneticisi"),
                             QStringLiteral("Kaydedilecek dosya yok."));
        return;
    }
    const QFileInfo src(sourceEix_);
    const bool fk = sourceEix_.endsWith(".fkgames", Qt::CaseInsensitive);
    const auto suggested = src.dir().filePath(
        src.completeBaseName() + (fk ? QStringLiteral("_duzenlenmis.fkgames")
                                     : QStringLiteral("_duzenlenmis.eix")));
    auto out = QFileDialog::getSaveFileName(
        this, fk ? QStringLiteral("Yeni .fkgames") : QStringLiteral("Yeni EIX"), suggested,
        fk ? QStringLiteral("FKGames (*.fkgames)") : QStringLiteral("EIX (*.eix)"));
    if (out.isEmpty()) return;
    if (fk) {
        if (!out.endsWith(".fkgames", Qt::CaseInsensitive)) out += ".fkgames";
    } else if (!out.endsWith(".eix", Qt::CaseInsensitive)) out += ".eix";
    if (QFileInfo::exists(out)) {
        if (!confirmAction(this, msg("Üzerine yaz"),
                           QStringLiteral("Hedef dosya var:\n%1").arg(out))) return;
    }
    if (!confirmAction(this, QStringLiteral("Yeni paket"),
                       QStringLiteral("Yazılacak: %1").arg(out))) return;
    setBusy(true);
    QMetaObject::invokeMethod(worker_, "savePack", Qt::QueuedConnection,
                              Q_ARG(QString, out), Q_ARG(QString, sourceEix_),
                              Q_ARG(std::vector<ExplorerFile>, files_));
}

void PackExplorerPage::onSaved(const QString& summary) {
    setBusy(false);
    status_->setText(summary);
    fkgames::Logger::info(summary.toStdString());
}

void PackExplorerPage::onFailed(const QString& message) {
    setBusy(false);
    status_->setText(message);
    fkgames::Logger::error(message.toStdString());
    QMessageBox::warning(this, msg("Dosya Yöneticisi"), message);
}

void PackExplorerPage::setBusy(bool busy) {
    busy_ = busy;
    const bool packOpen = !sourceEix_.isEmpty();
    const bool has = !files_.empty();
    addBtn_->setEnabled(!busy && packOpen);
    removeBtn_->setEnabled(!busy && has);
    replaceBtn_->setEnabled(!busy && has);
    renameBtn_->setEnabled(!busy && has);
    saveBtn_->setEnabled(!busy && has);
    search_->setEnabled(!busy);
    tree_->setEnabled(!busy);
}

void PackExplorerPage::retranslate() {
    if (auto* title = findChild<QLabel*>(QStringLiteral("PageTitle")))
        title->setText(tr2("Dosya Yöneticisi", "File Manager"));
    if (auto* b = findChild<QPushButton*>(QStringLiteral("OpenPackBtn")))
        b->setText(tr2("Paket aç", "Open pack"));
    if (tree_) tree_->setHeaderLabels({tr2("Yol", "Path"), tr2("Boyut", "Size"), tr2("Hash", "Hash")});
    if (addBtn_) addBtn_->setText(tr2("Ekle", "Add"));
    if (removeBtn_) removeBtn_->setText(tr2("Sil", "Remove"));
    if (replaceBtn_) replaceBtn_->setText(tr2("Değiştir", "Replace"));
    if (renameBtn_) renameBtn_->setText(tr2("Yeniden adlandır", "Rename"));
    if (saveBtn_) saveBtn_->setText(tr2("Yeni paket olarak kaydet", "Save as new pack"));
    if (search_) search_->setPlaceholderText(tr2("Dosya ara", "Search files"));
    if (status_) status_->setText(tr2("Paket seçilmedi.", "No pack selected."));
    if (auto* sub = findChild<QLabel*>(QStringLiteral("PageSubtitle")))
        sub->setText(tr2("Paket içindeki dosyaları görüntüleyin, ekleyin, silin, değiştirin, yeniden adlandırın ve yeni paket olarak kaydedin.",
                         "View, add, remove, replace and rename files, then save a new pack."));
    if (search_) search_->setPlaceholderText(tr2("Dosya ara", "Search files"));
    if (status_) status_->setText(tr2("Paket seçilmedi.", "No pack selected."));
    if (addBtn_) addBtn_->setText(tr2("Ekle", "Add"));
    if (removeBtn_) removeBtn_->setText(tr2("Sil", "Remove"));
    if (replaceBtn_) replaceBtn_->setText(tr2("Değiştir", "Replace"));
    if (renameBtn_) renameBtn_->setText(tr2("Yeniden adlandır", "Rename"));
    if (saveBtn_) saveBtn_->setText(tr2("Yeni paket olarak kaydet", "Save as new pack"));
}

} // namespace fkgames::ui
