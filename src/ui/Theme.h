#pragma once

#include <QApplication>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVector>

namespace fkgames::ui {

struct ThemePalette {
    QString id;
    QString nameTr;
    QString nameEn;
    QString window;
    QString panel;
    QString nav;
    QString text;
    QString muted;
    QString accent;
    QString accentHover;
    QString border;
    QString selectedText;
    QString input;
    QString status;
};

inline const QVector<ThemePalette>& themes() {
    static const QVector<ThemePalette> all = {
        {"gaming", "FKGames Gaming", "FKGames Gaming",
         "#161a22", "#1e2430", "#12161e", "#e8eef6", "#9aa6b8",
         "#3b82f6", "#4b92ff", "#2a3344", "#ffffff", "#1a2030", "#10141c"},
        {"premium", "Premium Dark", "Premium Dark",
         "#0f1724", "#162033", "#0c1320", "#e8eef6", "#8ea0b8",
         "#3b82f6", "#4c90ff", "#243044", "#ffffff", "#121b2a", "#0b1018"},
        {"midnight", "Midnight Purple", "Midnight Purple",
         "#121016", "#1c1626", "#0e0b14", "#efeaf6", "#b0a4c4",
         "#7c6aef", "#8d7cf5", "#2c2440", "#ffffff", "#1a1424", "#0e0b14"},
        {"graphite", "Graphite Pro", "Graphite Pro",
         "#20242b", "#2a2f36", "#1a1e24", "#e6e8eb", "#9aa3ad",
         "#8ea0b0", "#a0b0c0", "#3a4048", "#ffffff", "#24282e", "#181c22"},
        {"light", "Professional Light", "Professional Light",
         "#f4f6f8", "#ffffff", "#eef1f5", "#1f2937", "#6b7280",
         "#1d4ed8", "#2563eb", "#d7dee7", "#ffffff", "#ffffff", "#eef1f5"},
        {"future", "Futuristic Blue", "Futuristic Blue",
         "#0b1520", "#122033", "#081018", "#e6f4ff", "#8fb4c8",
         "#22d3ee", "#38e0f0", "#1b3348", "#06202a", "#0e1c2c", "#071018"},
    };
    return all;
}

inline QString themeStylesheet(const ThemePalette& t) {
    return QStringLiteral(R"(
* { font-family: "Segoe UI", "Segoe UI Variable", system-ui, sans-serif; font-size: 13px; }
QMainWindow, QWidget { background-color: %1; color: %5; }
QFrame#NavFrame { background-color: %3; border-right: 1px solid %8; }
QListWidget#NavList { background-color: %3; border: none; outline: none; padding: 6px 0; }
QListWidget#NavList::item { padding: 9px 14px; margin: 2px 8px; color: %5; border-radius: 4px; }
QListWidget#NavList::item:selected { background-color: %6; color: %7; }
QListWidget#NavList::item:hover:!selected { background-color: %2; }
QFrame#PageHeader { background-color: %2; border-bottom: 2px solid %6; }
QLabel#HeaderTitle { font-size: 18px; font-weight: 600; color: %5; }
QLabel#ReadyDot { color: #3ddc84; font-weight: 600; }
QPushButton#HeaderButton { background: transparent; color: %5; border: none; padding: 4px 10px; }
QPushButton#HeaderButton:hover { color: %6; }
QLabel#SectionTitle { color: %5; font-size: 14px; font-weight: 600; }
QLabel#ProfileName { font-size: 18px; font-weight: 700; color: %5; }
QLabel#PageSubtitle { color: %4; }
QFrame#ProfileBar, QFrame#Panel { background-color: %2; border: 1px solid %8; border-radius: 6px; }
QPushButton#DashCard { background-color: %2; color: %5; border: 1px solid %8; border-radius: 8px; padding: 12px 8px; text-align: center; font-size: 13px; font-weight: 600; }
QPushButton#DashCard:hover { border-color: %6; background-color: %2; }
QPushButton#DashCard:disabled { color: %4; background-color: %1; }
QPushButton { background-color: %6; color: %7; border: none; border-radius: 4px; padding: 7px 14px; }
QPushButton:hover { background-color: %9; }
QPushButton:disabled { background-color: %8; color: %4; }
QPushButton#SecondaryButton { background-color: %2; color: %5; border: 1px solid %8; }
QPushButton#PrimaryButton { background-color: %6; color: %7; border: 1px solid %6; border-radius: 4px; padding: 6px 14px; }
QPushButton#PrimaryButton:hover { background-color: %9; }
QLabel#BrandSub { color: %4; font-size: 11px; }
QLabel#ReadyBadge { color: #3ddc84; font-size: 16px; font-weight: 700; }
QStatusBar { background-color: %10; color: %4; border-top: 1px solid %8; }
QListWidget, QTableWidget, QTreeWidget { background-color: %11; border: 1px solid %8; color: %5; }
QHeaderView::section { background-color: %2; color: %5; border: 1px solid %8; padding: 4px; }
QLineEdit, QComboBox, QTextEdit, QPlainTextEdit { background-color: %11; border: 1px solid %8; border-radius: 4px; padding: 6px 8px; color: %5; }
QGroupBox { border: 1px solid %8; border-radius: 6px; margin-top: 12px; padding: 10px; color: %5; }
QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; color: %5; }
QListWidget::indicator { width: 16px; height: 16px; border: 1px solid %8; border-radius: 3px; background: %11; }
QListWidget::indicator:checked { border-color: %6; background: %6; image: url(:/brand/check.svg); }
QMenu { background-color: %2; color: %5; border: 1px solid %8; }
QMenu::item:selected { background-color: %6; color: %7; }
QMessageBox { background-color: %1; }
)")
        .arg(t.window, t.panel, t.nav, t.muted, t.text)
        .arg(t.accent, t.selectedText, t.border, t.accentHover, t.status)
        .arg(t.input);
}

inline const ThemePalette* findTheme(const QString& id) {
    for (const auto& t : themes()) {
        if (t.id == id) return &t;
    }
    return &themes().front();
}

inline void applyTheme(const QString& id) {
    const auto* t = findTheme(id);
    qApp->setStyleSheet(themeStylesheet(*t));
    QSettings s(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    s.setValue(QStringLiteral("theme"), t->id);
}

inline QString currentThemeId() {
    QSettings s(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    return s.value(QStringLiteral("theme"), QStringLiteral("premium")).toString();
}

} // namespace fkgames::ui
