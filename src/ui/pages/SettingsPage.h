#pragma once

#include <QWidget>

class QLineEdit;
class QListWidget;

namespace fkgames::ui {

class SettingsPage : public QWidget {
    Q_OBJECT
public:
    explicit SettingsPage(QWidget* parent = nullptr);

signals:
    void profilesChanged();

private slots:
    void onCreateProfile();
    void onDeleteProfile();
    void onActivateProfile();
    void onAnalyzeFolder();
    void refreshList();

private:
    QListWidget* list_{nullptr};
    QLineEdit* nameEdit_{nullptr};
    QLineEdit* packDirEdit_{nullptr};
    QLineEdit* extractDir_{nullptr};
    QLineEdit* outputDir_{nullptr};
};

} // namespace fkgames::ui
