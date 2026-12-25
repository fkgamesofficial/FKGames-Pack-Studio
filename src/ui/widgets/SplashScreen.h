#pragma once

#include <QWidget>

class QLabel;
class QProgressBar;

namespace fkgames::ui {

class SplashScreen : public QWidget {
    Q_OBJECT
public:
    explicit SplashScreen(QWidget* parent = nullptr);
    void setStage(int percent, const QString& text);

private:
    QLabel* status_{nullptr};
    QProgressBar* bar_{nullptr};
};

} // namespace fkgames::ui
