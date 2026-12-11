/**
 * @file test_gui_pending_orders.cpp
 * @brief Testes unitários da tela de OS pendentes de orçamento (@ref mecanica360::gui::PendingOrdersScreen).
 * @details Executados sobre a plataforma Qt @c offscreen com gateway dublê (@ref StubOrderGateway),
 * validam a listagem de ordens pendentes, o tratamento de erros na consulta, a solicitação de envio
 * de orçamento e o fluxo completo de recusa por falta de estoque (com confirmação, cancelamento,
 * erro do serviço e ausência de seleção).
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

/**
 * @brief Seleciona uma linha específica na tabela @c ordersTable da tela.
 * @param screen Instância de @ref PendingOrdersScreen contendo a tabela.
 * @param row Índice baseado em zero da linha a ser selecionada.
 */
void selectRow(PendingOrdersScreen& screen, int row) {
    screen.findChild<QTableWidget*>(QStringLiteral("ordersTable"))->setCurrentCell(row, 0);
}

/**
 * @brief Simula um clique em um @c QPushButton filho da tela pelo seu @c objectName.
 * @param screen Instância de @ref PendingOrdersScreen contendo o botão.
 * @param objectName Nome do objeto Qt (@c objectName) do botão a ser acionado.
 */
void click(PendingOrdersScreen& screen, const char* objectName) {
    screen.findChild<QPushButton*>(QString::fromLatin1(objectName))->click();
}

}  // namespace

/**
 * @test Verifica o preenchimento da tabela com as ordens pendentes retornadas pelo gateway.
 * @details Aciona @ref PendingOrdersScreen::refresh e confirma a chamada de busca no gateway,
 * a atualização de @ref PendingOrdersScreen::orderCount, a contagem de linhas em @c ordersTable
 * e os dados exibidos de identificador e placa.
 */
TEST_CASE("OS pendentes: a lista mostra as ordens devolvidas pelo servico", "[unit][gui][pending]") {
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

/**
 * @test Valida o comportamento da tela quando o gateway retorna erro ao buscar OS pendentes.
 * @details Utiliza o retorno padrão de acesso negado de @ref StubOrderGateway e garante que
 * @ref ErrorPresenter::errorShown é emitido enquanto @ref PendingOrdersScreen::orderCount permanece zero.
 */
TEST_CASE("OS pendentes: erro do servico e mostrado e a lista fica vazia", "[unit][gui][pending]") {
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

/**
 * @test Verifica a emissão de @ref PendingOrdersScreen::budgetRequested ao acionar @c budgetButton.
 * @details Valida que sem linha selecionada nenhum sinal é emitido e que, com uma linha selecionada,
 * o sinal entrega a @ref ServiceOrder correspondente.
 */
TEST_CASE("OS pendentes: enviar orcamento entrega a OS selecionada", "[unit][gui][pending]") {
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

/**
 * @test Valida os cenários do fluxo de recusa de OS por falta de estoque via @c rejectButton.
 * @details Cobre quatro situações:
 * - Confirmação aceita com sucesso no gateway: chama o serviço, emite @ref PendingOrdersScreen::orderRejected e recarrega a lista.
 * - Confirmação recusada pelo usuário: não chama o serviço nem emite sinal.
 * - Erro retornado pelo serviço: exibe erro, não emite @ref PendingOrdersScreen::orderRejected e recarrega a lista.
 * - Nenhuma linha selecionada: não chama o serviço mesmo com confirmação habilitada.
 */
TEST_CASE("OS pendentes: recusa por falta de estoque", "[unit][gui][pending]") {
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