#pragma once

#include <QMessageBox>
#include <QPushButton>
#include <QWidget>

namespace fkgames::ui {

inline bool confirmAction(QWidget* parent, const QString& title, const QString& detail) {
    QMessageBox box(parent);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle(title);
    box.setText(detail + QStringLiteral("\n\nDevam etmek istiyor musunuz?"));
    auto* yes = box.addButton(QStringLiteral("Evet"), QMessageBox::YesRole);
    auto* no = box.addButton(QStringLiteral("Hayır"), QMessageBox::NoRole);
    box.setDefaultButton(no);
    box.exec();
    return box.clickedButton() == yes;
}

} // namespace fkgames::ui
