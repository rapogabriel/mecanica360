/**
 * @file test_SqliteRepository.cpp
 * @brief Verifica inserção, atualização, filtros e erros do SQLite em bancos temporários independentes.
 */
#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <stdexcept>

#include "SqliteRepository.h"
#include "../Fixtures.h"
#include "../TemporaryTestDirectory.h"

using namespace fx;
using unit_test::TemporaryTestDirectory;

TEST_CASE("SqliteRepository insert e findById persistem ordens", "[integration][SqliteRepository]") {
    TemporaryTestDirectory temporary;
    const auto path = temporary.path / "orders.db";
    SqliteRepository repository(path.string());

    const int id = repository.insert(ServiceOrder(validOpening(), 7));
    REQUIRE(id > 0);
    const auto found = repository.findById(id);
    REQUIRE(found);
    CHECK(found->clientId() == 10);
    CHECK(found->mechanicId() == 7);
    CHECK_FALSE(repository.findById(-1));
}

TEST_CASE("SqliteRepository update altera a ordem gravada", "[integration][SqliteRepository]") {
    TemporaryTestDirectory temporary;
    SqliteRepository repository((temporary.path / "orders.db").string());
    const int id = repository.insert(ServiceOrder(validOpening(), 7));
    auto found = repository.findById(id).value();
    found.attachBudget(Budget(800.0, 300.0, 3));
    found.transition(OrderStatus::PendingAcceptance, 5);

    repository.update(found);
    const auto updated = repository.findById(id);
    REQUIRE(updated);
    CHECK(updated->state() == OrderStatus::PendingAcceptance);
    REQUIRE(updated->budget());
    CHECK(updated->budget()->total() == 1100.0);
}

TEST_CASE("SqliteRepository listBy filtra registros", "[integration][SqliteRepository]") {
    TemporaryTestDirectory temporary;
    SqliteRepository repository((temporary.path / "orders.db").string());
    const int first = repository.insert(ServiceOrder(validOpening(10), 7));
    const int second = repository.insert(ServiceOrder(validOpening(11), 8));
    CHECK(ids(repository.listByCustomer(10)) == std::vector<int>{first});
    CHECK(ids(repository.listByMechanic(8)) == std::vector<int>{second});
    CHECK(ids(repository.listByState(OrderStatus::PendingBudget)) ==
          (std::vector<int>{first, second}));
    CHECK(ids(repository.listAll()) == (std::vector<int>{first, second}));
}

TEST_CASE("SqliteRepository rejeita update de identificador inexistente", "[integration][SqliteRepository]") {
    TemporaryTestDirectory temporary;
    SqliteRepository repository((temporary.path / "orders.db").string());
    auto order = ServiceOrder(validOpening(), 7);
    order.assignId(42);
    CHECK_THROWS_AS(repository.update(order), std::out_of_range);
}

TEST_CASE("SqliteRepository remove banco temporario ao sair do escopo", "[integration][SqliteRepository]") {
    std::filesystem::path database;
    {
        TemporaryTestDirectory temporary;
        database = temporary.path / "orders.db";
        SqliteRepository repository(database.string());
        repository.insert(ServiceOrder(validOpening(), 7));
        REQUIRE(std::filesystem::exists(database));
    }
    CHECK_FALSE(std::filesystem::exists(database));
}
