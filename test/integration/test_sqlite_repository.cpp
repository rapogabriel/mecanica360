/**
 * @file test_sqlite_repository.cpp
 * @brief Testes de integração do repositório SQLite (@c mecanica360::SqliteRepository).
 * @details Validam a criação e reabertura de bancos em disco e em memória, persistência completa
 * de @c mecanica360::ServiceOrder (incluindo proteção contra SQL injection e caracteres especiais),
 * filtros e ordenação, rollback transacional sob falhas injetadas por triggers, integridade
 * referencial, versionamento de esquema e limite de sequência de identificadores.
 */

#include <catch2/catch_test_macros.hpp>
#include <sqlite3.h>

#include <limits>
#include <memory>
#include <stdexcept>
#include <type_traits>

#include "SqliteRepository.h"
#include "ServiceOrderApi.h"
#include "../Fixtures.h"
#include "../TemporaryDirectory.h"

using namespace fx;

/**
 * @test Verifica criação de arquivo de banco, reabertura de esquema existente e rejeição de caminhos inválidos.
 * @details Confirma em tempo de compilação que @c SqliteRepository não é copiável, cria um banco
 * em diretório temporário, reabre o arquivo existente validando estado vazio e testa o lançamento
 * de @c std::invalid_argument (caminho vazio) e @c std::runtime_error (diretório inexistente).
 */
TEST_CASE("SQLite cria arquivo, rejeita caminhos invalidos e abre esquema existente",
          "[integration][sqlite]") {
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

/**
 * @test Valida a persistência integral de uma @c ServiceOrder em múltiplos ciclos de abertura e fechamento.
 * @details Insere uma ordem contendo acentos, aspas e tentativa de SQL injection, reabre o banco
 * para verificar todos os campos, anexa orçamento e registra transição de estado, e reabre novamente
 * para confirmar a persistência do orçamento, do histórico (incluindo timestamp) e do incremento de IDs.
 */
TEST_CASE("SQLite preserva a ordem completa em dois ciclos de reabertura", "[integration][sqlite]") {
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

/**
 * @test Verifica consultas filtradas, ordenação crescente por ID e erro ao atualizar ordem inexistente.
 * @details Utiliza banco SQLite em memória (@c ":memory:") para validar @c SqliteRepository::listAll,
 * @c SqliteRepository::listByCustomer, @c SqliteRepository::listByMechanic,
 * @c SqliteRepository::listByState, buscas sem resultado e o lançamento de @c std::out_of_range
 * ao chamar @c SqliteRepository::update com ID inexistente.
 */
TEST_CASE("SQLite filtra e ordena por ID, e rejeita atualizacao inexistente",
          "[integration][sqlite]") {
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

/**
 * @test Garante a atomicidade transacional (rollback) quando ocorre erro ao gravar tabelas dependentes.
 * @details Injeta um trigger @c BEFORE INSERT em @c order_history que aborta a operação e confirma
 * que tanto @c SqliteRepository::update quanto @c SqliteRepository::insert lançam
 * @c std::runtime_error preservando intactos o estado, peças, orçamento e histórico anteriores.
 */
TEST_CASE("SQLite reverte ordem e dependentes quando uma gravacao falha", "[integration][sqlite]") {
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

/**
 * @test Verifica que @c PRAGMA foreign_keys está ativo na conexão de escrita do repositório.
 * @details Cria um trigger @c AFTER INSERT em @c orders tentando inserir uma peça órfã em
 * @c order_parts e confirma que a violação de chave estrangeira lança @c std::runtime_error
 * e reverte a inserção da ordem.
 */
TEST_CASE("SQLite aplica chaves estrangeiras na propria conexao de escrita",
          "[integration][sqlite]") {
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

/**
 * @test Garante a rejeição de bancos com @c PRAGMA user_version superior ao suportado sem perda de dados.
 * @details Eleva @c user_version para 2, confirma o lançamento de @c std::runtime_error na abertura
 * e valida que, ao restaurar @c user_version para 1, os registros originais permanecem acessíveis.
 */
TEST_CASE("SQLite rejeita esquema mais novo e conserva os registros", "[integration][sqlite]") {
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

/**
 * @test Garante rollback quando um trigger ignora silenciosamente (@c RAISE(IGNORE)) a inserção de peças.
 * @details Verifica que o repositório detecta a contagem inesperada de linhas afetadas em @c order_parts,
 * lança @c std::runtime_error em @c SqliteRepository::update e @c SqliteRepository::insert
 * e preserva o estado anterior da ordem.
 */
TEST_CASE("SQLite reverte gravação ignorada por trigger", "[integration][sqlite][audit]") {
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

/**
 * @test Garante que o repositório recusa inicializar sobre um banco externo sem versão com tabela homônima.
 * @details Cria um banco com @c user_version = 0 contendo uma tabela @c order_parts própria,
 * confirma que @c SqliteRepository lança @c std::runtime_error e verifica que @c user_version,
 * o conteúdo original de @c order_parts e a ausência da tabela @c orders permanecem inalterados.
 */
TEST_CASE("SQLite recusa banco sem versão com tabela homônima e o preserva",
          "[integration][sqlite][audit]") {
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

/**
 * @test Garante rollback quando um trigger impede a remoção de registro dependente durante @c SqliteRepository::update.
 * @details Injeta um trigger @c BEFORE DELETE em @c order_budgets com @c RAISE(IGNORE), tenta
 * atualizar uma OS removendo seu orçamento e confirma o lançamento de @c std::runtime_error
 * mantendo o estado, cliente, orçamento e histórico originais.
 */
TEST_CASE("SQLite reverte atualização quando trigger mantém dependente removido",
          "[integration][sqlite][audit]") {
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

/**
 * @test Garante rollback quando a geração de novo ID excederia @c std::numeric_limits<int>::max().
 * @details Ajusta @c sqlite_sequence da tabela @c orders para o limite máximo de @c int, tenta
 * inserir nova ordem e confirma o lançamento de @c std::runtime_error sem persistir o novo registro.
 */
TEST_CASE("SQLite desfaz inserção que excederia o intervalo de IDs",
          "[integration][sqlite][rollback]") {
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
/** @brief Reabre SQLite após enviar o orçamento consolidado de três níveis. */
SCENARIO("SQLite recupera orçamento consolidado de pacote após reabrir", "[integration][sqlite][composite]") {
    TemporaryDirectory directory;
    const auto db = (directory.path / "orders.db").string();
    GIVEN("uma OS aberta em SQLite e um pacote com subpacote") {
        ServicePackage package;
        auto nested = std::make_unique<ServicePackage>();
        nested->add(std::make_unique<ServiceItem>(125, 2));
        package.add(std::move(nested));
        package.add(std::make_unique<ServiceItem>(75, 3));
        int id = 0;
        {
            SqliteRepository writer(db);
            auto service = defaultServiceFactory().create(writer);
            id = service->openSO(mechanic(), validOpening()).value();
            REQUIRE(service->sendBudget(stockroom(), id, makeServiceBudget(50, package)));
        }
        WHEN("uma nova conexão consulta o banco") {
            SqliteRepository reader(db);
            auto service = defaultServiceFactory().create(reader);
            const auto order = service->checkSOById(manager(), id);
            THEN("a ordem preserva valores agregados, estado e histórico") {
                REQUIRE(order);
                CHECK(order->state() == OrderStatus::PendingAcceptance);
                const auto budget = order->budget();
                REQUIRE(budget);
                CHECK(budget->total() == 250);
                CHECK(budget->deadline() == 5);
                REQUIRE(order->history().size() == 1);
            }
        }
    }
}
