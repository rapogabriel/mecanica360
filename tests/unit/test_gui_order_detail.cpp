/**
 * @file test_gui_order_detail.cpp
 * @brief Testes unitários da tela de detalhes da OS (@ref mecanica360::gui::OrderDetailScreen).
 * @details Executados sobre a plataforma Qt @c offscreen com gateway dublê (@ref StubOrderGateway),
 * validam a exibição de dados de uma OS com e sem orçamento, a tabela de histórico de transições,
 * o tratamento de erros na busca e o sinal de retorno da tela.
 */

#include <catch2/catch_test_macros.hpp>

#include <QLabel>
#include <QPushButton>
#include <QString>
#include <QTableWidget>

#include "../GuiTestApp.h"
#include "../OrderSamples.h"
#include "../StubOrderGateway.h"
#include "Types.h"
#include "ValueClasses.h"
#include "gui/ErrorPresenter.h"
#include "gui/OrderDetailScreen.h"

using namespace mecanica360;
using mecanica360::gui::ErrorPresenter;
using mecanica360::gui::OrderDetailScreen;

/**
 * @test Verifica a exibição de uma OS sem orçamento e sem histórico de transições.
 * @details Aciona @ref OrderDetailScreen::showOrder e confirma a chamada ao gateway, a atualização
 * de @ref OrderDetailScreen::orderId, a presença de placa, diagnóstico, estado inicial e indicação
 * de orçamento ainda não enviado em @c detailText, além de @c historyTable vazia.
 */
TEST_CASE("Detalhe: OS sem orcamento mostra dados e historico vazio", "[unit][gui][detail]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.byIdResult = makeOrder(5, "AAA1A11");
    ErrorPresenter errors(nullptr);
    OrderDetailScreen screen(gateway, errors);
    screen.setUser(User(7, "Carlos", Role::Mechanic));

    screen.showOrder(5);

    REQUIRE((gateway.byIdCalls == 1));
    REQUIRE((gateway.lastSoId == 5));
    REQUIRE((screen.orderId() == 5));
    const QString text = screen.findChild<QLabel*>(QStringLiteral("detailText"))->text();
    REQUIRE(text.contains(QStringLiteral("AAA1A11")));
    REQUIRE(text.contains(QStringLiteral("Freio com ruído")));
    REQUIRE(text.contains(QStringLiteral("Aguardando orçamento")));
    REQUIRE(text.contains(QStringLiteral("ainda não enviado")));
    REQUIRE((screen.findChild<QTableWidget*>(QStringLiteral("historyTable"))->rowCount() == 0));
}

/**
 * @test Verifica a exibição do valor total do orçamento e do histórico de transições de estado.
 * @details Configura uma @ref ServiceOrder com orçamento anexado e uma transição para
 * @ref OrderStatus::PendingAcceptance, confirmando a formatação monetária (@c R$ 300,00),
 * o estado atual em @c detailText e o preenchimento correto das colunas de @c historyTable.
 */
TEST_CASE("Detalhe: OS com orcamento mostra total e historico de transicoes", "[unit][gui][detail]") {
    ensureApp();
    ServiceOrder order = makeOrder(8, "CCC3C33");
    order.attachBudget(Budget(200.0, 100.0, 5));
    order.transition(OrderStatus::PendingAcceptance, 3);
    StubOrderGateway gateway;
    gateway.byIdResult = order;
    ErrorPresenter errors(nullptr);
    OrderDetailScreen screen(gateway, errors);
    screen.setUser(User(1, "Gerente", Role::Manager));

    screen.showOrder(8);

    const QString text = screen.findChild<QLabel*>(QStringLiteral("detailText"))->text();
    REQUIRE(text.contains(QStringLiteral("R$ 300,00")));
    REQUIRE(text.contains(QStringLiteral("Aguardando aceite do cliente")));
    auto* history = screen.findChild<QTableWidget*>(QStringLiteral("historyTable"));
    REQUIRE((history->rowCount() == 1));
    REQUIRE((history->item(0, 1)->text() == QStringLiteral("Aguardando orçamento")));
    REQUIRE((history->item(0, 2)->text() == QStringLiteral("Aguardando aceite do cliente")));
    REQUIRE((history->item(0, 3)->text() == QStringLiteral("3")));
}

/**
 * @test Valida o tratamento de erro retornado pelo gateway ao consultar uma OS.
 * @details Quando @ref StubOrderGateway::byIdResult retorna @ref OrderError::ServiceOrderNotFound,
 * garante que @ref ErrorPresenter::errorShown é emitido, @ref OrderDetailScreen::orderId permanece
 * vazio e @c detailText não exibe dados residuais.
 */
TEST_CASE("Detalhe: erro do servico e mostrado e nada fica exibido", "[unit][gui][detail]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.byIdResult = std::unexpected(OrderError::ServiceOrderNotFound);
    ErrorPresenter errors(nullptr);
    OrderDetailScreen screen(gateway, errors);
    screen.setUser(User(7, "Carlos", Role::Mechanic));
    QString shown;
    QObject::connect(&errors, &ErrorPresenter::errorShown, &errors,
                     [&shown](const QString& message) { shown = message; });

    screen.showOrder(99);

    REQUIRE_FALSE(shown.isEmpty());
    REQUIRE_FALSE(screen.orderId().has_value());
    REQUIRE(screen.findChild<QLabel*>(QStringLiteral("detailText"))->text().isEmpty());
}

/**
 * @test Verifica a emissão do sinal @ref OrderDetailScreen::backRequested ao acionar o botão voltar.
 */
TEST_CASE("Detalhe: voltar emite backRequested", "[unit][gui][detail]") {
    ensureApp();
    StubOrderGateway gateway;
    ErrorPresenter errors(nullptr);
    OrderDetailScreen screen(gateway, errors);
    bool back = false;
    QObject::connect(&screen, &OrderDetailScreen::backRequested, &screen, [&back]() { back = true; });

    screen.findChild<QPushButton*>(QStringLiteral("detailBackButton"))->click();

    REQUIRE(back);
}