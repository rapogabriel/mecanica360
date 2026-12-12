/**
 * @file GuiTestApp.h
 * @brief Cria a única QApplication permitida por processo de teste (plataforma offscreen).
 *
 * Todos os testes de GUI incluem este cabeçalho em vez de criar a própria QApplication,
 * pois dois objetos QApplication no mesmo executável encerram o programa.
 */

#pragma once

#include <QApplication>
#include <memory>

/// Guarda a aplicação de teste até o listener terminar o caso atual.
inline std::unique_ptr<QApplication>& ownedGuiTestApp() {
    static std::unique_ptr<QApplication> instance;
    return instance;
}

/// @brief Garante a QApplication; usa a plataforma offscreen se `QT_QPA_PLATFORM` não estiver definida.
inline QApplication& ensureApp() {
    static int argc = 1;
    static char appName[] = "tests_gui";
    static char* argv[] = {appName, nullptr};

    if (auto* existing = qobject_cast<QApplication*>(QCoreApplication::instance())) {
        return *existing;
    }

    auto& instance = ownedGuiTestApp();
    instance = std::make_unique<QApplication>(argc, argv);
    return *instance;
}
