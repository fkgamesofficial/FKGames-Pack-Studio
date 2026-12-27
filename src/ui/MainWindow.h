#pragma once

#include <QMainWindow>

class QListWidget;
class QStackedWidget;
class QLabel;
class QWidget;
class QHBoxLayout;
class QPushButton;

namespace fkgames::ui {
class DashboardPage;
class LogPage;
class SettingsPage;
} // namespace fkgames::ui

namespace fkgames {

class ThemeLogoBar;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onNavChanged(int row);
    void updateStatusBar();
    void applyLanguage(const QString& code);
    void refreshPackTabs();
    void onCloseSession(const QString& id);
    void onCloseAllPacks();

private:
    void buildUi();
    void buildMenu();
    void addNavItem(const QString& text, int standardIcon);
    void updateThemeLogo();
    int topBarWidth() const;
protected:
    void resizeEvent(QResizeEvent* event) override;

    QListWidget* nav_{nullptr};
    QStackedWidget* stack_{nullptr};
    QLabel* statusProfile_{nullptr};
    QLabel* pageTitle_{nullptr};
    QWidget* tabBar_{nullptr};
    QHBoxLayout* tabLayout_{nullptr};
    QPushButton* closeAllBtn_{nullptr};
    ui::DashboardPage* dashboard_{nullptr};
    ui::SettingsPage* settings_{nullptr};
    ui::LogPage* logPage_{nullptr};
    ThemeLogoBar* topLogoBar_{nullptr};
};

} // namespace fkgames
