#pragma once

#include <QWidget>

namespace fkgames::ui {

class SecurityPage : public QWidget {
    Q_OBJECT
public:
    Q_INVOKABLE void retranslate();
    explicit SecurityPage(QWidget* parent = nullptr);
};

} // namespace fkgames::ui
