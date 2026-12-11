/**
 * @file test_gui_navigation_map.cpp
 * @brief Testes unitários do mapa de telas e permissões de navegação por perfil.
 * @details Valida as funções puras de @c gui/NavigationMap.h (@ref mecanica360::gui::menuFor,
 * @ref mecanica360::gui::isAllowed, @ref mecanica360::gui::screenTitle e
 * @ref mecanica360::gui::roleName) sem dependência de inicialização de janelas Qt.
 */

#include <catch2/catch_test_macros.hpp>

#include <vector>

#include "Types.h"
#include "gui/NavigationMap.h"

using mecanica360::Role;
using namespace mecanica360::gui;

/**
 * @test Verifica a composição exata do menu principal retornado por @ref menuFor para cada perfil.
 * @details Confirma a lista e a ordem das telas disponíveis para @ref Role::Mechanic,
 * @ref Role::Stockroom, @ref Role::Customer e @ref Role::Manager.
 */
TEST_CASE("Cada perfil ve so o menu do seu mapa", "[unit][gui][navigation]") {
    REQUIRE((menuFor(Role::Mechanic) == std::vector<Screen>{Screen::OpenOrder, Screen::OrderList}));
    REQUIRE((menuFor(Role::Stockroom) == std::vector<Screen>{Screen::PendingOrders}));
    REQUIRE((menuFor(Role::Customer) == std::vector<Screen>{Screen::OrderList}));
    REQUIRE((menuFor(Role::Manager) ==
             std::vector<Screen>{Screen::OrderList, Screen::RejectedOrders}));
}

/**
 * @test Garante que telas exclusivas de um perfil sejam negadas aos demais em @ref isAllowed.
 * @details Verifica a restrição de acesso para @ref Screen::OpenOrder (exclusiva de mecânico),
 * @ref Screen::PendingOrders e @ref Screen::SendBudget (almoxarifado) e
 * @ref Screen::RejectedOrders (gerente).
 */
TEST_CASE("Telas restritas nao sao acessiveis a outros perfis", "[unit][gui][navigation]") {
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

/**
 * @test Garante que o perfil @ref Role::Stockroom não tenha acesso à consulta geral de OS.
 * @details Confirma que @ref isAllowed retorna @c false para @ref Screen::OrderList e
 * @ref Screen::OrderDetail quando o perfil é almoxarife.
 */
TEST_CASE("Almoxarife nao acessa a consulta de OS", "[unit][gui][navigation]") {
    REQUIRE_FALSE(isAllowed(Role::Stockroom, Screen::OrderList));
    REQUIRE_FALSE(isAllowed(Role::Stockroom, Screen::OrderDetail));
}

/**
 * @test Valida invariantes globais de acesso entre @ref menuFor e @ref isAllowed.
 * @details Garante que todos os perfis possuem acesso a @ref Screen::Identification e que
 * toda tela listada no menu de um perfil é efetivamente autorizada por @ref isAllowed.
 */
TEST_CASE("Todo perfil acessa a identificacao e todo item de menu e permitido",
          "[unit][gui][navigation]") {
    for (Role r : {Role::Customer, Role::Mechanic, Role::Stockroom, Role::Manager}) {
        REQUIRE(isAllowed(r, Screen::Identification));
        for (Screen s : menuFor(r)) {
            REQUIRE(isAllowed(r, s));
        }
    }
}

/**
 * @test Verifica que todas as telas e perfis possuem rótulos não vazios.
 * @details Garante que @ref screenTitle retorna texto não vazio para todos os valores de
 * @ref Screen e que @ref roleName retorna texto não vazio para todos os valores de @ref Role.
 */
TEST_CASE("Titulos e nomes de perfil estao definidos", "[unit][gui][navigation]") {
    for (Screen s : {Screen::Identification, Screen::OpenOrder, Screen::PendingOrders,
                     Screen::SendBudget, Screen::OrderList, Screen::OrderDetail,
                     Screen::RejectedOrders}) {
        REQUIRE_FALSE(screenTitle(s).isEmpty());
    }
    for (Role r : {Role::Customer, Role::Mechanic, Role::Stockroom, Role::Manager}) {
        REQUIRE_FALSE(roleName(r).isEmpty());
    }
}