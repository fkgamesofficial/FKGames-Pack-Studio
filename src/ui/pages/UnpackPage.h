#pragma once

#include "util/CancelToken.h"

#include <QString>
#include <QStringList>
#include <QThread>
#include <QWidget>
#include <cstdint>

class QLabel;
class QListWidget;
class QProgressBar;
class QPushButton;

namespace fkgames::ui {

/** Background worker. Does not touch widgets. */
class UnpackWorker : public QObject {
    Q_OBJECT
public:
    explicit UnpackWorker(QObject* parent = nullptr);

public slots:
    void openPair(const QString& eixPath, const QString& epkPath);
    void openFk(const QString& path);
    void openMdp(const QString& path);
    void extractFk(const QString& path, const QString& outputDir);
    void extractFkIds(const QString& path, const QStringList& ids, const QString& outputDir);
    void extractOne(const QString& eixPath, const QString& epkPath,
                    quint32 id, const QString& outputDir);
    void extractAll(const QString& eixPath, const QString& epkPath,
                    const QString& outputDir);
    void extractIds(const QString& eixPath, const QString& epkPath,
                    const QStringList& ids, const QString& outputDir);
    void requestCancel();

signals:
    void progress(const QString& stage, int percent);
    void openCompleted(const QString& summary, const QStringList& rows);
    void extractCompleted(const QString& summary);
    void workFailed(const QString& message);

private:
    fkgames::CancelToken cancel_;
};

class UnpackPage : public QWidget {
    Q_OBJECT
public:
    Q_INVOKABLE void retranslate();
    explicit UnpackPage(QWidget* parent = nullptr);
    ~UnpackPage() override;

private slots:
    void pickAndOpen();
    void extractSelected();
    void extractEverything();
    void selectAll();
    void clearSelection();
    void cancelWork();
    void onProgress(const QString& stage, int percent);
    void onOpened(const QString& summary, const QStringList& rows);
    void onExtracted(const QString& summary);
    void onFailed(const QString& message);

private:
    void setBusy(bool busy);
    void shutdownWorker();

    QLabel* status_{nullptr};
    QLabel* pathLabel_{nullptr};
    QListWidget* list_{nullptr};
    QProgressBar* progress_{nullptr};
    QPushButton* openBtn_{nullptr};
    QPushButton* extractBtn_{nullptr};
    QPushButton* extractAllBtn_{nullptr};
    QPushButton* selectAllBtn_{nullptr};
    QPushButton* clearBtn_{nullptr};
    QPushButton* cancelBtn_{nullptr};
    QLabel* countLabel_{nullptr};

    QString eixPath_;
    QString epkPath_;
    bool busy_{false};
    bool closing_{false};

    QThread* workerThread_{nullptr};
    UnpackWorker* worker_{nullptr};
};

} // namespace fkgames::ui
