#pragma once

#include <QThread>
#include <QWidget>

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace fkgames::ui {

class BatchWorker : public QObject {
    Q_OBJECT
public:
    explicit BatchWorker(QObject* parent = nullptr);
public slots:
    void extractFolder(const QString& folder, const QString& output);
signals:
    void finishedOk(const QStringList& rows);
    void failed(const QString& message);
};

class BatchPage : public QWidget {
    Q_OBJECT
public:
    Q_INVOKABLE void retranslate();
    explicit BatchPage(QWidget* parent = nullptr);
    ~BatchPage() override;

private slots:
    void pickFolder();
    void pickOutput();
    void startBatch();
    void onOk(const QStringList& rows);
    void onFailed(const QString& message);

private:
    QLineEdit* folderEdit_{nullptr};
    QLineEdit* outputEdit_{nullptr};
    QListWidget* list_{nullptr};
    QPushButton* btn_{nullptr};
    QLabel* status_{nullptr};
    QThread* thread_{nullptr};
    BatchWorker* worker_{nullptr};
};

} // namespace fkgames::ui
