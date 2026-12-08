/**
 * @file test_gui_order_detail.cpp
 * @brief Testes do detalhe da OS e do histórico de estados (offscreen, gateway dublê).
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

TEST_CASE("Detalhe: OS sem orcamento mostra dados e historico vazio", "[gui][detail]") {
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

TEST_CASE("Detalhe: OS com orcamento mostra total e historico de transicoes", "[gui][detail]") {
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
    REQUIRE(text.contains(QStringLiteral("R$ 300.00")));
    REQUIRE(text.contains(QStringLiteral("Aguardando aceite do cliente")));
    auto* history = screen.findChild<QTableWidget*>(QStringLiteral("historyTable"));
    REQUIRE((history->rowCount() == 1));
    REQUIRE((history->item(0, 1)->text() == QStringLiteral("Aguardando orçamento")));
    REQUIRE((history->item(0, 2)->text() == QStringLiteral("Aguardando aceite do cliente")));
    REQUIRE((history->item(0, 3)->text() == QStringLiteral("3")));
}

TEST_CASE("Detalhe: erro do servico e mostrado e nada fica exibido", "[gui][detail]") {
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

TEST_CASE("Detalhe: voltar emite backRequested", "[gui][detail]") {
    ensureApp();
    StubOrderGateway gateway;
    ErrorPresenter errors(nullptr);
    OrderDetailScreen screen(gateway, errors);
    bool back = false;
    QObject::connect(&screen, &OrderDetailScreen::backRequested, &screen, [&back]() { back = true; });

    screen.findChild<QPushButton*>(QStringLiteral("detailBackButton"))->click();

    REQUIRE(back);
}
