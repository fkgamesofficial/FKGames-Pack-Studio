#pragma once

#include "util/CancelToken.h"

#include <QString>
#include <QThread>
#include <QWidget>
#include <memory>

class QLineEdit;
class QPlainTextEdit;
class QLabel;
class QProgressBar;
class QPushButton;

namespace fkgames::ui {

/** Worker: runs PackAnalyzer on a background QThread. No UI object access. */
class AnalysisWorker : public QObject {
    Q_OBJECT
public:
    explicit AnalysisWorker(QObject* parent = nullptr);

public slots:
    void run(const QString& eix, const QString& epk, const QString& single);
    void requestCancel();
    void resetCancel();

signals:
    void progress(const QString& stage, int percent);
    void finishedOk(const QString& infoText, const QString& warnings, const QString& hexPath);
    void finishedError(const QString& message);

private:
    fkgames::CancelToken cancel_;
};

class AnalysisPage : public QWidget {
    Q_OBJECT
public:
    Q_INVOKABLE void retranslate();
    explicit AnalysisPage(QWidget* parent = nullptr);
    ~AnalysisPage() override;

private slots:
    void pickEix();
    void pickEpk();
    void pickSingle();
    void runAnalysis();
    void cancelAnalysis();
    void exportTxt();
    void exportJson();
    void goOffset();
    void refreshHex();

    void onProgress(const QString& stage, int percent);
    void onFinishedOk(const QString& info, const QString& warnings, const QString& hexPath);
    void onFinishedError(const QString& message);

private:
    void setBusy(bool busy);

    QLineEdit* eixEdit_{nullptr};
    QLineEdit* epkEdit_{nullptr};
    QLineEdit* singleEdit_{nullptr};
    QLineEdit* offsetEdit_{nullptr};
    QPlainTextEdit* infoView_{nullptr};
    QPlainTextEdit* hexView_{nullptr};
    QPlainTextEdit* warnView_{nullptr};
    QLabel* statusLabel_{nullptr};
    QProgressBar* progress_{nullptr};
    QPushButton* runBtn_{nullptr};
    QPushButton* cancelBtn_{nullptr};
    QString lastHexPath_;

    QThread* workerThread_{nullptr};
    AnalysisWorker* worker_{nullptr};
    bool busy_{false};
    bool closing_{false};
};

} // namespace fkgames::ui
