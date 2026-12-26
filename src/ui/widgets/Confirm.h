#pragma once

#include "ui/I18n.h"
#include <QMessageBox>
#include <QSettings>
#include <QPushButton>
#include <QWidget>

namespace fkgames::ui {

inline bool confirmAction(QWidget* parent, const QString& title, const QString& detail) {
    QMessageBox box(parent);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle(title);
    box.setText(detail + QStringLiteral("\n\n") + tContinue());
    QSettings prefs(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    const bool en = prefs.value(QStringLiteral("language")).toString() == QStringLiteral("en");
    auto* yes = box.addButton(en ? QStringLiteral("Yes") : QStringLiteral("Evet"), QMessageBox::YesRole);
    auto* no = box.addButton(en ? QStringLiteral("No") : QStringLiteral("Hayır"), QMessageBox::NoRole);
    box.setDefaultButton(no);
    box.exec();
    return box.clickedButton() == yes;
}

} // namespace fkgames::ui
