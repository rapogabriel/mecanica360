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
inline QApplication& ensureApp() {
    static int argc = 1;
    static char appName[] = "tests_gui";
    static char* argv[] = {appName, nullptr};

    if (auto* existing = qobject_cast<QApplication*>(QCoreApplication::instance())) {
        return *existing;
    }

    // Alocado intencionalmente sem destrutor estático para evitar
    // SEGFAULT no teardown do Qt6 após o retorno de main() no Catch2.
    static QApplication* app = new QApplication(argc, argv);
    return *app;
}
