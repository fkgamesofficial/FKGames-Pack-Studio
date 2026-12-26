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
        // Obsidian: premium black / anthracite
        {"obsidian", "FKGames Obsidian", "FKGames Obsidian",
         "#0c0e12", "#161a20", "#0a0c10", "#e8eaed", "#8b939e",
         "#c5a46e", "#d4b57e", "#2a3038", "#1a140c", "#12151a", "#080a0e"},
        // Quantum: neon blue / purple
        {"quantum", "FKGames Quantum", "FKGames Quantum",
         "#0a0614", "#140c24", "#080412", "#f0e8ff", "#a090c0",
         "#7c4dff", "#9d6dff", "#2a1848", "#ffffff", "#100818", "#06040c"},
        // Nova: modern bright / light
        {"nova", "FKGames Nova", "FKGames Nova",
         "#f7f8fa", "#ffffff", "#eef1f6", "#1a2332", "#5c6b80",
         "#2563eb", "#3b82f6", "#d5dde8", "#ffffff", "#ffffff", "#e8edf4"},
        // Phantom: dark purple / smoke
        {"phantom", "FKGames Phantom", "FKGames Phantom",
         "#121014", "#1c1820", "#0e0c10", "#ece6f0", "#9a90a8",
         "#a78bfa", "#c4b5fd", "#322838", "#1a1020", "#161218", "#0c0a0e"},
        // Velocity: dynamic red / black
        {"velocity", "FKGames Velocity", "FKGames Velocity",
         "#0e0a0a", "#1a1010", "#0a0606", "#f5e8e8", "#b09090",
         "#e11d48", "#f43f5e", "#3a2020", "#ffffff", "#140c0c", "#080404"},
        // Emerald: deep green / emerald
        {"emerald", "FKGames Emerald", "FKGames Emerald",
         "#061210", "#0c1c18", "#040e0c", "#e6f5f0", "#7aa898",
         "#10b981", "#34d399", "#1a3830", "#042018", "#0a1614", "#040c0a"},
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
QPushButton:pressed { background-color: %6; }
QPushButton:disabled { background-color: %8; color: %4; }
QPushButton#SecondaryButton { background-color: %2; color: %5; border: 1px solid %8; }
QPushButton#SecondaryButton:hover { border-color: %6; }
QPushButton#PrimaryButton { background-color: %6; color: %7; border: 1px solid %6; border-radius: 4px; padding: 6px 14px; }
QPushButton#PrimaryButton:hover { background-color: %9; }
QLabel#BrandSub { color: %4; font-size: 11px; }
QLabel#ReadyBadge { color: #3ddc84; font-size: 16px; font-weight: 700; }
QStatusBar { background-color: %10; color: %4; border-top: 1px solid %8; }
QListWidget, QTableWidget, QTreeWidget, QTableView, QTreeView {
    background-color: %11; border: 1px solid %8; color: %5; gridline-color: %8; alternate-background-color: %2;
}
QListWidget::item:selected, QTableWidget::item:selected, QTreeWidget::item:selected,
QTableView::item:selected, QTreeView::item:selected { background-color: %6; color: %7; }
QListWidget::item:hover, QTableWidget::item:hover { background-color: %2; }
QHeaderView::section { background-color: %2; color: %5; border: 1px solid %8; padding: 4px; }
QLineEdit, QComboBox, QTextEdit, QPlainTextEdit, QSpinBox, QDoubleSpinBox {
    background-color: %11; border: 1px solid %8; border-radius: 4px; padding: 6px 8px; color: %5; selection-background-color: %6; selection-color: %7;
}
QLineEdit:focus, QComboBox:focus, QTextEdit:focus, QPlainTextEdit:focus { border-color: %6; }
QComboBox::drop-down { border: none; width: 20px; }
QComboBox QAbstractItemView { background-color: %2; color: %5; border: 1px solid %8; selection-background-color: %6; selection-color: %7; }
QTabWidget::pane { border: 1px solid %8; background: %2; }
QTabBar::tab { background: %1; color: %5; border: 1px solid %8; padding: 6px 14px; }
QTabBar::tab:selected { background: %6; color: %7; border-color: %6; }
QTabBar::tab:hover:!selected { background: %2; }
QCheckBox, QRadioButton { color: %5; spacing: 6px; }
QCheckBox::indicator, QRadioButton::indicator { width: 16px; height: 16px; border: 1px solid %8; background: %11; }
QCheckBox::indicator { border-radius: 3px; }
QRadioButton::indicator { border-radius: 8px; }
QCheckBox::indicator:checked, QRadioButton::indicator:checked { border-color: %6; background: %6; }
QProgressBar { background: %11; border: 1px solid %8; border-radius: 4px; text-align: center; color: %5; }
QProgressBar::chunk { background: %6; border-radius: 3px; }
QScrollBar:vertical { background: %1; width: 10px; }
QScrollBar::handle:vertical { background: %8; min-height: 20px; border-radius: 4px; }
QScrollBar:horizontal { background: %1; height: 10px; }
QScrollBar::handle:horizontal { background: %8; min-width: 20px; border-radius: 4px; }
QGroupBox { border: 1px solid %8; border-radius: 6px; margin-top: 12px; padding: 10px; color: %5; }
QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; color: %5; }
QListWidget::indicator { width: 16px; height: 16px; border: 1px solid %8; border-radius: 3px; background: %11; }
QListWidget::indicator:checked { border-color: %6; background: %6; }
QMenu { background-color: %2; color: %5; border: 1px solid %8; }
QMenu::item:selected { background-color: %6; color: %7; }
QMessageBox, QDialog { background-color: %1; color: %5; }
QMessageBox QLabel, QDialog QLabel { color: %5; }
QToolTip { background-color: %2; color: %5; border: 1px solid %8; }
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
    return s.value(QStringLiteral("theme"), QStringLiteral("obsidian")).toString();
}

} // namespace fkgames::ui
