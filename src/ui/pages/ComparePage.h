#pragma once

#include <QThread>
#include <QWidget>

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace fkgames::ui {

class CompareWorker : public QObject {
    Q_OBJECT
public:
    explicit CompareWorker(QObject* parent = nullptr);
public slots:
    void compare(const QString& a, const QString& b);
signals:
    void finishedOk(const QStringList& rows);
    void failed(const QString& message);
};

class ComparePage : public QWidget {
    Q_OBJECT
public:
    Q_INVOKABLE void retranslate();
    explicit ComparePage(QWidget* parent = nullptr);
    ~ComparePage() override;

private slots:
    void pickA();
    void pickB();
    void startCompare();
    void onOk(const QStringList& rows);
    void onFailed(const QString& message);

private:
    void shutdownWorker();

    QLineEdit* aEdit_{nullptr};
    QLineEdit* bEdit_{nullptr};
    QListWidget* list_{nullptr};
    QPushButton* btn_{nullptr};
    QLabel* status_{nullptr};
    QThread* thread_{nullptr};
    CompareWorker* worker_{nullptr};
};

} // namespace fkgames::ui
