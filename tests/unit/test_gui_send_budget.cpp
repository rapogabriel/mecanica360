/**
 * @file test_gui_send_budget.cpp
 * @brief Testes da tela de envio de orçamento (offscreen, gateway dublê).
 */

#include <catch2/catch_test_macros.hpp>

#include <QDoubleSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QString>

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

TEST_CASE("Orcamento: a OS escolhida pre-preenche mao de obra, prazo e total", "[gui][budget]") {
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

TEST_CASE("Orcamento: envio chega ao servico e emite budgetSent", "[gui][budget]") {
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

TEST_CASE("Orcamento: erro do servico e mostrado e nada e emitido", "[gui][budget]") {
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

TEST_CASE("Orcamento: sem OS escolhida o servico nao e chamado", "[gui][budget]") {
    ensureApp();
    StubOrderGateway gateway;
    ErrorPresenter errors(nullptr);
    SendBudgetScreen screen(gateway, errors);
    screen.setUser(User(3, "Ana", Role::Stockroom));

    screen.findChild<QPushButton*>(QStringLiteral("sendButton"))->click();

    REQUIRE((gateway.sendBudgetCalls == 0));
}

TEST_CASE("Orcamento: voltar emite cancelled", "[gui][budget]") {
    ensureApp();
    StubOrderGateway gateway;
    ErrorPresenter errors(nullptr);
    SendBudgetScreen screen(gateway, errors);
    bool cancelled = false;
    QObject::connect(&screen, &SendBudgetScreen::cancelled, &screen, [&cancelled]() { cancelled = true; });

    screen.findChild<QPushButton*>(QStringLiteral("backButton"))->click();

    REQUIRE(cancelled);
}

TEST_CASE("Orcamento: OS nao encontrada no envio mostra a mensagem correta", "[gui][budget]") {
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

TEST_CASE("Orcamento: enviar sem OS escolhida mostra OS nao encontrada sem chamar o servico", "[gui][budget]") {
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


#include "../../src/gui/DeadlineInput.h"
#include <QApplication>

TEST_CASE("Prazo: converte unidades para dias", "[gui][deadline]") {
    int argc = 1;
    char appName[] = "deadline-test";
    char* argv[] = {appName, nullptr};
    QApplication app(argc, argv);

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

TEST_CASE("Prazo: respeita limites e restaura unidade",
          "[gui][deadline]") {
    int argc = 1;
    char appName[] = "deadline-test";
    char* argv[] = {appName, nullptr};
    QApplication app(argc, argv);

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
