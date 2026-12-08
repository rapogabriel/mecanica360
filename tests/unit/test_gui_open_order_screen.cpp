/**
 * @file test_gui_open_order_screen.cpp
 * @brief Testes do formulário de abertura de OS (plataforma Qt offscreen, gateway dublê).
 */

#include <catch2/catch_test_macros.hpp>

#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QString>
#include <QTableWidget>

#include "../GuiTestApp.h"
#include "../StubOrderGateway.h"
#include "Types.h"
#include "ValueClasses.h"
#include "gui/ErrorPresenter.h"
#include "gui/OpenOrderScreen.h"

using namespace mecanica360;
using mecanica360::gui::ErrorPresenter;
using mecanica360::gui::OpenOrderScreen;

namespace {

/// Preenche o formulário com dados completos e uma peça.
void fillForm(OpenOrderScreen& screen) {
    screen.findChild<QSpinBox*>(QStringLiteral("clientIdEdit"))->setValue(42);
    screen.findChild<QLineEdit*>(QStringLiteral("plateEdit"))->setText(QStringLiteral(" ABC1D23 "));
    screen.findChild<QLineEdit*>(QStringLiteral("modelEdit"))->setText(QStringLiteral("Fiat Uno"));
    screen.findChild<QSpinBox*>(QStringLiteral("yearEdit"))->setValue(2015);
    screen.findChild<QPlainTextEdit*>(QStringLiteral("diagnosisEdit"))
        ->setPlainText(QStringLiteral("Freio com ruído"));
    screen.findChild<QDoubleSpinBox*>(QStringLiteral("laborEdit"))->setValue(150.5);
    screen.findChild<QSpinBox*>(QStringLiteral("deadlineEdit"))->setValue(3);
    screen.addPartRow(QStringLiteral("Pastilha de freio"), 2);
}

}  // namespace

TEST_CASE("Abrir OS: sem usuario o servico nao e chamado", "[gui][open-order]") {
    ensureApp();
    StubOrderGateway gateway;
    ErrorPresenter errors(nullptr);
    OpenOrderScreen screen(gateway, errors);

    QString shown;
    QObject::connect(&errors, &ErrorPresenter::errorShown, &errors,
                     [&shown](const QString& message) { shown = message; });

    screen.findChild<QPushButton*>(QStringLiteral("submitButton"))->click();

    REQUIRE((gateway.openCalls == 0));
    REQUIRE_FALSE(shown.isEmpty());
}

TEST_CASE("Abrir OS: os dados do formulario chegam ao servico", "[gui][open-order]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.openResult = 15;
    ErrorPresenter errors(nullptr);
    OpenOrderScreen screen(gateway, errors);
    screen.setUser(User(7, "Carlos", Role::Mechanic));
    fillForm(screen);

    screen.findChild<QPushButton*>(QStringLiteral("submitButton"))->click();

    REQUIRE((gateway.openCalls == 1));
    REQUIRE(gateway.lastUser.has_value());
    REQUIRE((gateway.lastUser->id() == 7));
    REQUIRE((gateway.lastData.clientId == 42));
    REQUIRE((gateway.lastData.vehicle.plate() == "ABC1D23"));
    REQUIRE((gateway.lastData.vehicle.model() == "Fiat Uno"));
    REQUIRE((gateway.lastData.vehicle.year() == 2015));
    REQUIRE((gateway.lastData.diagnosis == "Freio com ruído"));
    REQUIRE((gateway.lastData.parts.size() == 1U));
    REQUIRE((gateway.lastData.parts[0].description() == "Pastilha de freio"));
    REQUIRE((gateway.lastData.parts[0].quantity() == 2));
    REQUIRE((gateway.lastData.labor == 150.5));
    REQUIRE((gateway.lastData.deadline == 3));
}

TEST_CASE("Abrir OS: sucesso emite o identificador e limpa o formulario", "[gui][open-order]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.openResult = 15;
    ErrorPresenter errors(nullptr);
    OpenOrderScreen screen(gateway, errors);
    screen.setUser(User(7, "Carlos", Role::Mechanic));
    fillForm(screen);

    int openedId = -1;
    QObject::connect(&screen, &OpenOrderScreen::orderOpened, &screen,
                     [&openedId](int id) { openedId = id; });

    screen.findChild<QPushButton*>(QStringLiteral("submitButton"))->click();

    REQUIRE((openedId == 15));
    REQUIRE(screen.findChild<QLineEdit*>(QStringLiteral("plateEdit"))->text().isEmpty());
    REQUIRE(screen.findChild<QTableWidget*>(QStringLiteral("partsTable"))->rowCount() == 0);
    REQUIRE((screen.findChild<QSpinBox*>(QStringLiteral("clientIdEdit"))->value() == 0));
}

TEST_CASE("Abrir OS: erro do servico e mostrado e o formulario e mantido", "[gui][open-order]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.openResult = std::unexpected(OrderError::InvalidData);
    ErrorPresenter errors(nullptr);
    OpenOrderScreen screen(gateway, errors);
    screen.setUser(User(7, "Carlos", Role::Mechanic));
    fillForm(screen);

    QString shown;
    QObject::connect(&errors, &ErrorPresenter::errorShown, &errors,
                     [&shown](const QString& message) { shown = message; });
    bool opened = false;
    QObject::connect(&screen, &OpenOrderScreen::orderOpened, &screen,
                     [&opened](int) { opened = true; });

    screen.findChild<QPushButton*>(QStringLiteral("submitButton"))->click();

    REQUIRE((shown == QStringLiteral("Os dados informados são inválidos ou estão incompletos.")));
    REQUIRE_FALSE(opened);
    REQUIRE((screen.findChild<QLineEdit*>(QStringLiteral("modelEdit"))->text() ==
             QStringLiteral("Fiat Uno")));
    REQUIRE(screen.findChild<QTableWidget*>(QStringLiteral("partsTable"))->rowCount() == 1);
}

TEST_CASE("Abrir OS: linhas de peca sem descricao sao ignoradas e pecas podem ser removidas",
          "[gui][open-order]") {
    ensureApp();
    StubOrderGateway gateway;
    ErrorPresenter errors(nullptr);
    OpenOrderScreen screen(gateway, errors);

    screen.addPartRow(QStringLiteral("   "), 3);
    screen.addPartRow(QStringLiteral("Filtro de óleo"), 1);
    REQUIRE((screen.collect().parts.size() == 1U));

    auto* table = screen.findChild<QTableWidget*>(QStringLiteral("partsTable"));
    table->setCurrentCell(1, 0);
    screen.findChild<QPushButton*>(QStringLiteral("removePartButton"))->click();
    REQUIRE(table->rowCount() == 1);
    REQUIRE((screen.collect().parts.empty()));
}

TEST_CASE("Abrir OS: campo obrigatorio vazio mostra InvalidData sem chamar o servico",
          "[gui][open-order]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.openResult = 15;
    ErrorPresenter errors(nullptr);
    OpenOrderScreen screen(gateway, errors);
    screen.setUser(User(7, "Carlos", Role::Mechanic));
    fillForm(screen);
    QString shown;
    QObject::connect(&errors, &ErrorPresenter::errorShown, &errors,
                     [&shown](const QString& message) { shown = message; });

    SECTION("codigo do cliente zerado") {
        screen.findChild<QSpinBox*>(QStringLiteral("clientIdEdit"))->setValue(0);
    }
    SECTION("placa so com espacos") {
        screen.findChild<QLineEdit*>(QStringLiteral("plateEdit"))->setText(QStringLiteral("   "));
    }
    SECTION("modelo vazio") {
        screen.findChild<QLineEdit*>(QStringLiteral("modelEdit"))->clear();
    }
    SECTION("diagnostico vazio") {
        screen.findChild<QPlainTextEdit*>(QStringLiteral("diagnosisEdit"))->clear();
    }

    screen.findChild<QPushButton*>(QStringLiteral("submitButton"))->click();

    REQUIRE((gateway.openCalls == 0));
    REQUIRE((shown == QStringLiteral("Os dados informados são inválidos ou estão incompletos.")));
    REQUIRE(screen.findChild<QTableWidget*>(QStringLiteral("partsTable"))->rowCount() == 1);
}

TEST_CASE("Abrir OS: sem pecas o formulario segue para o servico, que decide", "[gui][open-order]") {
    ensureApp();
    StubOrderGateway gateway;
    gateway.openResult = std::unexpected(OrderError::InvalidData);
    ErrorPresenter errors(nullptr);
    OpenOrderScreen screen(gateway, errors);
    screen.setUser(User(7, "Carlos", Role::Mechanic));
    fillForm(screen);
    screen.findChild<QTableWidget*>(QStringLiteral("partsTable"))->setRowCount(0);

    screen.findChild<QPushButton*>(QStringLiteral("submitButton"))->click();

    REQUIRE((gateway.openCalls == 1));
}
