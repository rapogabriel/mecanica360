/**
 * @file test_gui_query_flow.cpp
 * @brief Testes de integração do fluxo de consulta na janela principal (@ref mecanica360::gui::MainWindow).
 * @details Executados sobre a plataforma Qt @c offscreen com gateway dublê (@ref StubOrderGateway),
 * validam a navegação integrada entre listagem geral, listagem de OS recusadas e tela de detalhes,
 * além do bloqueio de acesso a telas não autorizadas pelo perfil ativo.
 */

#include <catch2/catch_test_macros.hpp>

#include <QPushButton>
#include <QString>
#include <QTableWidget>

#include "../GuiTestApp.h"
#include "../OrderSamples.h"
#include "../StubOrderGateway.h"
#include "Types.h"
#include "ValueClasses.h"
#include "gui/MainWindow.h"

using namespace mecanica360;
using mecanica360::gui::MainWindow;
using mecanica360::gui::Screen;

/**
 * @test Valida o fluxo completo de navegação entre a lista de OS e a tela de detalhes.
 * @details Autentica um @ref Role::Customer, verifica o carregamento inicial de @ref Screen::OrderList,
 * seleciona uma OS para abrir @ref Screen::OrderDetail (confirmando a consulta por ID no gateway)
 * e aciona @c detailBackButton para retornar à lista, garantindo o recarregamento dos dados.
 */
TEST_CASE("Janela: lista, detalhe e volta para a lista", "[integration][gui][flow]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.checkResult = StubOrderGateway::Orders{makeOrder(5, "AAA1A11")};
    gateway.byIdResult = makeOrder(5, "AAA1A11");
    MainWindow window(QStringLiteral("Oficina Teste"));
    window.setOrderGateway(&gateway);

    window.setCurrentUser(User(10, "Cliente", Role::Customer));

    REQUIRE((window.currentScreen() == Screen::OrderList));
    REQUIRE((gateway.checkCalls == 1));

    window.findChild<QTableWidget*>(QStringLiteral("ordersTable"))->setCurrentCell(0, 0);
    window.findChild<QPushButton*>(QStringLiteral("detailButton"))->click();

    REQUIRE((window.currentScreen() == Screen::OrderDetail));
    REQUIRE((gateway.byIdCalls == 1));
    REQUIRE((gateway.lastSoId == 5));

    window.findChild<QPushButton*>(QStringLiteral("detailBackButton"))->click();

    REQUIRE((window.currentScreen() == Screen::OrderList));
    REQUIRE((gateway.checkCalls == 2));
}

/**
 * @test Valida o fluxo do gerente ao abrir detalhes a partir das OS recusadas e retornar à origem.
 * @details Autentica um @ref Role::Manager, navega para @ref Screen::RejectedOrders, abre
 * @ref Screen::OrderDetail para a OS selecionada em @c rejectedTable e confirma que o botão
 * @c detailBackButton retorna exatamente para @ref Screen::RejectedOrders.
 */
TEST_CASE("Janela: Gerente abre o detalhe a partir das recusadas e volta a elas",
          "[integration][gui][flow]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.checkResult = StubOrderGateway::Orders{makeOrder(5, "AAA1A11")};
    gateway.rejectedListResult = StubOrderGateway::Orders{makeOrder(9, "DDD4D44")};
    gateway.byIdResult = makeOrder(9, "DDD4D44");
    MainWindow window(QStringLiteral("Oficina Teste"));
    window.setOrderGateway(&gateway);
    window.setCurrentUser(User(1, "Gerente", Role::Manager));

    window.showScreen(Screen::RejectedOrders);
    REQUIRE((gateway.rejectedListCalls == 1));

    window.findChild<QTableWidget*>(QStringLiteral("rejectedTable"))->setCurrentCell(0, 0);
    window.findChild<QPushButton*>(QStringLiteral("rejectedDetailButton"))->click();
    REQUIRE((window.currentScreen() == Screen::OrderDetail));
    REQUIRE((gateway.lastSoId == 9));

    window.findChild<QPushButton*>(QStringLiteral("detailBackButton"))->click();
    REQUIRE((window.currentScreen() == Screen::RejectedOrders));
}

/**
 * @test Garante que um perfil sem permissão não acessa a tela de OS recusadas nem aciona o gateway.
 * @details Autentica um @ref Role::Mechanic, tenta abrir @ref Screen::RejectedOrders via
 * @ref MainWindow::showScreen e verifica que nenhuma consulta de recusadas é feita e a tela
 * permanece diferente de @ref Screen::RejectedOrders.
 */
TEST_CASE("Janela: perfil sem permissao nao alcanca as recusadas", "[integration][gui][flow]") {
    ensureApp();
    StubOrderGateway gateway;
    MainWindow window(QStringLiteral("Oficina Teste"));
    window.setOrderGateway(&gateway);
    window.setCurrentUser(User(7, "Carlos", Role::Mechanic));

    window.showScreen(Screen::RejectedOrders);

    REQUIRE((gateway.rejectedListCalls == 0));
    REQUIRE((window.currentScreen() != Screen::RejectedOrders));
}