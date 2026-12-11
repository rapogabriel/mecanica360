/**
 * @file test_gui_rejected_orders.cpp
 * @brief Testes unitários da tela de OS recusadas por falta de estoque (@ref mecanica360::gui::RejectedOrdersScreen).
 * @details Executados sobre a plataforma Qt @c offscreen com gateway dublê (@ref StubOrderGateway),
 * validam o carregamento das ordens recusadas para o gerente, o tratamento de erro de acesso para
 * outros perfis e a emissão do sinal de solicitação de detalhes da OS selecionada.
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
#include "gui/RejectedOrdersScreen.h"

using namespace mecanica360;
using mecanica360::gui::ErrorPresenter;
using mecanica360::gui::RejectedOrdersScreen;

/**
 * @test Verifica o preenchimento da tabela de OS recusadas para o perfil @ref Role::Manager.
 * @details Aciona @ref RejectedOrdersScreen::refresh e confirma a chamada ao gateway, a contagem
 * em @ref RejectedOrdersScreen::orderCount e os valores de identificador e placa em @c rejectedTable.
 */
TEST_CASE("Recusadas: o Gerente ve as ordens devolvidas pelo servico", "[unit][gui][rejected]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.rejectedListResult = StubOrderGateway::Orders{makeOrder(9, "DDD4D44")};
    ErrorPresenter errors(nullptr);
    RejectedOrdersScreen screen(gateway, errors);
    screen.setUser(User(1, "Gerente", Role::Manager));

    screen.refresh();

    REQUIRE((gateway.rejectedListCalls == 1));
    REQUIRE((screen.orderCount() == 1));
    auto* table = screen.findChild<QTableWidget*>(QStringLiteral("rejectedTable"));
    REQUIRE((table->item(0, 0)->text() == QStringLiteral("9")));
    REQUIRE((table->item(0, 1)->text() == QStringLiteral("DDD4D44")));
}

/**
 * @test Valida o tratamento de erro quando um perfil sem permissão tenta listar OS recusadas.
 * @details Utiliza o retorno padrão de acesso negado de @ref StubOrderGateway com um usuário
 * @ref Role::Mechanic, garantindo que @ref ErrorPresenter::errorShown é emitido e que
 * @ref RejectedOrdersScreen::orderCount permanece zero.
 */
TEST_CASE("Recusadas: outro perfil recebe o erro do servico", "[unit][gui][rejected]") {
    ensureApp();
    StubOrderGateway gateway;  // padrao: acesso negado
    ErrorPresenter errors(nullptr);
    RejectedOrdersScreen screen(gateway, errors);
    screen.setUser(User(7, "Carlos", Role::Mechanic));
    QString shown;
    QObject::connect(&errors, &ErrorPresenter::errorShown, &errors,
                     [&shown](const QString& message) { shown = message; });

    screen.refresh();

    REQUIRE_FALSE(shown.isEmpty());
    REQUIRE((screen.orderCount() == 0));
}

/**
 * @test Verifica a emissão de @ref RejectedOrdersScreen::detailRequested para a OS selecionada.
 * @details Seleciona a primeira linha em @c rejectedTable, aciona @c rejectedDetailButton e
 * confirma que o sinal emite o identificador da OS correspondente.
 */
TEST_CASE("Recusadas: pedir detalhe emite a OS selecionada", "[unit][gui][rejected]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.rejectedListResult = StubOrderGateway::Orders{makeOrder(9, "DDD4D44")};
    ErrorPresenter errors(nullptr);
    RejectedOrdersScreen screen(gateway, errors);
    screen.setUser(User(1, "Gerente", Role::Manager));
    screen.refresh();
    int requested = -1;
    QObject::connect(&screen, &RejectedOrdersScreen::detailRequested, &screen,
                     [&requested](int id) { requested = id; });

    screen.findChild<QTableWidget*>(QStringLiteral("rejectedTable"))->setCurrentCell(0, 0);
    screen.findChild<QPushButton*>(QStringLiteral("rejectedDetailButton"))->click();

    REQUIRE((requested == 9));
}