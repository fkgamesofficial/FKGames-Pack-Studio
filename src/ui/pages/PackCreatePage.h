#pragma once

#include <QThread>
#include <QWidget>

class QComboBox;

class QLabel;
class QLineEdit;
class QPushButton;

namespace fkgames::ui {

class PackCreateWorker : public QObject {
    Q_OBJECT
public:
    explicit PackCreateWorker(QObject* parent = nullptr);
public slots:
    void create(const QString& sourceDir, const QString& eixOut, const QString& epkOut);
    void createFk(const QString& sourceDir, const QString& fkOut);
signals:
    void finishedOk(const QString& summary);
    void failed(const QString& message);
};

class PackCreatePage : public QWidget {
    Q_OBJECT
public:
    Q_INVOKABLE void retranslate();
    explicit PackCreatePage(QWidget* parent = nullptr);
    ~PackCreatePage() override;

private slots:
    void pickSource();
    void pickOutput();
    void startCreate();
    void onOk(const QString& summary);
    void onFailed(const QString& message);

private:
    void setBusy(bool busy);
    void shutdownWorker();

    QLineEdit* sourceEdit_{nullptr};
    QLineEdit* outputEdit_{nullptr};
    QLineEdit* epkEdit_{nullptr};
    QComboBox* formatBox_{nullptr};
    QPushButton* packBtn_{nullptr};
    QLabel* status_{nullptr};
    QThread* thread_{nullptr};
    PackCreateWorker* worker_{nullptr};
    bool busy_{false};
    bool outputManual_{false};
};

} // namespace fkgames::ui
