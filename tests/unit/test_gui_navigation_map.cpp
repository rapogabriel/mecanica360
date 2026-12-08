/**
 * @file test_gui_navigation_map.cpp
 * @brief Testes do mapa de telas por perfil (sem abrir janela).
 */

#include <catch2/catch_test_macros.hpp>

#include <vector>

#include "Types.h"
#include "gui/NavigationMap.h"

using mecanica360::Role;
using namespace mecanica360::gui;

TEST_CASE("Cada perfil ve so o menu do seu mapa", "[gui][navigation]") {
    REQUIRE((menuFor(Role::Mechanic) == std::vector<Screen>{Screen::OpenOrder, Screen::OrderList}));
    REQUIRE((menuFor(Role::Stockroom) == std::vector<Screen>{Screen::PendingOrders}));
    REQUIRE((menuFor(Role::Customer) == std::vector<Screen>{Screen::OrderList}));
    REQUIRE((menuFor(Role::Manager) ==
             std::vector<Screen>{Screen::OrderList, Screen::RejectedOrders}));
}

TEST_CASE("Telas restritas nao sao acessiveis a outros perfis", "[gui][navigation]") {
    REQUIRE(isAllowed(Role::Mechanic, Screen::OpenOrder));
    REQUIRE_FALSE(isAllowed(Role::Customer, Screen::OpenOrder));
    REQUIRE_FALSE(isAllowed(Role::Manager, Screen::OpenOrder));
    REQUIRE_FALSE(isAllowed(Role::Stockroom, Screen::OpenOrder));

    REQUIRE(isAllowed(Role::Stockroom, Screen::PendingOrders));
    REQUIRE(isAllowed(Role::Stockroom, Screen::SendBudget));
    REQUIRE_FALSE(isAllowed(Role::Mechanic, Screen::PendingOrders));
    REQUIRE_FALSE(isAllowed(Role::Customer, Screen::SendBudget));

    REQUIRE(isAllowed(Role::Manager, Screen::RejectedOrders));
    REQUIRE_FALSE(isAllowed(Role::Mechanic, Screen::RejectedOrders));
    REQUIRE_FALSE(isAllowed(Role::Customer, Screen::RejectedOrders));
    REQUIRE_FALSE(isAllowed(Role::Stockroom, Screen::RejectedOrders));
}

TEST_CASE("Almoxarife nao acessa a consulta de OS", "[gui][navigation]") {
    REQUIRE_FALSE(isAllowed(Role::Stockroom, Screen::OrderList));
    REQUIRE_FALSE(isAllowed(Role::Stockroom, Screen::OrderDetail));
}

TEST_CASE("Todo perfil acessa a identificacao e todo item de menu e permitido", "[gui][navigation]") {
    for (Role r : {Role::Customer, Role::Mechanic, Role::Stockroom, Role::Manager}) {
        REQUIRE(isAllowed(r, Screen::Identification));
        for (Screen s : menuFor(r)) {
            REQUIRE(isAllowed(r, s));
        }
    }
}

TEST_CASE("Titulos e nomes de perfil estao definidos", "[gui][navigation]") {
    for (Screen s : {Screen::Identification, Screen::OpenOrder, Screen::PendingOrders,
                     Screen::SendBudget, Screen::OrderList, Screen::OrderDetail,
                     Screen::RejectedOrders}) {
        REQUIRE_FALSE(screenTitle(s).isEmpty());
    }
    for (Role r : {Role::Customer, Role::Mechanic, Role::Stockroom, Role::Manager}) {
        REQUIRE_FALSE(roleName(r).isEmpty());
    }
}
