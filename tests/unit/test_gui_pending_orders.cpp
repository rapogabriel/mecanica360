/**
 * @file test_gui_pending_orders.cpp
 * @brief Testes da lista de OS pendentes e da recusa por falta de estoque (offscreen, dublê).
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
#include "gui/PendingOrdersScreen.h"

using namespace mecanica360;
using mecanica360::gui::ErrorPresenter;
using mecanica360::gui::PendingOrdersScreen;

namespace {

void selectRow(PendingOrdersScreen& screen, int row) {
    screen.findChild<QTableWidget*>(QStringLiteral("ordersTable"))->setCurrentCell(row, 0);
}

void click(PendingOrdersScreen& screen, const char* objectName) {
    screen.findChild<QPushButton*>(QString::fromLatin1(objectName))->click();
}

}  // namespace

TEST_CASE("OS pendentes: a lista mostra as ordens devolvidas pelo servico", "[gui][pending]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.searchResult = StubOrderGateway::Orders{makeOrder(5, "AAA1A11"), makeOrder(6, "BBB2B22")};
    ErrorPresenter errors(nullptr);
    PendingOrdersScreen screen(gateway, errors);
    screen.setUser(User(3, "Ana", Role::Stockroom));

    screen.refresh();

    REQUIRE((gateway.searchCalls == 1));
    REQUIRE((screen.orderCount() == 2));
    auto* table = screen.findChild<QTableWidget*>(QStringLiteral("ordersTable"));
    REQUIRE((table->rowCount() == 2));
    REQUIRE((table->item(0, 0)->text() == QStringLiteral("5")));
    REQUIRE((table->item(1, 1)->text() == QStringLiteral("BBB2B22")));
}

TEST_CASE("OS pendentes: erro do servico e mostrado e a lista fica vazia", "[gui][pending]") {
    ensureApp();
    StubOrderGateway gateway;  // padrao: acesso negado
    ErrorPresenter errors(nullptr);
    PendingOrdersScreen screen(gateway, errors);
    screen.setUser(User(7, "Carlos", Role::Mechanic));
    QString shown;
    QObject::connect(&errors, &ErrorPresenter::errorShown, &errors,
                     [&shown](const QString& message) { shown = message; });

    screen.refresh();

    REQUIRE_FALSE(shown.isEmpty());
    REQUIRE((screen.orderCount() == 0));
}

TEST_CASE("OS pendentes: enviar orcamento entrega a OS selecionada", "[gui][pending]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.searchResult = StubOrderGateway::Orders{makeOrder(5, "AAA1A11"), makeOrder(6, "BBB2B22")};
    ErrorPresenter errors(nullptr);
    PendingOrdersScreen screen(gateway, errors);
    screen.setUser(User(3, "Ana", Role::Stockroom));
    screen.refresh();

    int requested = -1;
    QObject::connect(&screen, &PendingOrdersScreen::budgetRequested, &screen,
                     [&requested](const ServiceOrder& order) { requested = order.id(); });

    SECTION("sem selecao nada e emitido") {
        click(screen, "budgetButton");
        REQUIRE((requested == -1));
    }

    SECTION("com selecao emite a OS escolhida") {
        selectRow(screen, 1);
        click(screen, "budgetButton");
        REQUIRE((requested == 6));
    }
}

TEST_CASE("OS pendentes: recusa por falta de estoque", "[gui][pending]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.searchResult = StubOrderGateway::Orders{makeOrder(5, "AAA1A11"), makeOrder(6, "BBB2B22")};
    ErrorPresenter errors(nullptr);
    PendingOrdersScreen screen(gateway, errors);
    screen.setUser(User(3, "Ana", Role::Stockroom));
    screen.refresh();
    selectRow(screen, 0);

    int rejected = -1;
    QObject::connect(&screen, &PendingOrdersScreen::orderRejected, &screen,
                     [&rejected](int id) { rejected = id; });
    QString shown;
    QObject::connect(&errors, &ErrorPresenter::errorShown, &errors,
                     [&shown](const QString& message) { shown = message; });

    SECTION("confirmada: chama o servico, emite e recarrega a lista") {
        screen.setConfirmation([](const QString&) { return true; });
        gateway.rejectResult = std::expected<void, OrderError>{};

        click(screen, "rejectButton");

        REQUIRE((gateway.rejectCalls == 1));
        REQUIRE((gateway.lastSoId == 5));
        REQUIRE((rejected == 5));
        REQUIRE((gateway.searchCalls == 2));
    }

    SECTION("nao confirmada: o servico nao e chamado") {
        screen.setConfirmation([](const QString&) { return false; });

        click(screen, "rejectButton");

        REQUIRE((gateway.rejectCalls == 0));
        REQUIRE((rejected == -1));
    }

    SECTION("erro do servico e mostrado e nada e emitido") {
        screen.setConfirmation([](const QString&) { return true; });
        gateway.rejectResult = std::unexpected(OrderError::InvalidTransition);

        click(screen, "rejectButton");

        REQUIRE((gateway.rejectCalls == 1));
        REQUIRE_FALSE(shown.isEmpty());
        REQUIRE((rejected == -1));
        REQUIRE((gateway.searchCalls == 2));  // a lista foi recarregada após o erro
        REQUIRE((screen.orderCount() == 2));
    }

    SECTION("sem selecao o servico nao e chamado") {
        screen.setConfirmation([](const QString&) { return true; });
        auto* table = screen.findChild<QTableWidget*>(QStringLiteral("ordersTable"));
        table->setCurrentCell(-1, -1);

        click(screen, "rejectButton");

        REQUIRE((gateway.rejectCalls == 0));
    }
}
