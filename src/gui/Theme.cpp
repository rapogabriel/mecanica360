/**
 * @file Theme.cpp
 * @brief Define a folha de estilo compartilhada pelas telas da oficina.
 */

#include "gui/Theme.h"

namespace mecanica360::gui::theme {

/// @brief Centraliza as regras visuais compartilhadas pelos widgets.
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
    background-color: %2;
    border: 1px solid %4;
    border-radius: 10px;
    padding: 18px;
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

QPlainTextEdit#diagnosisEdit {
    min-height: 65px;
    padding: 8px 12px;
}

QLabel#detailText {
    background-color: %2;
    border: 1px solid %4;
    border-radius: 10px;
    padding: 18px;
    font-size: 14px;
}

QLabel#emptyLabel {
    color: %6;
    padding: 12px;
}

QPushButton[danger="true"], QPushButton#dangerButton {
    color: %9;
    border-color: %9;
}

QPushButton[danger="true"]:hover, QPushButton#dangerButton:hover {
    background-color: #B93842;
    color: #FFFFFF;
}

QPushButton[danger="true"]:focus, QPushButton#dangerButton:focus {
    border: 2px solid %9;
}

QSpinBox, QDoubleSpinBox {
    padding-right: 28px;
}

QSpinBox::up-button, QDoubleSpinBox::up-button,
QSpinBox::down-button, QDoubleSpinBox::down-button {
    width: 24px;
    background-color: %3;
}

QSpinBox::up-arrow, QDoubleSpinBox::up-arrow {
    image: url(:/mecanica360/arrow-up.png);
    width: 12px;
    height: 12px;
}

QSpinBox::down-arrow, QDoubleSpinBox::down-arrow,
QComboBox::down-arrow {
    image: url(:/mecanica360/arrow-down.png);
    width: 12px;
    height: 12px;
}

QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover,
QSpinBox::down-button:hover, QDoubleSpinBox::down-button:hover {
    background-color: %4;
}
QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QPlainTextEdit {
    background-color: %2; border: 1px solid %4; border-radius: 7px;
    padding: 8px 12px; min-height: 24px; selection-background-color: %7; selection-color: %1;
}
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus,
QPlainTextEdit:focus { border-color: %7; }
QTableWidget {
    background-color: %2; alternate-background-color: #192C34; border: 1px solid %4;
    gridline-color: %4; selection-background-color: %3; selection-color: %5;
}
QTableWidget::item { padding: 4px 8px; }
QTableWidget::item:selected {
    background-color: #304C59;
    color: %5;
}
QHeaderView::section {
    background-color: %3; color: %6; border: none; border-bottom: 1px solid %4;
    padding: 6px 8px; font-weight: 600;
}
QScrollBar:vertical { background: %1; width: 10px; margin: 0; }
QScrollBar::handle:vertical { background: %6; border-radius: 4px; min-height: 24px; }
QScrollBar::handle:vertical:hover { background: %5; }
QScrollBar:horizontal { background: %1; height: 10px; margin: 0; }
QScrollBar::handle:horizontal { background: %6; border-radius: 4px; min-width: 24px; }
QScrollBar::handle:horizontal:hover { background: %5; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QComboBox QAbstractItemView {
    background-color: %2; border: 1px solid %4; selection-background-color: %3;
}
QPushButton {
    background-color: transparent; border: 1px solid %4; border-radius: 7px;
    padding: 9px 12px; font-weight: 600;
}
QPushButton:hover, QPushButton:focus { border-color: %7; }
QPushButton:pressed { background-color: %3; }
QPushButton:disabled { color: %6; border-color: %4; }
QPushButton[primary="true"] { background-color: %7; border-color: %7; color: %1; font-weight: 700; }
QPushButton[primary="true"]:hover { background-color: %8; border-color: %8; color: %1; }
QWidget#sidebar { background-color: %2; border-right: 1px solid %4; }
QListWidget#navigation { background-color: %2; border: 1px solid transparent; outline: none; }
QListWidget#navigation::item { padding: 10px 14px; border-left: 3px solid transparent; }
QListWidget#navigation::item:hover { background-color: %3; }
QListWidget#navigation::item:selected {
    background-color: %3; border-left: 3px solid %7; color: %5;
}
QListWidget#navigation:focus { border-color: %7; }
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
