/**
 * @file test_User.cpp
 * @brief Verifica identidade e papel copiados e serializados para os perfis dos casos de uso.
 */
#include <catch2/catch_test_macros.hpp>

#include <type_traits>
#include <utility>

#include "ValueClasses.h"

using namespace mecanica360;

TEST_CASE("User::User constrói usuários com perfis distintos", "[unit][User]") {
    SECTION("mecânico") {
        const User user(7, "Mecânico", Role::Mechanic);
        CHECK(user.id() == 7);
        CHECK(user.name() == "Mecânico");
        CHECK(user.role() == Role::Mechanic);
    }
    SECTION("cliente") {
        const User user(10, "Cliente", Role::Customer);
        CHECK(user.role() == Role::Customer);
    }
}

TEST_CASE("User::id retorna o identificador", "[unit][User]") {
    CHECK(User(7, "Ana", Role::Mechanic).id() == 7);
}

TEST_CASE("User::name retorna o nome", "[unit][User]") {
    CHECK(User(7, "Ana", Role::Mechanic).name() == "Ana");
}

TEST_CASE("User::role retorna o perfil", "[unit][User]") {
    CHECK(User(7, "Ana", Role::Mechanic).role() == Role::Mechanic);
}

TEST_CASE("User preserva valores ao copiar, atribuir e mover", "[unit][User]") {
    const User original(7, "Ana", Role::Mechanic);
    SECTION("cópia e atribuição") {
        User copy(original);
        User assigned(1, "Outro", Role::Manager);
        assigned = copy;
        const User& alias = assigned;
        assigned = alias;
        CHECK(assigned.id() == original.id());
        CHECK(assigned.name() == original.name());
        CHECK(assigned.role() == original.role());
    }
    SECTION("movimentação") {
        User source(original);
        User moved(std::move(source));
        CHECK(moved.id() == original.id());
        CHECK(moved.name() == original.name());
        CHECK(moved.role() == original.role());
        User assigned(1, "Outro", Role::Manager);
        assigned = std::move(moved);
        CHECK(assigned.id() == original.id());
        CHECK(assigned.name() == original.name());
        CHECK(assigned.role() == original.role());
    }
}

TEST_CASE("User não pode ser construído sem argumentos", "[unit][User]") {
    static_assert(!std::is_default_constructible_v<User>);
}
