#include "ui/I18n.h"
#include "ui/Messages.h"
#include "format/probe/UnknownPackProbe.h"
#include <QFile>
#include "format/probe/UnknownPackProbe.h"
#include <QFile>
#include "ui/pages/AnalysisPage.h"

#include "analysis/AnalysisHistory.h"
#include "analysis/PackAnalysis.h"
#include "format/PackFormatRegistry.h"
#include "profile/ProjectProfile.h"
#include "ui/widgets/StatusBanner.h"
#include "util/Logger.h"

#include <QCoreApplication>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMetaObject>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>
#include <vector>

namespace fkgames::ui {

namespace {

// Process-lifetime holder for a QThread that is still running when its page
// is destroyed. Ownership is transferred here exactly once. Cleanup is
// idempotent: the entry is removed from the list before delete, so a second
// caller (finished slot, missed-signal schedule, or aboutToQuit) is a no-op.
// This avoids:
//   - QThread: Destroyed while thread is still running
//   - terminate()
//   - double-delete / use-after-free
//   - orphan stuck forever if finished was emitted before connect
struct OrphanedAnalysis {
    QThread* thread{nullptr};
    AnalysisWorker* worker{nullptr};
};

std::vector<OrphanedAnalysis>& orphans() {
    static std::vector<OrphanedAnalysis> list;
    return list;
}

void cleanupOrphan(QThread* thread, AnalysisWorker* /*worker*/);
void installOrphanShutdownHook();

// Called only from the main thread (QueuedConnection to qApp, or aboutToQuit).
// Safe to call more than once for the same thread: the second call finds the
// entry already removed and returns.
void cleanupOrphan(QThread* thread, AnalysisWorker* /*worker*/) {
    if (!thread) return;
    auto& list = orphans();
    auto it = std::find_if(list.begin(), list.end(),
                           [thread](const OrphanedAnalysis& o) {
                               return o.thread == thread;
                           });
    if (it == list.end()) return; // already cleaned — no double-delete
    AnalysisWorker* worker = it->worker;
    list.erase(it); // remove before delete so concurrent cleanup is a no-op

    // finished may have been emitted, but thread-local cleanup may still run.
    // wait() blocks until the OS thread has actually exited. After finished
    // this returns immediately in practice and does not block the UI for long.
    // If still running, wait() blocks until it stops (aboutToQuit path only
    // calls us when !isRunning(), so this is a short wait).
    thread->wait();
    delete worker;
    delete thread;
}

void adoptOrphan(QThread* thread, AnalysisWorker* worker) {
    if (!thread || !worker) return;
    installOrphanShutdownHook();
    // Take ownership first so cleanupOrphan can find the entry.
    orphans().push_back({thread, worker});

    // Connect to finished. If the signal was already emitted before this
    // connect, the slot will never run. We detect that below.
    QObject::connect(thread, &QThread::finished, qApp,
                     [thread]() { cleanupOrphan(thread, nullptr); },
                     Qt::QueuedConnection);

    // Race window: wait(8000) returned false, then the thread finished before
    // this connect. The finished signal is already gone. Schedule cleanup
    // ourselves via a queued call so it runs on the main thread after we return.
    // cleanupOrphan is idempotent, so if the finished slot also fires later
    // (or aboutToQuit runs), only the first call deletes.
    if (!thread->isRunning()) {
        QMetaObject::invokeMethod(
            qApp, [thread]() { cleanupOrphan(thread, nullptr); },
            Qt::QueuedConnection);
    }
}

// On application quit: queued lambdas may never run if the event loop stops.
// Clean any orphan that has already finished. Still-running threads are left
// alive (process exit reclaims them). No terminate(). cleanupOrphan is
// idempotent, so this does not double-delete against a pending finished slot.
void installOrphanShutdownHook() {
    static bool installed = false;
    if (installed) return;
    installed = true;
    QObject::connect(qApp, &QCoreApplication::aboutToQuit, qApp, []() {
        auto snapshot = orphans();
        for (const auto& o : snapshot) {
            if (o.thread && !o.thread->isRunning()) {
                cleanupOrphan(o.thread, o.worker);
            }
        }
    });
}

} // namespace

namespace {

QString confTr(ObservationConfidence c) {
    switch (c) {
    case ObservationConfidence::Measured: return QStringLiteral("olculmus");
    case ObservationConfidence::Heuristic: return QStringLiteral("sezgisesel / dogrulanmamis");
    default: return QStringLiteral("bilinmiyor");
    }
}

QString formatFileInfo(const FileAnalysis& f) {
    QString s;
    s += QStringLiteral("Yol: %1\n").arg(QString::fromStdString(f.path.string()));
    s += QStringLiteral("Var: %1 | Okunabilir: %2\n")
             .arg(f.exists ? QStringLiteral("evet") : QStringLiteral("hayir"),
                  f.readable ? QStringLiteral("evet") : QStringLiteral("hayir"));
    s += QStringLiteral("Boyut: %1 bayt\n").arg(f.sizeBytes);
    s += QStringLiteral("SHA-256: %1\n").arg(QString::fromStdString(f.sha256Hex));
    s += QStringLiteral("Baslik (hex): %1\n").arg(QString::fromStdString(f.headerHex));
    s += QStringLiteral("Baslik (ASCII): %1\n")
             .arg(QString::fromStdString(f.headerAsciiPreview));
    s += QStringLiteral("\nImzalar:\n");
    if (f.signatures.empty()) s += QStringLiteral("  (eslesme yok)\n");
    for (const auto& sig : f.signatures) {
        s += QStringLiteral("  * %1 @ offset %2 [%3]\n    %4\n")
                 .arg(QString::fromStdString(sig.name))
                 .arg(sig.offset)
                 .arg(confTr(sig.confidence))
                 .arg(QString::fromStdString(sig.note));
    }
    s += QStringLiteral("\nYapisal ipuclari:\n");
    for (const auto& h : f.structuralHints) {
        s += QStringLiteral("  * [%1] %2\n")
                 .arg(confTr(h.confidence), QString::fromStdString(h.description));
    }
    s += QStringLiteral("\nFormat adaptor probe:\n");
    for (const auto& o : f.observations) {
        if (o.label.rfind("adapter_probe:", 0) == 0) {
            s += QStringLiteral("  * %1 = %2\n    %3\n")
                     .arg(QString::fromStdString(o.label),
                          QString::fromStdString(o.value),
                          QString::fromStdString(o.note));
        }
    }
    s += QStringLiteral("\nUyarilar:\n");
    for (const auto& w : f.warnings)
        s += QStringLiteral("  ! %1\n").arg(QString::fromStdString(w));
    return s;
}

} // namespace

AnalysisWorker::AnalysisWorker(QObject* parent) : QObject(parent) {}

void AnalysisWorker::requestCancel() { cancel_.requestCancel(); }

void AnalysisWorker::resetCancel() { cancel_.reset(); }

void AnalysisWorker::run(const QString& eix, const QString& epk, const QString& single) {
    // Do NOT reset the CancelToken here. reset() is done on the UI thread
    // in runAnalysis() before this slot is invoked. Resetting here races
    // with a concurrent requestCancel() and can clear a just-issued cancel.
    PackAnalyzer analyzer;
    QString out;
    QString warnings;
    QString hexPath;

    auto progressCb = [this](const std::string& stage, int pct) {
        emit progress(QString::fromStdString(stage), pct);
    };

    try {
        if (!single.isEmpty()) {
            auto r = analyzer.analyzeFile(single.toStdString(),
                                          PackAnalyzer::kDefaultHeaderBytes, &cancel_,
                                          progressCb);
            if (!r) {
                emit finishedError(QString::fromStdString(r.error().message));
                return;
            }
            out += formatFileInfo(r.value());
            for (const auto& w : r.value().warnings)
                warnings += QString::fromStdString(w) + QLatin1Char('\n');
            QFile pf(single);
            if (pf.open(QIODevice::ReadOnly)) {
                const auto bytes = pf.read(64 * 1024);
                const auto pr = fkgames::probe::probeUnknown(
                    reinterpret_cast<const std::uint8_t*>(bytes.constData()),
                    static_cast<std::size_t>(pf.size()));
                out += QStringLiteral("\n=== Format tespiti ===\n");
                out += QStringLiteral("Format: %1\nDurum: %2\n%3\n")
                           .arg(QString::fromStdString(pr.format),
                                QString::fromStdString(pr.status),
                                QString::fromStdString(pr.reason));
            }
            hexPath = single;
        }
        if (!eix.isEmpty() && !epk.isEmpty()) {
            auto r = analyzer.analyzePair(eix.toStdString(), epk.toStdString(), &cancel_,
                                          progressCb);
            if (!r) {
                emit finishedError(QString::fromStdString(r.error().message));
                return;
            }
            const auto& p = r.value();
            out += QStringLiteral("\n=== Cift analizi ===\n");
            out += QStringLiteral("Isimlendirme ipucu: %1\n%2\n\n")
                       .arg(p.namesSuggestPair ? QStringLiteral("stem eslesiyor")
                                               : QStringLiteral("stem farkli"),
                            QString::fromStdString(p.pairNote));
            out += QStringLiteral("--- Birinci ---\n") + formatFileInfo(p.eix);
            out += QStringLiteral("\n--- Ikinci ---\n") + formatFileInfo(p.epk);
            for (const auto& w : p.warnings)
                warnings += QString::fromStdString(w) + QLatin1Char('\n');
            if (hexPath.isEmpty()) hexPath = eix;
        } else if (!eix.isEmpty() && single.isEmpty()) {
            auto r = analyzer.analyzeFile(eix.toStdString(), PackAnalyzer::kDefaultHeaderBytes,
                                          &cancel_, progressCb);
            if (!r) {
                emit finishedError(QString::fromStdString(r.error().message));
                return;
            }
            out += formatFileInfo(r.value());
            hexPath = eix;
        } else if (!epk.isEmpty() && single.isEmpty()) {
            auto r = analyzer.analyzeFile(epk.toStdString(), PackAnalyzer::kDefaultHeaderBytes,
                                          &cancel_, progressCb);
            if (!r) {
                emit finishedError(QString::fromStdString(r.error().message));
                return;
            }
            out += formatFileInfo(r.value());
            hexPath = epk;
        }

        if (cancel_.isCancelled()) {
            emit finishedError(msg("Analiz iptal edildi."));
            return;
        }

        AnalysisHistoryEntry he;
        const auto* prof = ProfileManager::instance().active();
        he.profileId = prof ? prof->id : std::string("no-profile");
        he.timestampUtc = "now";
        he.summary = "Pack analysis stage2.1";
        AnalysisHistory::instance().add(he);
        AnalysisHistory::instance().saveToDisk();

        emit finishedOk(out, warnings, hexPath);
    } catch (const std::exception& ex) {
        emit finishedError(msg("Hata: %1").arg(ex.what()));
    }
}

AnalysisPage::AnalysisPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    auto* title = new QLabel(msg("Paket Analizi"), this);
    title->setObjectName(QStringLiteral("PageTitle"));
    auto* sub = new QLabel(
        msg("Paket yapısını, teknik özelliklerini, dosya kayıtlarını ve desteklenen format bilgilerini inceleyin."),
        this);
    sub->setObjectName(QStringLiteral("PageSubtitle"));
    sub->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(sub);

    auto addPick = [&](const QString& ph, QLineEdit*& edit, void (AnalysisPage::*slot)()) {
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
    addPick(msg("EIX dosyası"), eixEdit_, &AnalysisPage::pickEix);
    epkEdit_ = new QLineEdit(this);
    epkEdit_->setReadOnly(true);
    epkEdit_->setPlaceholderText(msg("Eş EPK otomatik bulunur"));
    root->addWidget(epkEdit_);
    addPick(msg("Tek dosya (isteğe bağlı)"), singleEdit_, &AnalysisPage::pickSingle);

    auto* actions = new QHBoxLayout();
    runBtn_ = new QPushButton(msg("Analiz et"), this);
    cancelBtn_ = new QPushButton(tr2("İptal", "Cancel"), this);
    cancelBtn_->setObjectName(QStringLiteral("SecondaryButton"));
    cancelBtn_->setEnabled(false);
    auto* expT = new QPushButton(QStringLiteral("TXT rapor"), this);
    expT->setObjectName(QStringLiteral("SecondaryButton"));
    auto* expJ = new QPushButton(QStringLiteral("JSON rapor"), this);
    expJ->setObjectName(QStringLiteral("SecondaryButton"));
    actions->addWidget(runBtn_);
    actions->addWidget(cancelBtn_);
    actions->addWidget(expT);
    actions->addWidget(expJ);
    actions->addStretch();
    root->addLayout(actions);
    connect(runBtn_, &QPushButton::clicked, this, &AnalysisPage::runAnalysis);
    connect(cancelBtn_, &QPushButton::clicked, this, &AnalysisPage::cancelAnalysis);
    connect(expT, &QPushButton::clicked, this, &AnalysisPage::exportTxt);
    connect(expJ, &QPushButton::clicked, this, &AnalysisPage::exportJson);

    progress_ = new QProgressBar(this);
    progress_->setRange(0, 100);
    progress_->setValue(0);
    progress_->setVisible(false);
    root->addWidget(progress_);
    statusLabel_ = new QLabel(tr2("Hazır.", "Ready."), this);
    statusLabel_->setObjectName(QStringLiteral("AnalysisStatus"));
    root->addWidget(statusLabel_);

    infoView_ = new QPlainTextEdit(this);
    infoView_->setReadOnly(true);
    root->addWidget(infoView_, 2);

    warnView_ = new QPlainTextEdit(this);
    warnView_->setReadOnly(true);
    warnView_->setMaximumHeight(72);
    root->addWidget(warnView_);

    auto* hexRow = new QHBoxLayout();
    offsetEdit_ = new QLineEdit(this);
    offsetEdit_->setText(QStringLiteral("0"));
    auto* go = new QPushButton(QStringLiteral("Hex konumu"), this);
    go->setObjectName(QStringLiteral("SecondaryButton"));
    connect(go, &QPushButton::clicked, this, &AnalysisPage::goOffset);
    auto* hexLabel = new QLabel(tr2("Hex görüntüleyici (salt okunur)", "Hex viewer (read-only)"), this);
    hexLabel->setObjectName(QStringLiteral("HexLabel"));
    hexRow->addWidget(hexLabel);
    hexRow->addWidget(offsetEdit_);
    hexRow->addWidget(go);
    root->addLayout(hexRow);

    hexView_ = new QPlainTextEdit(this);
    hexView_->setReadOnly(true);
    QFont mono;
    mono.setFamily(QStringLiteral("Consolas"));
    mono.setStyleHint(QFont::Monospace);
    mono.setPointSize(10);
    hexView_->setFont(mono);
    root->addWidget(hexView_, 2);

    // Worker thread lifecycle — no terminate() anywhere.
    // QThread is NOT parented to this page. Parenting would cause
    // "QThread: Destroyed while thread is still running" if the page is
    // destroyed while the thread is still active.
    workerThread_ = new QThread(nullptr);
    worker_ = new AnalysisWorker(); // no parent; deleted after thread stops
    worker_->moveToThread(workerThread_);
    connect(worker_, &AnalysisWorker::progress, this, &AnalysisPage::onProgress,
            Qt::QueuedConnection);
    connect(worker_, &AnalysisWorker::finishedOk, this, &AnalysisPage::onFinishedOk,
            Qt::QueuedConnection);
    connect(worker_, &AnalysisWorker::finishedError, this, &AnalysisPage::onFinishedError,
            Qt::QueuedConnection);
    workerThread_->start();
}

AnalysisPage::~AnalysisPage() {
    closing_ = true;

    // Drop UI callbacks before teardown so no slot runs against a dying page.
    if (worker_) {
        disconnect(worker_, nullptr, this, nullptr);
        worker_->requestCancel(); // atomic; safe from the UI thread
    }

    if (!workerThread_) {
        delete worker_;
        worker_ = nullptr;
        return;
    }

    if (workerThread_->isRunning()) {
        workerThread_->quit();
        // Cooperative cancel is checked every 8 KiB. Normal files finish in <1 s.
        // A single blocking read() on a slow device is not interruptible.
        constexpr unsigned long kCloseWaitMs = 8000;
        if (!workerThread_->wait(kCloseWaitMs)) {
            // Timeout: the thread is still running (or just finished).
            // Transfer ownership to the orphan holder. adoptOrphan connects
            // to finished AND checks isRunning() so a missed signal is still
            // cleaned up. cleanupOrphan is idempotent (list remove before delete).
            // Do NOT delete a running QThread. Do NOT call terminate().
            adoptOrphan(workerThread_, worker_);
            worker_ = nullptr;
            workerThread_ = nullptr;
            return;
        }
    }

    // Thread has stopped. Safe to delete both from the main thread.
    delete worker_;
    delete workerThread_;
    worker_ = nullptr;
    workerThread_ = nullptr;
}

void AnalysisPage::pickEix() {
    const auto p = QFileDialog::getOpenFileName(
        this, msg("EIX seç"), QString(), QStringLiteral("EIX (*.eix)"));
    if (p.isEmpty()) return;
    eixEdit_->setText(p);
    const QFileInfo info(p);
    const auto epk = info.dir().filePath(info.completeBaseName() + QStringLiteral(".epk"));
    epkEdit_->setText(epk);
    if (!QFileInfo::exists(epk)) {
        QMessageBox::warning(this, msg("Analiz"),
            QStringLiteral("Aynı klasörde eşleşen EPK bulunamadı:\n%1").arg(epk));
    }
}
void AnalysisPage::pickEpk() {
    const auto p = QFileDialog::getOpenFileName(this, msg("EPK seç"));
    if (!p.isEmpty()) epkEdit_->setText(p);
}
void AnalysisPage::pickSingle() {
    const auto p = QFileDialog::getOpenFileName(this, tr2("Dosya seç", "Select file"));
    if (!p.isEmpty()) singleEdit_->setText(p);
}

void AnalysisPage::setBusy(bool busy) {
    busy_ = busy;
    progress_->setVisible(busy);
    runBtn_->setEnabled(!busy);
    cancelBtn_->setEnabled(busy);
    eixEdit_->setEnabled(!busy);
    epkEdit_->setEnabled(!busy);
    singleEdit_->setEnabled(!busy);
}

void AnalysisPage::runAnalysis() {
    if (busy_) return;
    const QString eix = eixEdit_->text().trimmed();
    const QString epk = epkEdit_->text().trimmed();
    const QString single = singleEdit_->text().trimmed();
    if (eix.isEmpty() && epk.isEmpty() && single.isEmpty()) {
        QMessageBox::warning(this, msg("Analiz"),
                             msg("En az bir dosya seçin."));
        return;
    }
    // Reset the cancel token on the UI thread before the worker starts.
    // This avoids a race where a concurrent requestCancel() is cleared by a
    // reset() inside the worker slot.
    if (worker_) {
        worker_->resetCancel();
    }
    setBusy(true);
    progress_->setValue(0);
    statusLabel_->setText(msg("Analiz başlıyor (arka plan)..."));
    // Queued invoke into worker thread — no UI touch from worker
    QMetaObject::invokeMethod(worker_, "run", Qt::QueuedConnection,
                              Q_ARG(QString, eix), Q_ARG(QString, epk),
                              Q_ARG(QString, single));
}

void AnalysisPage::cancelAnalysis() {
    if (worker_) worker_->requestCancel();
    statusLabel_->setText(msg("İptal isteniyor..."));
}

void AnalysisPage::onProgress(const QString& stage, int percent) {
    if (closing_) return;
    progress_->setValue(std::max(0, std::min(100, percent)));
    statusLabel_->setText(msg("Analiz: %1 (%2%)").arg(stage).arg(percent));
}

void AnalysisPage::onFinishedOk(const QString& info, const QString& warnings,
                                const QString& hexPath) {
    if (closing_) return;
    infoView_->setPlainText(info);
    warnView_->setPlainText(warnings.isEmpty() ? QStringLiteral("(Uyari yok)")
                                               : warnings);
    lastHexPath_ = hexPath;
    setBusy(false);
    statusLabel_->setText(msg("Analiz tamamlandı (salt okunur)."));
    refreshHex();
    Logger::info("Pack Analysis UI: tamamlandi (worker)");
}

void AnalysisPage::onFinishedError(const QString& message) {
    if (closing_) return;
    setBusy(false);
    statusLabel_->setText(msg("Hata / iptal."));
    QMessageBox::warning(this, msg("Analiz"), message);
}

void AnalysisPage::goOffset() { refreshHex(); }

void AnalysisPage::refreshHex() {
    if (lastHexPath_.isEmpty()) {
        if (!singleEdit_->text().isEmpty()) lastHexPath_ = singleEdit_->text();
        else if (!eixEdit_->text().isEmpty()) lastHexPath_ = eixEdit_->text();
        else if (!epkEdit_->text().isEmpty()) lastHexPath_ = epkEdit_->text();
    }
    if (lastHexPath_.isEmpty()) {
        hexView_->setPlainText(msg("(Dosya seçilmedi)"));
        return;
    }
    bool ok = false;
    QString t = offsetEdit_->text().trimmed();
    quint64 off = 0;
    if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive))
        off = t.mid(2).toULongLong(&ok, 16);
    else
        off = t.toULongLong(&ok, 10);
    if (!ok) off = 0;

    PackAnalyzer analyzer;
    HexDumpOptions opt;
    opt.offset = off;
    opt.length = 512;
    auto r = analyzer.hexDump(lastHexPath_.toStdString(), opt);
    if (!r) {
        hexView_->setPlainText(QString::fromStdString(r.error().message));
        return;
    }
    hexView_->setPlainText(QString::fromStdString(r.value()));
}

void AnalysisPage::exportTxt() {
    const auto path = QFileDialog::getSaveFileName(
        this, QStringLiteral("TXT rapor"), QStringLiteral("analysis.txt"));
    if (path.isEmpty()) return;
    PackAnalyzer analyzer;
    const QString single = singleEdit_->text().trimmed();
    const QString eix = eixEdit_->text().trimmed();
    const QString epk = epkEdit_->text().trimmed();
    if (!eix.isEmpty() && !epk.isEmpty()) {
        auto p = analyzer.analyzePair(eix.toStdString(), epk.toStdString());
        if (!p) {
            QMessageBox::warning(this, QStringLiteral("Rapor"),
                                 QString::fromStdString(p.error().message));
            return;
        }
        auto r = analyzer.exportReportTxt(p.value(), path.toStdString());
        if (!r)
            QMessageBox::warning(this, QStringLiteral("Rapor"),
                                 QString::fromStdString(r.error().message));
        else
            QMessageBox::information(this, QStringLiteral("Rapor"),
                                     QStringLiteral("TXT kaydedildi."));
        return;
    }
    const std::string src = !single.isEmpty() ? single.toStdString()
                           : !eix.isEmpty()   ? eix.toStdString()
                                              : epk.toStdString();
    if (src.empty()) return;
    auto f = analyzer.analyzeFile(src);
    if (!f) {
        QMessageBox::warning(this, QStringLiteral("Rapor"),
                             QString::fromStdString(f.error().message));
        return;
    }
    auto r = analyzer.exportFileReportTxt(f.value(), path.toStdString());
    if (!r)
        QMessageBox::warning(this, QStringLiteral("Rapor"),
                             QString::fromStdString(r.error().message));
    else
        QMessageBox::information(this, QStringLiteral("Rapor"),
                                 QStringLiteral("TXT kaydedildi."));
}

void AnalysisPage::exportJson() {
    const auto path = QFileDialog::getSaveFileName(
        this, QStringLiteral("JSON rapor"), QStringLiteral("analysis.json"));
    if (path.isEmpty()) return;
    PackAnalyzer analyzer;
    const QString single = singleEdit_->text().trimmed();
    const QString eix = eixEdit_->text().trimmed();
    const QString epk = epkEdit_->text().trimmed();
    if (!eix.isEmpty() && !epk.isEmpty()) {
        auto p = analyzer.analyzePair(eix.toStdString(), epk.toStdString());
        if (!p) {
            QMessageBox::warning(this, QStringLiteral("Rapor"),
                                 QString::fromStdString(p.error().message));
            return;
        }
        auto r = analyzer.exportReportJson(p.value(), path.toStdString());
        if (!r)
            QMessageBox::warning(this, QStringLiteral("Rapor"),
                                 QString::fromStdString(r.error().message));
        else
            QMessageBox::information(this, QStringLiteral("Rapor"),
                                     QStringLiteral("JSON kaydedildi."));
        return;
    }
    const std::string src = !single.isEmpty() ? single.toStdString()
                           : !eix.isEmpty()   ? eix.toStdString()
                                              : epk.toStdString();
    if (src.empty()) return;
    auto f = analyzer.analyzeFile(src);
    if (!f) {
        QMessageBox::warning(this, QStringLiteral("Rapor"),
                             QString::fromStdString(f.error().message));
        return;
    }
    auto r = analyzer.exportFileReportJson(f.value(), path.toStdString());
    if (!r)
        QMessageBox::warning(this, QStringLiteral("Rapor"),
                             QString::fromStdString(r.error().message));
    else
        QMessageBox::information(this, QStringLiteral("Rapor"),
                                 QStringLiteral("JSON kaydedildi."));
}

void AnalysisPage::retranslate() {
    if (auto* s = findChild<QLabel*>(QStringLiteral("AnalysisStatus")))
        s->setText(tr2("Hazır.", "Ready."));
    if (auto* title = findChild<QLabel*>(QStringLiteral("PageTitle")))
        title->setText(tr2("Paket Analizi", "Pack Analysis"));
    if (auto* sub = findChild<QLabel*>(QStringLiteral("PageSubtitle")))
        sub->setText(tr2("Paket yapısını, teknik özelliklerini, dosya kayıtlarını ve desteklenen format bilgilerini inceleyin.",
                         "Inspect pack structure, records and supported format information."));
    const auto buttons = findChildren<QPushButton*>();
    for (auto* b : buttons) {
        const auto tx = b->text();
        if (tx.contains(msg("Analiz")) || tx == QStringLiteral("Analyze"))
            b->setText(tr2("Analiz et", "Analyze"));
        else if (tx.contains(tr2("İptal", "Cancel")) || tx == QStringLiteral("Cancel"))
            b->setText(tr2("İptal", "Cancel"));
        else if (tx.contains(QStringLiteral("TXT")))
            b->setText(tr2("TXT rapor", "TXT report"));
        else if (tx.contains(QStringLiteral("JSON")))
            b->setText(tr2("JSON rapor", "JSON report"));
        else if (tx.contains(QStringLiteral("Seç")) || tx == QStringLiteral("Browse..."))
            b->setText(tr2("Seç...", "Browse..."));
        if (auto* h = findChild<QLabel*>(QStringLiteral("HexLabel")))
        h->setText(tr2("Hex görüntüleyici (salt okunur)", "Hex viewer (read-only)"));
        else if (tx.contains(QStringLiteral("Hex")))
            b->setText(tr2("Hex konumu", "Hex offset"));
    }
}

} // namespace fkgames::ui
