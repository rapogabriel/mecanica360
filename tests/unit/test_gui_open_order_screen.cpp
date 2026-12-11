/**
 * @file test_gui_open_order_screen.cpp
 * @brief Testes unitários do formulário de abertura de OS (@ref mecanica360::gui::OpenOrderScreen).
 * @details Executados sobre a plataforma Qt @c offscreen com um gateway dublê (@ref StubOrderGateway),
 * validam a obrigatoriedade de usuário autenticado, coleta e envio dos dados do formulário,
 * limpeza após sucesso, preservação de estado em caso de erro e validações locais de entrada.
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

/**
 * @brief Preenche o formulário de @ref OpenOrderScreen com dados válidos completos e uma peça.
 * @param screen Instância da tela de abertura de OS cujos campos serão preenchidos.
 */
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

/**
 * @test Garante que o envio sem usuário autenticado bloqueia a chamada ao gateway e exibe erro.
 * @details Aciona @c submitButton sem chamar @ref OpenOrderScreen::setUser, verificando que
 * @ref StubOrderGateway::openCalls permanece zero e que @ref ErrorPresenter::errorShown é emitido.
 */
TEST_CASE("Abrir OS: sem usuario o servico nao e chamado", "[unit][gui][open-order]") {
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

/**
 * @test Verifica o mapeamento completo dos campos do formulário para os dados enviados ao gateway.
 * @details Confirma que usuário, cliente, veículo (incluindo remoção de espaços da placa),
 * diagnóstico, lista de peças, mão de obra e prazo chegam corretamente ao @ref StubOrderGateway.
 */
TEST_CASE("Abrir OS: os dados do formulario chegam ao servico", "[unit][gui][open-order]") {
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

/**
 * @test Valida o comportamento pós-sucesso ao abrir uma ordem de serviço.
 * @details Confirma a emissão do sinal @ref OpenOrderScreen::orderOpened com o ID retornado
 * pelo gateway e o reset dos campos e da tabela de peças do formulário.
 */
TEST_CASE("Abrir OS: sucesso emite o identificador e limpa o formulario", "[unit][gui][open-order]") {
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

/**
 * @test Valida o tratamento de erro retornado pelo serviço sem perda dos dados preenchidos.
 * @details Quando o gateway retorna @ref OrderError::InvalidData, verifica que a mensagem
 * correspondente é exibida, @ref OpenOrderScreen::orderOpened não é emitido e os campos
 * do formulário permanecem intactos.
 */
TEST_CASE("Abrir OS: erro do servico e mostrado e o formulario e mantido", "[unit][gui][open-order]") {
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

/**
 * @test Verifica a filtragem de peças em branco e a remoção de linhas na tabela de peças.
 * @details Garante que @ref OpenOrderScreen::collect ignora linhas cuja descrição contém apenas
 * espaços e que o botão @c removePartButton remove corretamente a linha selecionada.
 */
TEST_CASE("Abrir OS: linhas de peca sem descricao sao ignoradas e pecas podem ser removidas",
          "[unit][gui][open-order]") {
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

/**
 * @test Valida a rejeição local de campos obrigatórios vazios antes de acionar o gateway.
 * @details Testa individualmente código do cliente zerado, placa em branco, modelo vazio e
 * diagnóstico vazio, confirmando que o gateway não é chamado, a mensagem de @ref OrderError::InvalidData
 * é exibida e a tabela de peças não é limpa.
 */
TEST_CASE("Abrir OS: campo obrigatorio vazio mostra InvalidData sem chamar o servico",
          "[unit][gui][open-order]") {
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

/**
 * @test Confirma que a ausência de peças não é bloqueada localmente e é delegada ao serviço.
 * @details Esvazia @c partsTable e aciona o envio, verificando que @ref StubOrderGateway::openCalls
 * é incrementado para que a regra de negócio decida a validade.
 */
TEST_CASE("Abrir OS: sem pecas o formulario segue para o servico, que decide",
          "[unit][gui][open-order]") {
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