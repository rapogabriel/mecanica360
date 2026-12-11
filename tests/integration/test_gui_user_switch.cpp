/**
 * @file test_gui_user_switch.cpp
 * @brief Testes de integração da limpeza de estado das telas ao trocar de usuário
 * em @ref mecanica360::gui::MainWindow.
 * @details Executados sobre a plataforma Qt @c offscreen com gateway dublê (@ref StubOrderGateway),
 * validam que o encerramento de sessão e a troca de usuário limpam dados residuais em
 * @ref mecanica360::gui::OpenOrderScreen e @ref mecanica360::gui::OrderListScreen.
 */

#include <catch2/catch_test_macros.hpp>

#include <QLineEdit>
#include <QPushButton>
#include <QString>

#include "../GuiTestApp.h"
#include "../StubOrderGateway.h"
#include "Types.h"
#include "ValueClasses.h"
#include "gui/MainWindow.h"
#include "gui/OpenOrderScreen.h"
#include "gui/OrderListScreen.h"

using namespace mecanica360;
using mecanica360::gui::MainWindow;
using mecanica360::gui::OpenOrderScreen;
using mecanica360::gui::OrderListScreen;

/**
 * @test Garante que o logout limpa os campos preenchidos em @ref OpenOrderScreen.
 * @details Autentica um @ref Role::Mechanic, preenche @c plateEdit no formulário de abertura de OS,
 * aciona @c logoutButton na janela principal e confirma que o usuário ativo é removido e o campo
 * de placa fica vazio.
 */
TEST_CASE("Trocar de usuario limpa o formulario de abertura de OS", "[integration][gui][window]") {
    ensureApp();
    StubOrderGateway gateway;
    MainWindow window(QStringLiteral("Oficina Teste"));
    window.setOrderGateway(&gateway);
    window.setCurrentUser(User(7, "Carlos", Role::Mechanic));

    auto* screen = window.findChild<OpenOrderScreen*>();
    REQUIRE(screen != nullptr);
    auto* plate = screen->findChild<QLineEdit*>(QStringLiteral("plateEdit"));
    REQUIRE(plate != nullptr);
    plate->setText(QStringLiteral("ABC1D23"));

    window.findChild<QPushButton*>(QStringLiteral("logoutButton"))->click();

    REQUIRE_FALSE(window.currentUser().has_value());
    REQUIRE(plate->text().isEmpty());
}

/**
 * @test Garante que trocar de usuário limpa o filtro de busca em @ref OrderListScreen.
 * @details Autentica um @ref Role::Manager, preenche @c searchEdit na listagem de OS, realiza
 * logout via @c logoutButton, autentica um @ref Role::Customer e confirma que o campo de busca
 * foi resetado.
 */
TEST_CASE("Trocar de usuario limpa o campo de busca por numero da OS", "[integration][gui][window]") {
    ensureApp();
    StubOrderGateway gateway;
    MainWindow window(QStringLiteral("Oficina Teste"));
    window.setOrderGateway(&gateway);
    window.setCurrentUser(User(1, "Marta", Role::Manager));

    auto* list = window.findChild<OrderListScreen*>();
    REQUIRE(list != nullptr);
    auto* search = list->findChild<QLineEdit*>(QStringLiteral("searchEdit"));
    REQUIRE(search != nullptr);
    search->setText(QStringLiteral("123"));

    window.findChild<QPushButton*>(QStringLiteral("logoutButton"))->click();
    window.setCurrentUser(User(2, "Pedro", Role::Customer));

    REQUIRE(search->text().isEmpty());
}