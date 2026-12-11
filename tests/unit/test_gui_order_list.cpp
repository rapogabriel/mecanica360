/**
 * @file test_gui_order_list.cpp
 * @brief Testes unitários da tela de listagem de OS (@ref mecanica360::gui::OrderListScreen).
 * @details Executados sobre a plataforma Qt @c offscreen com gateway dublê (@ref StubOrderGateway),
 * validam o preenchimento da tabela de ordens de serviço com estados em português, o tratamento de
 * erros retornados pelo serviço e a emissão do sinal de solicitação de detalhes conforme a seleção.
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
#include "gui/ErrorPresenter.h"
#include "gui/OrderListScreen.h"

using namespace mecanica360;
using mecanica360::gui::ErrorPresenter;
using mecanica360::gui::OrderListScreen;

/**
 * @test Verifica o carregamento das ordens de serviço na tabela com os estados traduzidos.
 * @details Aciona @ref OrderListScreen::refresh e confirma a chamada ao gateway com o usuário ativo,
 * a atualização de @ref OrderListScreen::orderCount, a quantidade de linhas em @c ordersTable,
 * o identificador exibido e a tradução do estado inicial para português.
 */
TEST_CASE("Listagem: mostra as ordens devolvidas pelo servico com o estado em portugues",
          "[unit][gui][list]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.checkResult = StubOrderGateway::Orders{makeOrder(5, "AAA1A11"), makeOrder(6, "BBB2B22")};
    ErrorPresenter errors(nullptr);
    OrderListScreen screen(gateway, errors);
    screen.setUser(User(7, "Carlos", Role::Mechanic));

    screen.refresh();

    REQUIRE((gateway.checkCalls == 1));
    REQUIRE((gateway.lastUser->id() == 7));
    REQUIRE((screen.orderCount() == 2));
    auto* table = screen.findChild<QTableWidget*>(QStringLiteral("ordersTable"));
    REQUIRE((table->rowCount() == 2));
    REQUIRE((table->item(1, 0)->text() == QStringLiteral("6")));
    REQUIRE((table->item(0, 3)->text() == QStringLiteral("Aguardando orçamento")));
}

/**
 * @test Valida o comportamento da tela quando o gateway retorna erro na listagem.
 * @details Utiliza o retorno padrão de acesso negado de @ref StubOrderGateway e garante que
 * @ref ErrorPresenter::errorShown é emitido enquanto @ref OrderListScreen::orderCount permanece zero.
 */
TEST_CASE("Listagem: erro do servico e mostrado e a lista fica vazia", "[unit][gui][list]") {
    ensureApp();
    StubOrderGateway gateway;  // padrao: acesso negado
    ErrorPresenter errors(nullptr);
    OrderListScreen screen(gateway, errors);
    screen.setUser(User(3, "Ana", Role::Stockroom));
    QString shown;
    QObject::connect(&errors, &ErrorPresenter::errorShown, &errors,
                     [&shown](const QString& message) { shown = message; });

    screen.refresh();

    REQUIRE_FALSE(shown.isEmpty());
    REQUIRE((screen.orderCount() == 0));
}

/**
 * @test Verifica a emissão de @ref OrderListScreen::detailRequested ao acionar @c detailButton.
 * @details Testa dois cenários após carregar a lista:
 * - Sem linha selecionada em @c ordersTable, nenhum sinal é emitido.
 * - Com uma linha selecionada, o sinal emite o identificador da OS correspondente.
 */
TEST_CASE("Listagem: pedir detalhe emite o identificador da OS selecionada", "[unit][gui][list]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.checkResult = StubOrderGateway::Orders{makeOrder(5, "AAA1A11"), makeOrder(6, "BBB2B22")};
    ErrorPresenter errors(nullptr);
    OrderListScreen screen(gateway, errors);
    screen.setUser(User(7, "Carlos", Role::Mechanic));
    screen.refresh();

    int requested = -1;
    QObject::connect(&screen, &OrderListScreen::detailRequested, &screen,
                     [&requested](int id) { requested = id; });

    SECTION("sem selecao nada e emitido") {
        screen.findChild<QPushButton*>(QStringLiteral("detailButton"))->click();
        REQUIRE((requested == -1));
    }

    SECTION("com selecao emite a OS escolhida") {
        screen.findChild<QTableWidget*>(QStringLiteral("ordersTable"))->setCurrentCell(1, 0);
        screen.findChild<QPushButton*>(QStringLiteral("detailButton"))->click();
        REQUIRE((requested == 6));
    }
}