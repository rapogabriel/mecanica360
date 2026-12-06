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
QLabel#title { font-size: 22px; font-weight: 600; }
QLabel#brand { font-size: 16px; font-weight: 600; color: %7; padding: 0 14px 8px 14px; }
QLabel#userInfo { color: %6; padding: 0 14px 12px 14px; }
QLabel#subtitle, QLabel#hint { color: %6; }
QLabel#formError { color: %9; }
QLineEdit, QSpinBox, QComboBox {
    background-color: %2; border: 1px solid %4; border-radius: 2px;
    padding: 6px 8px; min-height: 22px;
}
QLineEdit:focus, QSpinBox:focus, QComboBox:focus { border-color: %7; }
QComboBox QAbstractItemView {
    background-color: %2; border: 1px solid %4; selection-background-color: %3;
}
QPushButton {
    background-color: transparent; border: 1px solid %4; border-radius: 2px;
    padding: 6px 14px; font-weight: 500;
}
QPushButton:hover, QPushButton:focus { border-color: %7; }
QPushButton[primary="true"] { border-color: %7; color: %7; }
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
