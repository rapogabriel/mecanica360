/**
 * @file test_FakeRepository.cpp
 * @brief Exercita geração de IDs, filtros, cópia e transições condicionais em armazenamento volátil.
 */
#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

#include "FakeRepository.h"
#include "../Fixtures.h"

using namespace fx;

TEST_CASE("FakeRepository::insert atribui IDs sequenciais", "[unit][FakeRepository]") {
    FakeRepository repo;
    SECTION("IDs começam em um") {
        CHECK(repo.insert(ServiceOrder{validOpening(), 7}) == 1);
        CHECK(repo.insert(ServiceOrder{validOpening(), 7}) == 2);
    }
    CHECK(repo.listAll().size() == 2);
}

TEST_CASE("FakeRepository funciona pela interface ServiceOrderRepository",
          "[unit][FakeRepository]") {
    FakeRepository fake;
    ServiceOrderRepository& repo = fake;
    const int id = repo.insert(ServiceOrder{validOpening(), 7});
    CHECK(repo.findById(id).has_value());
}

TEST_CASE("FakeRepository::findById trata IDs existentes, ausentes e cópias",
          "[unit][FakeRepository]") {
    FakeRepository repo;
    const int id = seed(repo, 10, 7);
    SECTION("ID inexistente") {
        CHECK_FALSE(repo.findById(999));
        CHECK_FALSE(repo.findById(0));
    }
    SECTION("retorna cópia independente") {
        auto copy = *repo.findById(id);
        copy.transition(OrderStatus::RejectedLackOfStock, 5);
        CHECK(repo.findById(id)->state() == OrderStatus::PendingBudget);
    }
}

TEST_CASE("FakeRepository::update substitui somente a ordem identificada",
          "[unit][FakeRepository]") {
    FakeRepository repo;
    const int id = seed(repo, 10, 7);
    const int other = seed(repo, 11, 8);
    auto order = *repo.findById(id);
    order.transition(OrderStatus::RejectedLackOfStock, 5);
    repo.update(order);
    CHECK(repo.findById(id)->state() == OrderStatus::RejectedLackOfStock);
    CHECK(repo.findById(id)->history().size() == 1);
    CHECK(repo.findById(other)->state() == OrderStatus::PendingBudget);
    CHECK(repo.listAll().size() == 2);
}

TEST_CASE("FakeRepository::update rejeita ordem sem ID armazenado", "[unit][FakeRepository]") {
    FakeRepository repo;
    ServiceOrder order{validOpening(), 7};
    order.assignId(42);
    CHECK_THROWS_AS(repo.update(order), std::out_of_range);
    CHECK(repo.listAll().empty());
}

TEST_CASE("FakeRepository::updateIfState grava apenas no estado esperado",
          "[unit][FakeRepository]") {
    FakeRepository repo;
    const int id = seed(repo, 10, 7);
    auto order = *repo.findById(id);
    order.transition(OrderStatus::PendingAcceptance, 5);
    SECTION("estado esperado") {
        CHECK(repo.updateIfState(order, OrderStatus::PendingBudget));
        CHECK(repo.findById(id)->state() == OrderStatus::PendingAcceptance);
    }
    SECTION("estado divergente preserva o registro") {
        CHECK_FALSE(repo.updateIfState(order, OrderStatus::RejectedLackOfStock));
        CHECK(repo.findById(id)->state() == OrderStatus::PendingBudget);
    }
}

TEST_CASE("FakeRepository::listByState filtra cada estado", "[unit][FakeRepository]") {
    FakeRepository repo;
    const int pending = seed(repo, 10, 7, OrderStatus::PendingBudget);
    const int acceptance = seed(repo, 10, 8, OrderStatus::PendingAcceptance);
    const int rejected = seed(repo, 11, 7, OrderStatus::RejectedLackOfStock);
    CHECK((ids(repo.listByState(OrderStatus::PendingBudget)) == std::vector<int>{pending}));
    CHECK((ids(repo.listByState(OrderStatus::PendingAcceptance)) == std::vector<int>{acceptance}));
    CHECK((ids(repo.listByState(OrderStatus::RejectedLackOfStock)) == std::vector<int>{rejected}));
}

TEST_CASE("FakeRepository::listByCustomer filtra pelo cliente", "[unit][FakeRepository]") {
    FakeRepository repo;
    const int one = seed(repo, 10, 7);
    const int two = seed(repo, 10, 8, OrderStatus::PendingAcceptance);
    seed(repo, 11, 7);
    CHECK((ids(repo.listByCustomer(10)) == std::vector<int>{one, two}));
    CHECK(repo.listByCustomer(99).empty());
}

TEST_CASE("FakeRepository::listByMechanic filtra pelo mecânico", "[unit][FakeRepository]") {
    FakeRepository repo;
    const int one = seed(repo, 10, 7);
    const int two = seed(repo, 11, 7, OrderStatus::RejectedLackOfStock);
    seed(repo, 10, 8, OrderStatus::PendingAcceptance);
    CHECK((ids(repo.listByMechanic(7)) == std::vector<int>{one, two}));
    CHECK(repo.listByMechanic(99).empty());
}

TEST_CASE("FakeRepository::listAll preserva ordem de inserção", "[unit][FakeRepository]") {
    FakeRepository repo;
    const int first = seed(repo, 10, 7);
    const int second = seed(repo, 11, 8);
    CHECK((ids(repo.listAll()) == std::vector<int>{first, second}));
}
