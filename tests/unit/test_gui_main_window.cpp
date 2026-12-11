/**
 * @file test_gui_main_window.cpp
 * @brief Testes unitários da janela principal (@ref mecanica360::gui::MainWindow) e da tela de identificação.
 * @details Executados sobre a plataforma Qt @c offscreen, validam o estado inicial da janela,
 * o mapeamento de navegação por perfil (@ref mecanica360::Role), o bloqueio de telas não autorizadas,
 * o fluxo de login/logout e a exibição de erros na barra de status.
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
#include "../GuiTestApp.h"

using namespace mecanica360;
using mecanica360::gui::MainWindow;
using mecanica360::gui::Screen;

/**
 * @test Verifica o estado inicial de @ref MainWindow antes da identificação do usuário.
 * @details Confirma que o título da janela corresponde ao nome da empresa, que a navegação
 * permanece desabilitada, que não há usuário ativo e que a tela inicial é @ref Screen::Identification.
 */
TEST_CASE("A janela principal abre com o nome da empresa e sem navegacao", "[unit][gui][window]") {
    ensureApp();
    MainWindow window(QStringLiteral("Oficina Teste"));

    REQUIRE((window.windowTitle() == QStringLiteral("Oficina Teste")));
    REQUIRE_FALSE(window.hasNavigation());
    REQUIRE_FALSE(window.currentUser().has_value());
    REQUIRE((window.currentScreen() == Screen::Identification));
}

/**
 * @test Verifica o mapa de telas e os títulos de navegação permitidos para cada perfil.
 * @details Alterna o usuário atual entre @ref Role::Mechanic, @ref Role::Stockroom,
 * @ref Role::Customer e @ref Role::Manager, validando os títulos exibidos na navegação
 * e a tela padrão selecionada após o login.
 */
TEST_CASE("Cada perfil ve so as telas do seu mapa", "[unit][gui][window]") {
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

/**
 * @test Garante que tentativas de navegação para telas não autorizadas sejam ignoradas.
 * @details Testa chamadas a @ref MainWindow::showScreen sem usuário autenticado e com um usuário
 * @ref Role::Customer tentando acessar @ref Screen::RejectedOrders, confirmando que a tela atual
 * permanece inalterada.
 */
TEST_CASE("Telas nao permitidas ao perfil sao ignoradas", "[unit][gui][window]") {
    ensureApp();
    MainWindow window(QStringLiteral("Oficina Teste"));

    window.showScreen(Screen::OpenOrder);  // sem usuario: ignorado
    REQUIRE((window.currentScreen() == Screen::Identification));

    window.setCurrentUser(User(10, "Cliente", Role::Customer));
    window.showScreen(Screen::RejectedOrders);
    REQUIRE((window.currentScreen() == Screen::OrderList));
}

/**
 * @test Valida o formulário da tela de identificação na construção do @ref User ativo.
 * @details Exercita os widgets @c idEdit, @c nameEdit, @c roleCombo e @c confirmButton em dois cenários:
 * - Nome composto apenas por espaços em branco não libera a navegação nem define usuário.
 * - Dados válidos definem corretamente o usuário atual com ID, nome e perfil selecionados.
 */
TEST_CASE("A tela de identificacao entrega o User escolhido", "[unit][gui][window]") {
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

/**
 * @test Verifica o fluxo de logout ao acionar o botão @c logoutButton.
 * @details Garante que encerrar a sessão remove a navegação, limpa o usuário atual
 * e retorna a janela para @ref Screen::Identification.
 */
TEST_CASE("Trocar usuario remove a navegacao", "[unit][gui][window]") {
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

/**
 * @test Verifica a exibição de mensagens de erro traduzidas na barra de status.
 * @details Aciona @ref ErrorPresenter::show com @ref OrderError::InvalidData e confirma
 * que a mensagem em português aparece em @c QMainWindow::statusBar.
 */
TEST_CASE("Erros sao exibidos na barra de status com a mensagem em portugues", "[unit][gui][window]") {
    ensureApp();
    MainWindow window(QStringLiteral("Oficina Teste"));

    window.errors().show(OrderError::InvalidData);

    REQUIRE((window.statusBar()->currentMessage() ==
             QStringLiteral("Os dados informados são inválidos ou estão incompletos.")));
}