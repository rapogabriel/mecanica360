/**
 * @file Theme.cpp
 * @brief Implementação da folha de estilo da GUI.
 */

#include "gui/Theme.h"

namespace mecanica360::gui::theme {

QString styleSheet() {
    const QString css = QStringLiteral(R"(
QWidget { background-color: %1; color: %5; font-size: 14px; }
QLabel { background-color: transparent; }

QWidget#loginCard {
    background-color: %2;
    border: 1px solid %4;
    border-radius: 16px;
}

QLabel#logo {
    background-color: #FFFFFF;
    border-radius: 8px;
    padding: 8px;
}

QLabel#totalLabel {
    color: %7;
    font-size: 28px;
    font-weight: 700;
}

QLabel#orderSummary {
    background-color: %2;
    border: 1px solid %4;
    border-radius: 8px;
    padding: 16px;
}

QListWidget#navigation:focus {
    border: 1px solid %7;
}

QTableWidget:focus {
    border: 1px solid %7;
}

QPushButton[primary="true"]:focus {
    border: 2px solid %5;
}
QLabel#title { font-size: 26px; font-weight: 700; }
QLabel#brand { font-size: 16px; font-weight: 600; color: %7; padding: 0 14px 8px 14px; }
QLabel#userInfo { color: %6; padding: 0 14px 12px 14px; }
QLabel#subtitle, QLabel#hint { color: %6; }
QLabel#formError { color: %9; }
QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QPlainTextEdit {
    background-color: %2; border: 1px solid %4; border-radius: 7px;
    padding: 8px 12px; min-height: 24px; selection-background-color: %7; selection-color: %1;
}
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus,
QPlainTextEdit:focus { border-color: %7; }
QTableWidget {
    background-color: %2; alternate-background-color: %2; border: 1px solid %4;
    gridline-color: %4; selection-background-color: %3; selection-color: %5;
}
QTableWidget::item { padding: 4px 8px; }
QTableWidget::item:selected { background-color: %3; border-left: 3px solid %7; }
QHeaderView::section {
    background-color: %3; color: %6; border: none; border-bottom: 1px solid %4;
    padding: 6px 8px; font-weight: 600;
}
QScrollBar:vertical { background: %1; width: 10px; margin: 0; }
QScrollBar::handle:vertical { background: %4; border-radius: 4px; min-height: 24px; }
QScrollBar::handle:vertical:hover { background: %6; }
QScrollBar:horizontal { background: %1; height: 10px; margin: 0; }
QScrollBar::handle:horizontal { background: %4; border-radius: 4px; min-width: 24px; }
QScrollBar::handle:horizontal:hover { background: %6; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QComboBox QAbstractItemView {
    background-color: %2; border: 1px solid %4; selection-background-color: %3;
}
QPushButton {
    background-color: transparent; border: 1px solid %4; border-radius: 7px;
    padding: 9px 18px; font-weight: 600;
}
QPushButton:hover, QPushButton:focus { border-color: %7; }
QPushButton:pressed { background-color: %3; }
QPushButton:disabled { color: %6; border-color: %4; }
QPushButton[primary="true"] { background-color: %7; border-color: %7; color: %1; font-weight: 700; }
QPushButton[primary="true"]:hover { background-color: %8; border-color: %8; color: %1; }
QWidget#sidebar { background-color: %2; border-right: 1px solid %4; }
QListWidget#navigation { background-color: %2; border: none; outline: none; }
QListWidget#navigation::item { padding: 10px 14px; border-left: 3px solid transparent; }
QListWidget#navigation::item:hover { background-color: %3; }
QListWidget#navigation::item:selected {
    background-color: %3; border-left: 3px solid %7; color: %5;
}
QStatusBar { background-color: %2; border-top: 1px solid %4; color: %6; }
QStatusBar[error="true"] { color: %9; }
)");
    return css.arg(QString::fromLatin1(kBackground), QString::fromLatin1(kSurface),
                   QString::fromLatin1(kSurfaceAlt), QString::fromLatin1(kBorder),
                   QString::fromLatin1(kText), QString::fromLatin1(kTextMuted),
                   QString::fromLatin1(kAccent), QString::fromLatin1(kAccentHover),
                   QString::fromLatin1(kDanger));
}

}  // namespace mecanica360::gui::theme
