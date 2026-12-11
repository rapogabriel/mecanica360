/**
 * @file test_gui_send_budget.cpp
 * @brief Testes unitários da tela de envio de orçamento (@ref mecanica360::gui::SendBudgetScreen)
 * e dos utilitários de entrada de prazo (@c DeadlineInput.h).
 * @details Executados sobre a plataforma Qt @c offscreen com gateway dublê (@ref StubOrderGateway),
 * validam o pré-preenchimento e recálculo do total, envio de orçamento, tratamento de erros,
 * cancelamento e conversão/limites de unidades de prazo.
 */

#include <catch2/catch_test_macros.hpp>

#include <QDoubleSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QString>

#include "../../src/gui/DeadlineInput.h"
#include "../GuiTestApp.h"
#include "../OrderSamples.h"
#include "../StubOrderGateway.h"
#include "Types.h"
#include "ValueClasses.h"
#include "gui/ErrorMessages.h"
#include "gui/ErrorPresenter.h"
#include "gui/SendBudgetScreen.h"

using namespace mecanica360;
using mecanica360::gui::errorMessage;
using mecanica360::gui::ErrorPresenter;
using mecanica360::gui::SendBudgetScreen;

/**
 * @test Verifica o pré-preenchimento dos campos e a atualização dinâmica do valor total.
 * @details Ao definir uma OS via @ref SendBudgetScreen::setOrder, confirma os valores iniciais de
 * mão de obra, prazo e @c totalLabel, além do recálculo formatado (@c R$ 350,50) ao alterar o
 * valor das peças em @c partsValueEdit.
 */
TEST_CASE("Orcamento: a OS escolhida pre-preenche mao de obra, prazo e total", "[unit][gui][budget]") {
    ensureApp();
    StubOrderGateway gateway;
    ErrorPresenter errors(nullptr);
    SendBudgetScreen screen(gateway, errors);

    screen.setOrder(makeOrder(5, "AAA1A11"));

    REQUIRE((screen.orderId() == 5));
    REQUIRE((screen.findChild<QDoubleSpinBox*>(QStringLiteral("laborValueEdit"))->value() == 100.0));
    REQUIRE((screen.findChild<QSpinBox*>(QStringLiteral("deadlineEdit"))->value() == 3));
    REQUIRE((screen.findChild<QLabel*>(QStringLiteral("totalLabel"))->text() ==
             QStringLiteral("R$ 100,00")));

    screen.findChild<QDoubleSpinBox*>(QStringLiteral("partsValueEdit"))->setValue(250.5);
    REQUIRE((screen.findChild<QLabel*>(QStringLiteral("totalLabel"))->text() ==
             QStringLiteral("R$ 350,50")));
}

/**
 * @test Valida o envio bem-sucedido do orçamento ao gateway e a emissão de @ref SendBudgetScreen::budgetSent.
 * @details Preenche valor de peças e prazo, aciona @c sendButton e confirma que os dados de usuário,
 * identificador da OS e @ref Budget chegam corretamente ao @ref StubOrderGateway e que o sinal
 * @ref SendBudgetScreen::budgetSent emite o ID da OS.
 */
TEST_CASE("Orcamento: envio chega ao servico e emite budgetSent", "[unit][gui][budget]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.sendBudgetResult = std::expected<void, OrderError>{};
    ErrorPresenter errors(nullptr);
    SendBudgetScreen screen(gateway, errors);
    screen.setUser(User(3, "Ana", Role::Stockroom));
    screen.setOrder(makeOrder(5, "AAA1A11"));
    screen.findChild<QDoubleSpinBox*>(QStringLiteral("partsValueEdit"))->setValue(250.5);
    screen.findChild<QSpinBox*>(QStringLiteral("deadlineEdit"))->setValue(7);

    int sent = -1;
    QObject::connect(&screen, &SendBudgetScreen::budgetSent, &screen, [&sent](int id) { sent = id; });

    screen.findChild<QPushButton*>(QStringLiteral("sendButton"))->click();

    REQUIRE((gateway.sendBudgetCalls == 1));
    REQUIRE((gateway.lastSoId == 5));
    REQUIRE((gateway.lastUser->id() == 3));
    REQUIRE(gateway.lastBudget.has_value());
    REQUIRE((gateway.lastBudget->partsValue() == 250.5));
    REQUIRE((gateway.lastBudget->laborValue() == 100.0));
    REQUIRE((gateway.lastBudget->deadline() == 7));
    REQUIRE((sent == 5));
}

/**
 * @test Valida o tratamento de erro genérico retornado pelo serviço durante o envio do orçamento.
 * @details Quando @ref StubOrderGateway::sendBudgetResult retorna @ref OrderError::InvalidData,
 * confirma que @ref ErrorPresenter::errorShown é emitido, @ref SendBudgetScreen::budgetSent não
 * é disparado e a OS selecionada permanece ativa na tela.
 */
TEST_CASE("Orcamento: erro do servico e mostrado e nada e emitido", "[unit][gui][budget]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.sendBudgetResult = std::unexpected(OrderError::InvalidData);
    ErrorPresenter errors(nullptr);
    SendBudgetScreen screen(gateway, errors);
    screen.setUser(User(3, "Ana", Role::Stockroom));
    screen.setOrder(makeOrder(5, "AAA1A11"));

    QString shown;
    QObject::connect(&errors, &ErrorPresenter::errorShown, &errors,
                     [&shown](const QString& message) { shown = message; });
    bool sent = false;
    QObject::connect(&screen, &SendBudgetScreen::budgetSent, &screen, [&sent](int) { sent = true; });

    screen.findChild<QPushButton*>(QStringLiteral("sendButton"))->click();

    REQUIRE_FALSE(shown.isEmpty());
    REQUIRE_FALSE(sent);
    REQUIRE((screen.orderId() == 5));
}

/**
 * @test Garante que o gateway não é chamado quando não há OS associada à tela.
 */
TEST_CASE("Orcamento: sem OS escolhida o servico nao e chamado", "[unit][gui][budget]") {
    ensureApp();
    StubOrderGateway gateway;
    ErrorPresenter errors(nullptr);
    SendBudgetScreen screen(gateway, errors);
    screen.setUser(User(3, "Ana", Role::Stockroom));

    screen.findChild<QPushButton*>(QStringLiteral("sendButton"))->click();

    REQUIRE((gateway.sendBudgetCalls == 0));
}

/**
 * @test Verifica a emissão do sinal @ref SendBudgetScreen::cancelled ao acionar @c backButton.
 */
TEST_CASE("Orcamento: voltar emite cancelled", "[unit][gui][budget]") {
    ensureApp();
    StubOrderGateway gateway;
    ErrorPresenter errors(nullptr);
    SendBudgetScreen screen(gateway, errors);
    bool cancelled = false;
    QObject::connect(&screen, &SendBudgetScreen::cancelled, &screen, [&cancelled]() { cancelled = true; });

    screen.findChild<QPushButton*>(QStringLiteral("backButton"))->click();

    REQUIRE(cancelled);
}

/**
 * @test Verifica a mensagem específica exibida quando o gateway retorna @ref OrderError::ServiceOrderNotFound.
 * @details Confirma que o erro é apresentado exatamente uma vez com o texto de @ref errorMessage,
 * que @ref SendBudgetScreen::budgetSent não é emitido e que @ref SendBudgetScreen::orderId é mantido.
 */
TEST_CASE("Orcamento: OS nao encontrada no envio mostra a mensagem correta", "[unit][gui][budget]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.sendBudgetResult = std::unexpected(OrderError::ServiceOrderNotFound);
    ErrorPresenter errors(nullptr);
    SendBudgetScreen screen(gateway, errors);
    screen.setUser(User(3, "Ana", Role::Stockroom));
    screen.setOrder(makeOrder(5, "AAA1A11"));

    int shownCount = 0;
    QString shown;
    QObject::connect(&errors, &ErrorPresenter::errorShown, &errors,
                     [&shownCount, &shown](const QString& message) {
                         ++shownCount;
                         shown = message;
                     });
    bool sent = false;
    QObject::connect(&screen, &SendBudgetScreen::budgetSent, &screen, [&sent](int) { sent = true; });

    screen.findChild<QPushButton*>(QStringLiteral("sendButton"))->click();

    REQUIRE((gateway.sendBudgetCalls == 1));
    REQUIRE((gateway.lastSoId == 5));
    REQUIRE((shownCount == 1));
    REQUIRE((shown == errorMessage(OrderError::ServiceOrderNotFound)));
    REQUIRE_FALSE(sent);
    REQUIRE((screen.orderId() == 5));
}

/**
 * @test Verifica que tentar enviar orçamento sem OS definida exibe erro de OS não encontrada localmente.
 * @details Garante que @ref StubOrderGateway::sendBudgetCalls permanece zero, que @ref ErrorPresenter::errorShown
 * é disparado uma vez com a mensagem de @ref OrderError::ServiceOrderNotFound e que @ref SendBudgetScreen::orderId
 * permanece vazio.
 */
TEST_CASE("Orcamento: enviar sem OS escolhida mostra OS nao encontrada sem chamar o servico",
          "[unit][gui][budget]") {
    ensureApp();
    StubOrderGateway gateway;
    ErrorPresenter errors(nullptr);
    SendBudgetScreen screen(gateway, errors);
    screen.setUser(User(3, "Ana", Role::Stockroom));

    int shownCount = 0;
    QString shown;
    QObject::connect(&errors, &ErrorPresenter::errorShown, &errors,
                     [&shownCount, &shown](const QString& message) {
                         ++shownCount;
                         shown = message;
                     });
    bool sent = false;
    QObject::connect(&screen, &SendBudgetScreen::budgetSent, &screen, [&sent](int) { sent = true; });

    screen.findChild<QPushButton*>(QStringLiteral("sendButton"))->click();

    REQUIRE((gateway.sendBudgetCalls == 0));
    REQUIRE((shownCount == 1));
    REQUIRE((shown == errorMessage(OrderError::ServiceOrderNotFound)));
    REQUIRE_FALSE(sent);
    REQUIRE_FALSE(screen.orderId().has_value());
}

/**
 * @test Valida a conversão de diferentes unidades de prazo (horas, dias, semanas, meses e anos) para dias.
 * @details Configura o seletor via @ref mecanica360::gui::configureDeadline e testa os fatores
 * de conversão em @ref mecanica360::gui::deadlineInDays, incluindo arredondamento de horas para dias.
 */
TEST_CASE("Prazo: converte unidades para dias", "[unit][gui][deadline]") {
    ensureApp();

    QWidget parent;
    auto* layout = new QHBoxLayout(&parent);
    auto* amount = new QSpinBox(&parent);

    amount->setRange(0, 3650);

    auto* unit = mecanica360::gui::configureDeadline(
        amount, layout, &parent);

    const auto check = [&](int factor, int quantity, int expected) {
        unit->setCurrentIndex(unit->findData(factor));
        amount->setValue(quantity);

        REQUIRE(mecanica360::gui::deadlineInDays(
            amount, &parent) == expected);
    };

    check(0, 0, 0);
    check(0, 12, 1);
    check(0, 24, 1);
    check(0, 36, 2);
    check(1, 5, 5);
    check(7, 2, 14);
    check(30, 3, 90);
    check(365, 1, 365);
}

/**
 * @test Verifica o ajuste dinâmico do limite máximo do @c QSpinBox e a restauração da unidade padrão.
 * @details Seleciona a unidade de anos (fator 365), valida que o máximo do campo reduz para 10
 * (totalizando 3650 dias) e confirma que @ref mecanica360::gui::resetDeadlineUnit restaura o fator
 * para dias (1) e o limite máximo para 3650.
 */
TEST_CASE("Prazo: respeita limites e restaura unidade", "[unit][gui][deadline]") {
    ensureApp();

    QWidget parent;
    auto* layout = new QHBoxLayout(&parent);
    auto* amount = new QSpinBox(&parent);

    amount->setRange(0, 3650);

    auto* unit = mecanica360::gui::configureDeadline(
        amount, layout, &parent);

    unit->setCurrentIndex(unit->findData(365));
    REQUIRE(amount->maximum() == 10);

    amount->setValue(10);
    REQUIRE(mecanica360::gui::deadlineInDays(
        amount, &parent) == 3650);

    mecanica360::gui::resetDeadlineUnit(&parent);

    REQUIRE(unit->currentData().toInt() == 1);
    REQUIRE(amount->maximum() == 3650);
}