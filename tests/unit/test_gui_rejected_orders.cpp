/**
 * @file test_gui_rejected_orders.cpp
 * @brief Testes da listagem de OS recusadas por falta de estoque (offscreen, gateway dublê).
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

TEST_CASE("Recusadas: o Gerente ve as ordens devolvidas pelo servico", "[gui][rejected]") {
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

TEST_CASE("Recusadas: outro perfil recebe o erro do servico", "[gui][rejected]") {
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

TEST_CASE("Recusadas: pedir detalhe emite a OS selecionada", "[gui][rejected]") {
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
