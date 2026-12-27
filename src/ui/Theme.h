#pragma once

#include <QApplication>
#include <QMetaObject>
#include <QWidget>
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
         "#0b0b0e", "#15151b", "#08080b", "#f3ead2", "#b7a67a",
         "#d4af37", "#e6c45a", "#5a4720", "#1a1408", "#101014", "#070709"},
        {"quantum", "FKGames Quantum", "FKGames Quantum",
         "#08101c", "#10182c", "#060a14", "#eaf4ff", "#8ea4cc",
         "#4cc4ff", "#7ad4ff", "#2a4068", "#061018", "#0c1424", "#050812"},
        {"nova", "FKGames Nova", "FKGames Nova",
         "#0e1c2c", "#163044", "#0a1622", "#e8f6ff", "#9ec4de",
         "#7ec8f0", "#a8def8", "#3a6080", "#081420", "#12283c", "#081018"},
        {"phantom", "FKGames Phantom", "FKGames Phantom",
         "#140c20", "#221438", "#0e0818", "#f4eaff", "#c0a8dc",
         "#b070f0", "#c898ff", "#5a3880", "#140820", "#1a102c", "#0a0612"},
        {"velocity", "FKGames Velocity", "FKGames Velocity",
         "#140808", "#241010", "#0c0606", "#ffe8e0", "#d0a090",
         "#ff4a2a", "#ff6a48", "#6a2820", "#1a0808", "#1c0c0c", "#0a0404"},
        {"emerald", "FKGames Emerald", "FKGames Emerald",
         "#0a1610", "#12241c", "#07110c", "#e4f8ee", "#96c0aa",
         "#2ecc71", "#4ae08c", "#24583c", "#062010", "#0e1e16", "#050c08"},
    };
    return all;
}

inline QString themeStylesheet(const ThemePalette& t) {
    return QStringLiteral(R"(
* { font-family: "Segoe UI", "Segoe UI Variable", system-ui, sans-serif; font-size: 13px; }
QMainWindow, QWidget { background-color: %1; color: %5; }
QWidget#AppShell { background-color: %1; border: 1px solid %8; border-radius: 14px; }
QWidget#TopBar { background-color: %1; border: none; border-radius: 10px; }
QLabel#TopLogo { background: transparent; border: none; }
QLabel#TopTitle, QLabel#NavBrand { color: %5; font-size: 14px; font-weight: 700; }
QPushButton#DiscordButton { background-color: %2; color: %5; border: 1px solid %6; border-radius: 10px; padding: 4px; }
QPushButton#DiscordButton:hover { border-color: %6; }
QLabel#EditionLabel { color: %4; font-size: 11px; }
QFrame#HeroFrame { background-color: %2; border: 1px solid %8; border-radius: 12px; }
QLabel#HeroTitle { color: %5; font-size: 24px; font-weight: 700; background: transparent; }
QLabel#HeroSub { color: %4; font-size: 13px; background: transparent; }

QFrame#NavFrame { background-color: %3; border-right: 1px solid %8; }
QListWidget#NavList { background-color: %3; border: none; outline: none; padding: 4px 0; }
QListWidget#NavList::item { background: transparent; border: none; color: %5; }
QListWidget#NavList::item:selected { background: transparent; color: %7; }
QListWidget#NavList::item:hover { background: transparent; }
QFrame#PageHeader { background-color: %2; border: none; border-bottom: 2px solid %6; }
QMenuBar { background-color: %1; color: %5; border: none; }
QMenuBar::item { background: transparent; padding: 4px 10px; }
QMenuBar::item:selected { background-color: %2; }
QStackedWidget, QStackedWidget > QWidget { background-color: %1; }
QFrame#PackTabBar { background-color: %2; border-bottom: 1px solid %8; }
QPushButton#PackTab { background-color: %2; color: %5; border: 1px solid %8; border-radius: 6px; padding: 4px 10px; }
QPushButton#PackTab:hover { border-color: %6; }
QComboBox#ThemeBox, QComboBox#HeaderButton { background-color: %11; color: %5; border: 1px solid %8; }
QLabel#ProfileName, QLabel#ProfileHint, QLabel#PageSubtitle, QLabel#PageTitle, QLabel#SectionTitle { background: transparent; }

QFrame#HeroFrame { background-color: %2; border: 1px solid %8; border-radius: 12px; }
QLabel#HeroTitle { color: %5; font-size: 24px; font-weight: 700; background: transparent; }
QLabel#HeroSub { color: %4; font-size: 13px; background: transparent; }
QLabel#ThemeBanner { border-radius: 12px; }
QLabel#QuickTitle { color: %5; font-size: 17px; font-weight: 800; padding: 2px 0 10px 0; qproperty-alignment: AlignCenter; }
QToolButton#DashCard { min-height: 96px; max-height: 96px; min-width: 0; font-size: 14px; font-weight: 650; padding: 10px 16px; }

QLabel#HeaderTitle { font-size: 18px; font-weight: 600; color: %5; background: transparent; }
QLabel#ReadyDot { color: #3ddc84; font-weight: 600; background: transparent; }
QPushButton#HeaderButton { background: transparent; color: %5; border: none; padding: 4px 10px; }
QPushButton#HeaderButton:hover { color: %6; }
QLabel#SectionTitle { color: %5; font-size: 14px; font-weight: 600; }
QLabel#ProfileName { font-size: 18px; font-weight: 700; color: %5; }
QLabel#PageSubtitle { color: %4; }
QFrame#ProfileBar, QFrame#Panel { background-color: %2; border: 1px solid %8; border-radius: 8px; }
QToolButton#DashCard { background-color: %2; color: %5; border: 1px solid %8; border-radius: 8px; padding: 12px 18px; font-size: 14px; font-weight: 650; text-align: left; }
QToolButton#DashCard:hover { border-color: %6; background-color: %2; }
QToolButton#DashCard:disabled { color: %4; background-color: %1; }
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
    // Persist the new theme before refreshing pages: retranslate() reloads
    // theme-specific assets (such as the dashboard banner) from currentThemeId().
    QSettings s(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    s.setValue(QStringLiteral("theme"), t->id);
    if (qApp) {
        qApp->setStyleSheet(themeStylesheet(*t));
        const auto tops = qApp->topLevelWidgets();
        for (auto* top : tops) {
            const auto pages = top->findChildren<QWidget*>();
            for (auto* page : pages)
                QMetaObject::invokeMethod(page, "retranslate", Qt::DirectConnection);
        }
    }
}

inline QString currentThemeId() {
    QSettings s(QStringLiteral("FKGames"), QStringLiteral("PackStudio"));
    return s.value(QStringLiteral("theme"), QStringLiteral("obsidian")).toString();
}

} // namespace fkgames::ui
