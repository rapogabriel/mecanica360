/**
 * @file test_gui_user_switch.cpp
 * @brief Testes da limpeza do estado das telas ao trocar de usuário (offscreen, gateway dublê).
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

using namespace mecanica360;
using mecanica360::gui::MainWindow;
using mecanica360::gui::OpenOrderScreen;

TEST_CASE("Trocar de usuario limpa o formulario de abertura de OS", "[gui][window]") {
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
