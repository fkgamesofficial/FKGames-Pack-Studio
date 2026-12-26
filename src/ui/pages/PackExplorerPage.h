#pragma once

#include <QByteArray>
#include <QString>
#include <QThread>
#include <QWidget>
#include <cstdint>
#include <string>
#include <vector>

class QLabel;
class QLineEdit;
class QPushButton;
class QTreeWidget;

namespace fkgames::ui {

struct ExplorerFile {
    std::uint32_t id{0};
    QString name;          ///< Worker'da bir kez üretilen görüntü adı. UI tekrar çözmez.
    std::string rawName;   ///< EIX ham baytları. Yeniden adlandırılmadıysa pakete bu yazılır.
    QByteArray rawBytes;   ///< Aynı ham baytlar (Qt tipi, kuyruklu sinyalde kopyalanır).
    QByteArray data;
    bool renamed{false};   ///< Kullanıcı adı değiştirdiyse true. Kayıtta ham bayt korunmaz.
};

using ExplorerFileList = std::vector<ExplorerFile>;

class ExplorerWorker : public QObject {
    Q_OBJECT
public:
    explicit ExplorerWorker(QObject* parent = nullptr);
public slots:
    void openPack(const QString& eixPath);
    void savePack(const QString& eixOut, const QString& sourceEix,
                  const ExplorerFileList& files);
signals:
    void opened(const QString& eix, const QString& epk,
                const ExplorerFileList& files);
    void saved(const QString& summary);
    void failed(const QString& message);
};

class PackExplorerPage : public QWidget {
    Q_OBJECT
public:
    Q_INVOKABLE void retranslate();
    explicit PackExplorerPage(QWidget* parent = nullptr);
    ~PackExplorerPage() override;

private slots:
    void openPack();
    void addFile();
    void removeFile();
    void replaceFile();
    void renameFile();
    void savePack();
    void filterTree(const QString& text);
    void onOpened(const QString& eix, const QString& epk,
                  const std::vector<ExplorerFile>& files);
    void onSaved(const QString& summary);
    void onFailed(const QString& message);

private:
    void rebuildTree();
    void setBusy(bool busy);
    void shutdownWorker();
    int selectedRow() const;

    QLineEdit* search_{nullptr};
    QTreeWidget* tree_{nullptr};
    QLabel* status_{nullptr};
    QPushButton* addBtn_{nullptr};
    QPushButton* removeBtn_{nullptr};
    QPushButton* replaceBtn_{nullptr};
    QPushButton* renameBtn_{nullptr};
    QPushButton* saveBtn_{nullptr};
    QString sourceEix_;
    QString sourceEpk_;
    std::vector<ExplorerFile> files_;
    QThread* thread_{nullptr};
    ExplorerWorker* worker_{nullptr};
    bool busy_{false};
};

} // namespace fkgames::ui

Q_DECLARE_METATYPE(fkgames::ui::ExplorerFile)
Q_DECLARE_METATYPE(fkgames::ui::ExplorerFileList)
