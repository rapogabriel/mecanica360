/**
 * @file test_gui_stockroom_flow.cpp
 * @brief Testes de integração do fluxo da janela principal (@ref mecanica360::gui::MainWindow)
 * com as telas reais de Mecânico e Almoxarife.
 * @details Executados sobre a plataforma Qt @c offscreen com gateway dublê (@ref StubOrderGateway),
 * validam o carregamento do formulário real de abertura de OS para o mecânico e o fluxo completo
 * do almoxarife entre @ref mecanica360::gui::Screen::PendingOrders e
 * @ref mecanica360::gui::Screen::SendBudget (envio com feedback e cancelamento).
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

/**
 * @test Verifica que a janela carrega o formulário real de abertura de OS para o perfil @ref Role::Mechanic.
 * @details Configura @ref StubOrderGateway na janela, autentica um mecânico e confirma que a tela
 * ativa é @ref Screen::OpenOrder contendo o botão real @c submitButton.
 */
TEST_CASE("Janela: com gateway o Mecanico recebe o formulario real", "[integration][gui][flow]") {
    ensureApp();
    StubOrderGateway gateway;
    MainWindow window(QStringLiteral("Oficina Teste"));
    window.setOrderGateway(&gateway);

    window.setCurrentUser(User(7, "Carlos", Role::Mechanic));

    REQUIRE((window.currentScreen() == Screen::OpenOrder));
    REQUIRE(window.findChild<QPushButton*>(QStringLiteral("submitButton")) != nullptr);
}

/**
 * @test Valida o fluxo completo do almoxarife: listar pendentes, enviar orçamento e retornar à lista.
 * @details Autentica um @ref Role::Stockroom, seleciona uma OS em @c ordersTable, navega para
 * @ref Screen::SendBudget e confirma o envio via @c sendButton. Verifica a chamada ao gateway,
 * o retorno automático para @ref Screen::PendingOrders, o recarregamento da lista e a mensagem
 * de confirmação na barra de status.
 */
TEST_CASE("Janela: Almoxarife lista, abre o orcamento e volta a lista apos enviar",
          "[integration][gui][flow]") {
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

/**
 * @test Valida o cancelamento na tela de orçamento retornando à lista de OS pendentes sem enviar dados.
 * @details Abre @ref Screen::SendBudget a partir de uma OS selecionada, aciona @c backButton e
 * confirma o retorno para @ref Screen::PendingOrders com @ref StubOrderGateway::sendBudgetCalls zerado.
 */
TEST_CASE("Janela: voltar do orcamento retorna a lista de pendentes", "[integration][gui][flow]") {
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