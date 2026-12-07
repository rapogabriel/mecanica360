#include <catch2/catch_test_macros.hpp>
#include <sqlite3.h>

#include <limits>
#include <memory>
#include <stdexcept>
#include <type_traits>

#include "SqliteRepository.h"
#include "../Fixtures.h"
#include "../TemporaryDirectory.h"

using namespace fx;

TEST_CASE("SQLite cria arquivo, rejeita caminhos invalidos e abre esquema existente", "[sqlite]") {
    static_assert(!std::is_copy_constructible_v<SqliteRepository>);
    TemporaryDirectory dir;
    const auto db = dir.path / "orders.db";
    CHECK_FALSE(std::filesystem::exists(db));
    SqliteRepository first(db.string());
    CHECK(std::filesystem::is_regular_file(db));
    SqliteRepository second(db.string());
    CHECK(second.listAll().empty());
    CHECK_FALSE(second.findById(1));
    CHECK_THROWS_AS(SqliteRepository(""), std::invalid_argument);
    CHECK_THROWS_AS(SqliteRepository((dir.path / "missing" / "orders.db").string()),
                    std::runtime_error);
}

TEST_CASE("SQLite preserva a ordem completa em dois ciclos de reabertura", "[sqlite]") {
    TemporaryDirectory dir;
    const auto db = (dir.path / "orders.db").string();
    auto data = validOpening(23);
    data.vehicle = Vehicle("A'BC", "Citroën", 2016);
    data.diagnosis = "Óleo d'água'); DROP TABLE orders;--";
    data.parts.emplace_back("válvula d'água", 2);
    data.labor = 12.37;
    ServiceOrder order(data, 42);
    order.assignId(900);
    int id;
    std::time_t instant;
    {
        SqliteRepository repo(db);
        id = repo.insert(order);
        REQUIRE(id > 0);
        CHECK(order.id() == 900);
    }
    {
        SqliteRepository repo(db);
        auto result = repo.findById(id);
        REQUIRE(result);
        CHECK(result->id() == id);
        CHECK(result->clientId() == 23);
        CHECK(result->mechanicId() == 42);
        CHECK(result->state() == OrderStatus::PendingBudget);
        CHECK(result->diagnosis() == data.diagnosis);
        CHECK(result->vehicle().plate() == "A'BC");
        CHECK(result->vehicle().model() == "Citroën");
        CHECK(result->vehicle().year() == 2016);
        REQUIRE(result->parts().size() == 2);
        CHECK(result->parts()[0].description() == data.parts[0].description());
        CHECK(result->parts()[0].quantity() == data.parts[0].quantity());
        CHECK(result->parts()[1].description() == "válvula d'água");
        CHECK(result->parts()[1].quantity() == 2);
        CHECK(result->labor() == 12.37);
        CHECK(result->deadline() == data.deadline);
        CHECK_FALSE(result->budget());
        CHECK(result->history().empty());
        result->attachBudget(Budget(8.19, 2.34, 12));
        result->transition(OrderStatus::PendingAcceptance, 99);
        instant = result->history().front().instant();
        CHECK_FALSE(repo.findById(id)->budget());
        repo.update(*result);
    }
    {
        SqliteRepository repo(db);
        auto result = repo.findById(id);
        REQUIRE(result);
        CHECK(result->state() == OrderStatus::PendingAcceptance);
        CHECK(result->diagnosis() == data.diagnosis);
        REQUIRE(result->budget());
        CHECK(result->budget()->partsValue() == 8.19);
        CHECK(result->budget()->laborValue() == 2.34);
        CHECK(result->budget()->deadline() == 12);
        REQUIRE(result->history().size() == 1);
        const auto& event = result->history().front();
        CHECK(event.previousState() == OrderStatus::PendingBudget);
        CHECK(event.newState() == OrderStatus::PendingAcceptance);
        CHECK(event.responsibleId() == 99);
        CHECK(event.instant() == instant);
        CHECK(repo.insert(order) > id);
    }
}

TEST_CASE("SQLite filtra e ordena por ID, e rejeita atualizacao inexistente", "[sqlite]") {
    SqliteRepository repo(":memory:");
    const int a = seed(repo, 10, 7);
    const int b = seed(repo, 10, 8, OrderStatus::RejectedLackOfStock);
    const int c = seed(repo, 11, 7);
    REQUIRE(a < b);
    REQUIRE(b < c);
    CHECK(ids(repo.listAll()) == std::vector<int>{a, b, c});
    CHECK(ids(repo.listByCustomer(10)) == std::vector<int>{a, b});
    CHECK(ids(repo.listByMechanic(7)) == std::vector<int>{a, c});
    CHECK(ids(repo.listByState(OrderStatus::PendingBudget)) == std::vector<int>{a, c});
    CHECK(repo.listByCustomer(999).empty());
    CHECK_FALSE(repo.findById(999));
    auto absent = repo.findById(a).value();
    absent.assignId(999);
    CHECK_THROWS_AS(repo.update(absent), std::out_of_range);
    CHECK(repo.listAll().size() == 3);
}

TEST_CASE("SQLite reverte ordem e dependentes quando uma gravacao falha", "[sqlite]") {
    TemporaryDirectory dir;
    const auto path = (dir.path / "orders.db").string();
    SqliteRepository repo(path);
    sqlite3* raw = nullptr;
    const int opened = sqlite3_open(path.c_str(), &raw);
    const std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(raw, sqlite3_close);
    REQUIRE(opened == SQLITE_OK);
    const int id = seed(repo, 10, 7);
    REQUIRE(id > 0);
    REQUIRE(sqlite3_exec(db.get(),
        "CREATE TRIGGER fail_history BEFORE INSERT ON order_history "
        "BEGIN SELECT RAISE(ABORT, 'injected failure'); END", nullptr, nullptr, nullptr)
        == SQLITE_OK);
    auto modified = repo.findById(id).value();
    modified.attachBudget(Budget(1, 2, 3));
    modified.transition(OrderStatus::PendingAcceptance, 5);
    CHECK_THROWS_AS(repo.update(modified), std::runtime_error);
    CHECK_THROWS_AS(repo.insert(modified), std::runtime_error);
    REQUIRE(repo.listAll().size() == 1);
    auto previous = repo.findById(id).value();
    CHECK(previous.state() == OrderStatus::PendingBudget);
    CHECK(previous.parts().size() == 1);
    CHECK_FALSE(previous.budget());
    CHECK(previous.history().empty());
}

TEST_CASE("SQLite aplica chaves estrangeiras na propria conexao de escrita", "[sqlite]") {
    TemporaryDirectory dir;
    const auto path = (dir.path / "orders.db").string();
    SqliteRepository repo(path);
    sqlite3* raw = nullptr;
    const int opened = sqlite3_open(path.c_str(), &raw);
    const std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(raw, sqlite3_close);
    REQUIRE(opened == SQLITE_OK);
    REQUIRE(sqlite3_exec(db.get(),
        "CREATE TRIGGER orphan_part AFTER INSERT ON orders "
        "BEGIN INSERT INTO order_parts VALUES (-1, 0, 'orphan', 1); END",
        nullptr, nullptr, nullptr) == SQLITE_OK);
    CHECK_THROWS_AS(seed(repo, 10, 7), std::runtime_error);
    CHECK(repo.listAll().empty());
}

TEST_CASE("SQLite rejeita esquema mais novo e conserva os registros", "[sqlite]") {
    TemporaryDirectory dir;
    const auto path = (dir.path / "orders.db").string();
    {
        SqliteRepository repo(path);
        REQUIRE(seed(repo, 10, 7) == 1);
    }

    sqlite3* raw = nullptr;
    const int opened = sqlite3_open(path.c_str(), &raw);
    const std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(raw, sqlite3_close);
    REQUIRE(opened == SQLITE_OK);
    REQUIRE(sqlite3_exec(db.get(), "PRAGMA user_version = 2", nullptr, nullptr, nullptr) == SQLITE_OK);
    CHECK_THROWS_AS(SqliteRepository(path), std::runtime_error);
    REQUIRE(sqlite3_exec(db.get(), "PRAGMA user_version = 1", nullptr, nullptr, nullptr) == SQLITE_OK);
    SqliteRepository repo(path);
    CHECK(repo.findById(1).has_value());
}

TEST_CASE("SQLite reverte gravação ignorada por trigger", "[sqlite][audit]") {
    TemporaryDirectory dir;
    const auto path = (dir.path / "orders.db").string();
    SqliteRepository repo(path);
    const int id = seed(repo, 10, 7);
    sqlite3* raw = nullptr;
    const int opened = sqlite3_open(path.c_str(), &raw);
    const std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(raw, sqlite3_close);
    REQUIRE(opened == SQLITE_OK);
    REQUIRE(sqlite3_exec(db.get(),
        "CREATE TRIGGER ignore_part BEFORE INSERT ON order_parts "
        "BEGIN SELECT RAISE(IGNORE); END", nullptr, nullptr, nullptr) == SQLITE_OK);

    auto modified = repo.findById(id).value();
    modified.transition(OrderStatus::RejectedLackOfStock, 5);
    CHECK_THROWS_AS(repo.update(modified), std::runtime_error);
    CHECK_THROWS_AS(repo.insert(modified), std::runtime_error);
    CHECK(repo.listAll().size() == 1);
    const auto previous = repo.findById(id).value();
    CHECK(previous.state() == OrderStatus::PendingBudget);
    CHECK(previous.parts().size() == 1);
    CHECK(previous.history().empty());
}

TEST_CASE("SQLite recusa banco sem versão com tabela homônima e o preserva", "[sqlite][audit]") {
    TemporaryDirectory dir;
    const auto path = (dir.path / "foreign.db").string();
    sqlite3* raw = nullptr;
    const int opened = sqlite3_open(path.c_str(), &raw);
    const std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(raw, sqlite3_close);
    REQUIRE(opened == SQLITE_OK);
    REQUIRE(sqlite3_exec(db.get(), "CREATE TABLE order_parts(note TEXT); "
        "INSERT INTO order_parts VALUES ('original')", nullptr, nullptr, nullptr) == SQLITE_OK);

    CHECK_THROWS_AS(SqliteRepository(path), std::runtime_error);
    sqlite3_stmt* statement = nullptr;
    REQUIRE(sqlite3_prepare_v2(db.get(),
        "SELECT user_version, (SELECT note FROM order_parts), "
        "(SELECT count(*) FROM sqlite_schema WHERE name = 'orders') FROM pragma_user_version",
        -1, &statement, nullptr) == SQLITE_OK);
    const std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> query(statement, sqlite3_finalize);
    REQUIRE(sqlite3_step(query.get()) == SQLITE_ROW);
    CHECK(sqlite3_column_int(query.get(), 0) == 0);
    CHECK(std::string(reinterpret_cast<const char*>(sqlite3_column_text(query.get(), 1))) == "original");
    CHECK(sqlite3_column_int(query.get(), 2) == 0);
}

TEST_CASE("SQLite reverte atualização quando trigger mantém dependente removido", "[sqlite][audit]") {
    TemporaryDirectory dir;
    const auto path = (dir.path / "orders.db").string();
    SqliteRepository repo(path);
    const int id = seed(repo, 10, 7, OrderStatus::PendingAcceptance);
    sqlite3* raw = nullptr;
    const int opened = sqlite3_open(path.c_str(), &raw);
    const std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(raw, sqlite3_close);
    REQUIRE(opened == SQLITE_OK);
    REQUIRE(sqlite3_exec(db.get(),
        "CREATE TRIGGER keep_budget BEFORE DELETE ON order_budgets "
        "BEGIN SELECT RAISE(IGNORE); END", nullptr, nullptr, nullptr) == SQLITE_OK);

    ServiceOrder pending(validOpening(11), 8);
    pending.assignId(id);
    CHECK_THROWS_AS(repo.update(pending), std::runtime_error);
    const auto saved = repo.findById(id).value();
    CHECK(saved.state() == OrderStatus::PendingAcceptance);
    CHECK(saved.clientId() == 10);
    CHECK(saved.budget().has_value());
    CHECK(saved.history().size() == 1);
}

TEST_CASE("SQLite desfaz inserção que excederia o intervalo de IDs", "[sqlite][rollback]") {
    TemporaryDirectory dir;
    const auto path = (dir.path / "orders.db").string();
    SqliteRepository repo(path);
    REQUIRE(seed(repo, 10, 7) == 1);

    sqlite3* db = nullptr;
    const auto code = sqlite3_open(path.c_str(), &db);
    const std::unique_ptr<sqlite3, decltype(&sqlite3_close)> connection(db, sqlite3_close);
    REQUIRE(code == SQLITE_OK);
    const auto sql = "UPDATE sqlite_sequence SET seq = " +
        std::to_string(std::numeric_limits<int>::max()) + " WHERE name = 'orders'";
    REQUIRE(sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr) == SQLITE_OK);

    CHECK_THROWS_AS(seed(repo, 20, 7), std::runtime_error);
    const auto stored = repo.listAll();
    REQUIRE(stored.size() == 1);
    CHECK(stored.front().id() == 1);
    CHECK(stored.front().clientId() == 10);
}
