#pragma once

#include <QApplication>
#include <QSettings>
#include <QString>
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
        {"obsidian", "FKGames Obsidian", "FKGames Obsidian",
         "#0c0e12", "#161a20", "#0a0c10", "#e8eaed", "#8b939e",
         "#c5a46e", "#d4b57e", "#2a3038", "#1a140c", "#12151a", "#080a0e"},
        {"quantum", "FKGames Quantum", "FKGames Quantum",
         "#10101d", "#1b1a30", "#0b0b17", "#f0edff", "#9995bd",
         "#9b6dff", "#b18aff", "#34304e", "#ffffff", "#141326", "#090912"},
        {"nova", "FKGames Nova", "FKGames Nova",
         "#f1f4f8", "#ffffff", "#e8edf4", "#202b3b", "#68778b",
         "#3478d4", "#5595ed", "#d7dfe9", "#ffffff", "#ffffff", "#e4eaf2"},
        {"phantom", "FKGames Phantom", "FKGames Phantom",
         "#15111c", "#211a2c", "#100d16", "#eee7f8", "#a49ab5",
         "#a879d8", "#bd91e8", "#3b3049", "#ffffff", "#191421", "#0e0a13"},
        {"velocity", "FKGames Velocity", "FKGames Velocity",
         "#111214", "#1d1f23", "#090a0c", "#f2f2f2", "#a0a2a7",
         "#e53945", "#ff5964", "#393b40", "#ffffff", "#151619", "#08090a"},
        {"emerald", "FKGames Emerald", "FKGames Emerald",
         "#0c1713", "#15251e", "#08110d", "#e2f2e9", "#91aa9b",
         "#24a879", "#42c997", "#294438", "#ffffff", "#101d17", "#060e0a"},
    };
    return all;
}

inline QString themeStylesheet(const ThemePalette& t) {
    return QStringLiteral(R"(
* { font-family: "Segoe UI", "Segoe UI Variable", system-ui, sans-serif; font-size: 13px; }
QMainWindow, QWidget { background-color: %1; color: %5; }
QFrame#NavFrame { background-color: %3; border-right: 1px solid %8; }
QListWidget#NavList { background-color: %3; border: none; outline: none; padding: 6px 0; }
QListWidget#NavList::item { padding: 9px 14px; margin: 2px 8px; color: %5; border-radius: 6px; }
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
QFrame#ProfileBar, QFrame#Panel { background-color: %2; border: 1px solid %8; border-radius: 8px; }
QPushButton#DashCard { background-color: %2; color: %5; border: 1px solid %8; border-radius: 8px; padding: 12px 8px; text-align: center; font-size: 13px; font-weight: 600; }
QPushButton#DashCard:hover { border-color: %6; }
QPushButton#DashCard:disabled { color: %4; background-color: %1; }
QPushButton { background-color: %6; color: %7; border: none; border-radius: 6px; padding: 7px 14px; }
QPushButton:hover { background-color: %9; }
QPushButton:pressed { background-color: %6; }
QPushButton:disabled { background-color: %8; color: %4; }
QPushButton#SecondaryButton { background-color: %2; color: %5; border: 1px solid %8; border-radius: 6px; }
QPushButton#SecondaryButton:hover { border-color: %6; }
QPushButton#PrimaryButton { background-color: %6; color: %7; border: 1px solid %6; border-radius: 6px; padding: 6px 14px; }
QPushButton#PrimaryButton:hover { background-color: %9; }
QPushButton#DangerButton { background-color: #b42318; color: #ffffff; border-radius: 6px; }
QPushButton#DangerButton:hover { background-color: #d92d20; }
QLabel#BrandSub { color: %4; font-size: 11px; }
QLabel#ReadyBadge { color: #3ddc84; font-size: 16px; font-weight: 700; }
QStatusBar { background-color: %10; color: %4; border-top: 1px solid %8; }
QListWidget, QTableWidget, QTreeWidget, QTableView, QTreeView {
    background-color: %11; border: 1px solid %8; color: %5; gridline-color: %8; alternate-background-color: %2;
}
QListWidget::item:selected, QTableWidget::item:selected, QTreeWidget::item:selected,
QTableView::item:selected, QTreeView::item:selected { background-color: %6; color: %7; }
QListWidget::item:hover:!selected, QTableWidget::item:hover:!selected { background-color: %2; }
QHeaderView::section { background-color: %2; color: %5; border: 1px solid %8; padding: 4px; }
QLineEdit, QComboBox, QTextEdit, QPlainTextEdit, QSpinBox, QDoubleSpinBox {
    background-color: %11; border: 1px solid %8; border-radius: 6px; padding: 6px 8px; color: %5;
    selection-background-color: %6; selection-color: %7;
}
QLineEdit:focus, QComboBox:focus, QTextEdit:focus, QPlainTextEdit:focus { border-color: %6; }
QComboBox::drop-down { border: none; width: 20px; }
QComboBox QAbstractItemView { background-color: %2; color: %5; border: 1px solid %8; selection-background-color: %6; selection-color: %7; }
QTabWidget::pane { border: 1px solid %8; background: %2; }
QTabBar::tab { background: %1; color: %5; border: 1px solid %8; padding: 6px 14px; border-top-left-radius: 6px; border-top-right-radius: 6px; }
QTabBar::tab:selected { background: %6; color: %7; border-color: %6; }
QTabBar::tab:hover:!selected { background: %2; }
QCheckBox, QRadioButton { color: %5; spacing: 6px; }
QCheckBox::indicator, QRadioButton::indicator { width: 16px; height: 16px; border: 1px solid %8; background: %11; }
QCheckBox::indicator { border-radius: 3px; }
QRadioButton::indicator { border-radius: 8px; }
QCheckBox::indicator:checked, QRadioButton::indicator:checked { border-color: %6; background: %6; }
QProgressBar { background: %11; border: 1px solid %8; border-radius: 6px; text-align: center; color: %5; }
QProgressBar::chunk { background: %6; border-radius: 5px; }
QScrollBar:vertical { background: %1; width: 10px; }
QScrollBar::handle:vertical { background: %8; min-height: 20px; border-radius: 4px; }
QScrollBar:horizontal { background: %1; height: 10px; }
QScrollBar::handle:horizontal { background: %8; min-width: 20px; border-radius: 4px; }
QGroupBox { border: 1px solid %8; border-radius: 8px; margin-top: 12px; padding: 10px; color: %5; }
QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; color: %5; }
QListWidget::indicator { width: 16px; height: 16px; border: 1px solid %8; border-radius: 3px; background: %11; }
QListWidget::indicator:checked { border-color: %6; background: %6; }
QMenu { background-color: %2; color: %5; border: 1px solid %8; }
QMenu::item:selected { background-color: %6; color: %7; }
QMessageBox, QDialog { background-color: %1; color: %5; }
QMessageBox QLabel, QDialog QLabel { color: %5; background: transparent; }
QToolTip { background-color: %2; color: %5; border: 1px solid %8; }
QSplitter::handle { background: %8; }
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
    if (qApp) qApp->setStyleSheet(themeStylesheet(*t));
    QSettings s(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    s.setValue(QStringLiteral("theme"), t->id);
}

inline QString currentThemeId() {
    QSettings s(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    return s.value(QStringLiteral("theme"), QStringLiteral("obsidian")).toString();
}

} // namespace fkgames::ui
