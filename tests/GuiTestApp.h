/**
 * @file GuiTestApp.h
 * @brief Cria a única QApplication permitida por processo de teste (plataforma offscreen).
 *
 * Todos os testes de GUI incluem este cabeçalho em vez de criar a própria QApplication,
 * pois dois objetos QApplication no mesmo executável encerram o programa.
 */

#pragma once

#include <QApplication>

/// @brief Garante a QApplication; usa a plataforma offscreen se `QT_QPA_PLATFORM` não estiver definida.
inline void ensureApp() {
    static int argc = 1;
    static char name[] = "tests";
    static char* argv[] = {name, nullptr};
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }
    static QApplication app(argc, argv);
    (void)app;
}
