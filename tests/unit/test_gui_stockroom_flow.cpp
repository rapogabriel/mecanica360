/**
 * @file test_gui_stockroom_flow.cpp
 * @brief Fluxo da janela principal com as telas reais de Mecanico e Almoxarife (gateway duble).
 */

#include <catch2/catch_test_macros.hpp>

#include <QPushButton>
#include <QStatusBar>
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

TEST_CASE("Janela: com gateway o Mecanico recebe o formulario real", "[gui][flow]") {
    ensureApp();
    StubOrderGateway gateway;
    MainWindow window(QStringLiteral("Oficina Teste"));
    window.setOrderGateway(&gateway);

    window.setCurrentUser(User(7, "Carlos", Role::Mechanic));

    REQUIRE((window.currentScreen() == Screen::OpenOrder));
    REQUIRE(window.findChild<QPushButton*>(QStringLiteral("submitButton")) != nullptr);
}

TEST_CASE("Janela: Almoxarife lista, abre o orcamento e volta a lista apos enviar", "[gui][flow]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.searchResult = StubOrderGateway::Orders{makeOrder(5, "AAA1A11")};
    MainWindow window(QStringLiteral("Oficina Teste"));
    window.setOrderGateway(&gateway);

    window.setCurrentUser(User(3, "Ana", Role::Stockroom));

    REQUIRE((window.currentScreen() == Screen::PendingOrders));
    REQUIRE((gateway.searchCalls == 1));

    window.findChild<QTableWidget*>(QStringLiteral("ordersTable"))->setCurrentCell(0, 0);
    window.findChild<QPushButton*>(QStringLiteral("budgetButton"))->click();
    REQUIRE((window.currentScreen() == Screen::SendBudget));

    gateway.sendBudgetResult = std::expected<void, OrderError>{};
    window.findChild<QPushButton*>(QStringLiteral("sendButton"))->click();

    REQUIRE((gateway.sendBudgetCalls == 1));
    REQUIRE((gateway.lastSoId == 5));
    REQUIRE((window.currentScreen() == Screen::PendingOrders));
    REQUIRE((gateway.searchCalls == 2));
    REQUIRE((window.statusBar()->currentMessage() ==
             QStringLiteral("Orçamento da OS #5 enviado com sucesso.")));
}

TEST_CASE("Janela: voltar do orcamento retorna a lista de pendentes", "[gui][flow]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.searchResult = StubOrderGateway::Orders{makeOrder(5, "AAA1A11")};
    MainWindow window(QStringLiteral("Oficina Teste"));
    window.setOrderGateway(&gateway);
    window.setCurrentUser(User(3, "Ana", Role::Stockroom));
    window.findChild<QTableWidget*>(QStringLiteral("ordersTable"))->setCurrentCell(0, 0);
    window.findChild<QPushButton*>(QStringLiteral("budgetButton"))->click();

    window.findChild<QPushButton*>(QStringLiteral("backButton"))->click();

    REQUIRE((window.currentScreen() == Screen::PendingOrders));
    REQUIRE((gateway.sendBudgetCalls == 0));
}
