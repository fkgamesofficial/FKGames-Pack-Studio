#pragma once

#include <QWidget>

class QLineEdit;

namespace fkgames::ui {

class ConvertPage : public QWidget {
    Q_OBJECT
public:
    Q_INVOKABLE void retranslate();
    explicit ConvertPage(QWidget* parent = nullptr);

private:
    QLineEdit* eix_{nullptr};
    QLineEdit* out_{nullptr};
};

} // namespace fkgames::ui
