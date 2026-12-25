#pragma once

#include <QWidget>

class QPlainTextEdit;

namespace fkgames::ui {

class LogPage : public QWidget {
    Q_OBJECT
public:
    explicit LogPage(QWidget* parent = nullptr);
    void appendLine(const QString& line);
    void reloadFromLogger();

private:
    QPlainTextEdit* text_{nullptr};
};

} // namespace fkgames::ui
