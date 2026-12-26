#pragma once

#include <QWidget>

class QLabel;
class QListWidget;

namespace fkgames::ui {

class DashboardPage : public QWidget {
    Q_OBJECT
public:
    Q_INVOKABLE void retranslate();
    explicit DashboardPage(QWidget* parent = nullptr);
    void refresh();

signals:
    void requestNavigate(int pageIndex);

private:
    QLabel* profileName_{nullptr};
    QLabel* profileHint_{nullptr};
    QLabel* packDir_{nullptr};
    QLabel* profileCount_{nullptr};
    QLabel* statusDir_{nullptr};
    QLabel* statusCount_{nullptr};
    QListWidget* recentList_{nullptr};
};

} // namespace fkgames::ui
