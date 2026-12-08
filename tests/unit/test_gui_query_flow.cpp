/**
 * @file test_gui_query_flow.cpp
 * @brief Fluxo de consulta (lista, detalhe, recusadas) na janela principal com gateway dublê.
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

TEST_CASE("Janela: lista, detalhe e volta para a lista", "[gui][flow]") {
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

TEST_CASE("Janela: Gerente abre o detalhe a partir das recusadas e volta a elas", "[gui][flow]") {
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

TEST_CASE("Janela: perfil sem permissao nao alcanca as recusadas", "[gui][flow]") {
    ensureApp();
    StubOrderGateway gateway;
    MainWindow window(QStringLiteral("Oficina Teste"));
    window.setOrderGateway(&gateway);
    window.setCurrentUser(User(7, "Carlos", Role::Mechanic));

    window.showScreen(Screen::RejectedOrders);

    REQUIRE((gateway.rejectedListCalls == 0));
    REQUIRE((window.currentScreen() != Screen::RejectedOrders));
}
