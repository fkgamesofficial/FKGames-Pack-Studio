#pragma once

#include <QFrame>

class QLabel;

namespace fkgames::ui {

/** Aşama bilgisi / tamamlanmamış özellik uyarısı */
class StatusBanner : public QFrame {
    Q_OBJECT
public:
    explicit StatusBanner(QWidget* parent = nullptr);
    void setText(const QString& text);

private:
    QLabel* label_{nullptr};
};

} // namespace fkgames::ui
