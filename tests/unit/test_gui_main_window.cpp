/**
 * @file test_gui_main_window.cpp
 * @brief Testes da janela principal e da tela de identificação (plataforma Qt offscreen).
 */

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QString>

#include "Types.h"
#include "ValueClasses.h"
#include "gui/ErrorPresenter.h"
#include "gui/MainWindow.h"

using namespace mecanica360;
using mecanica360::gui::MainWindow;
using mecanica360::gui::Screen;

namespace {

/// Cria a QApplication uma unica vez, em modo offscreen se nada foi configurado.
void ensureApp() {
    static int argc = 1;
    static char name[] = "tests";
    static char* argv[] = {name, nullptr};
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }
    static QApplication app(argc, argv);
    (void)app;
}

}  // namespace

TEST_CASE("A janela principal abre com o nome da empresa e sem navegacao", "[gui][window]") {
    ensureApp();
    MainWindow window(QStringLiteral("Oficina Teste"));

    REQUIRE((window.windowTitle() == QStringLiteral("Oficina Teste")));
    REQUIRE_FALSE(window.hasNavigation());
    REQUIRE_FALSE(window.currentUser().has_value());
    REQUIRE((window.currentScreen() == Screen::Identification));
}

TEST_CASE("Cada perfil ve so as telas do seu mapa", "[gui][window]") {
    ensureApp();
    MainWindow window(QStringLiteral("Oficina Teste"));

    window.setCurrentUser(User(7, "Carlos", Role::Mechanic));
    REQUIRE(window.hasNavigation());
    REQUIRE((window.navigationTitles() ==
             QStringList{QStringLiteral("Abrir ordem de serviço"), QStringLiteral("Ordens de serviço")}));
    REQUIRE((window.currentScreen() == Screen::OpenOrder));

    window.setCurrentUser(User(5, "Ana", Role::Stockroom));
    REQUIRE((window.navigationTitles() == QStringList{QStringLiteral("OS pendentes de orçamento")}));
    REQUIRE((window.currentScreen() == Screen::PendingOrders));

    window.setCurrentUser(User(10, "Cliente", Role::Customer));
    REQUIRE((window.navigationTitles() == QStringList{QStringLiteral("Ordens de serviço")}));

    window.setCurrentUser(User(1, "Gerente", Role::Manager));
    REQUIRE((window.navigationTitles() ==
             QStringList{QStringLiteral("Ordens de serviço"),
                         QStringLiteral("Recusadas por falta de estoque")}));
}

TEST_CASE("Telas nao permitidas ao perfil sao ignoradas", "[gui][window]") {
    ensureApp();
    MainWindow window(QStringLiteral("Oficina Teste"));

    window.showScreen(Screen::OpenOrder);  // sem usuario: ignorado
    REQUIRE((window.currentScreen() == Screen::Identification));

    window.setCurrentUser(User(10, "Cliente", Role::Customer));
    window.showScreen(Screen::RejectedOrders);
    REQUIRE((window.currentScreen() == Screen::OrderList));
}

TEST_CASE("A tela de identificacao entrega o User escolhido", "[gui][window]") {
    ensureApp();
    MainWindow window(QStringLiteral("Oficina Teste"));

    auto* id = window.findChild<QSpinBox*>(QStringLiteral("idEdit"));
    auto* name = window.findChild<QLineEdit*>(QStringLiteral("nameEdit"));
    auto* role = window.findChild<QComboBox*>(QStringLiteral("roleCombo"));
    auto* confirm = window.findChild<QPushButton*>(QStringLiteral("confirmButton"));
    REQUIRE(id != nullptr);
    REQUIRE(name != nullptr);
    REQUIRE(role != nullptr);
    REQUIRE(confirm != nullptr);

    SECTION("nome vazio nao libera a navegacao") {
        id->setValue(7);
        name->setText(QStringLiteral("   "));
        confirm->click();
        REQUIRE_FALSE(window.hasNavigation());
        REQUIRE_FALSE(window.currentUser().has_value());
    }

    SECTION("dados validos definem o usuario e o perfil") {
        id->setValue(7);
        name->setText(QStringLiteral("Carlos"));
        role->setCurrentIndex(role->findData(static_cast<int>(Role::Manager)));
        confirm->click();

        REQUIRE(window.hasNavigation());
        REQUIRE(window.currentUser().has_value());
        REQUIRE(window.currentUser()->id() == 7);
        REQUIRE(window.currentUser()->name() == "Carlos");
        REQUIRE((window.currentUser()->role() == Role::Manager));
    }
}

TEST_CASE("Trocar usuario remove a navegacao", "[gui][window]") {
    ensureApp();
    MainWindow window(QStringLiteral("Oficina Teste"));
    window.setCurrentUser(User(7, "Carlos", Role::Mechanic));
    REQUIRE(window.hasNavigation());

    auto* logout = window.findChild<QPushButton*>(QStringLiteral("logoutButton"));
    REQUIRE(logout != nullptr);
    logout->click();

    REQUIRE_FALSE(window.hasNavigation());
    REQUIRE_FALSE(window.currentUser().has_value());
    REQUIRE((window.currentScreen() == Screen::Identification));
}

TEST_CASE("Erros sao exibidos na barra de status com a mensagem em portugues", "[gui][window]") {
    ensureApp();
    MainWindow window(QStringLiteral("Oficina Teste"));

    window.errors().show(OrderError::InvalidData);

    REQUIRE((window.statusBar()->currentMessage() ==
             QStringLiteral("Os dados informados são inválidos ou estão incompletos.")));
}
