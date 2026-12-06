#include "SqliteRepository.h"

#include <sqlite3.h>

#include <mutex>
#include <stdexcept>
#include <utility>

namespace mecanica360 {
namespace {

[[noreturn]] void fail(sqlite3* db, int code) {
    throw std::runtime_error(std::string("SQLite: ") +
                             (db ? sqlite3_errmsg(db) : sqlite3_errstr(code)));
}

void check(sqlite3* db, int code) {
    if (code != SQLITE_OK) fail(db, code);
}

void exec(sqlite3* db, const char* sql) {
    check(db, sqlite3_exec(db, sql, nullptr, nullptr, nullptr));
}

class Statement {
public:
    Statement(sqlite3* db, const char* sql) : db_(db) {
        sqlite3_stmt* statement = nullptr;
        const int code = sqlite3_prepare_v2(db, sql, -1, &statement, nullptr);
        statement_.reset(statement);
        check(db, code);
    }

    void bind(int index, sqlite3_int64 value) {
        check(db_, sqlite3_bind_int64(get(), index, value));
    }

    void bind(int index, int value) {
        bind(index, static_cast<sqlite3_int64>(value));
    }

    void bind(int index, double value) {
        check(db_, sqlite3_bind_double(get(), index, value));
    }

    void bind(int index, const std::string& value) {
        check(db_, sqlite3_bind_text64(get(), index, value.data(), value.size(),
                                       SQLITE_TRANSIENT, SQLITE_UTF8));
    }

    bool step() {
        const int code = sqlite3_step(get());
        if (code == SQLITE_ROW) return true;
        if (code == SQLITE_DONE) return false;
        fail(db_, code);
    }

    int write() {
        if (step()) throw std::logic_error("SQLite: comando de escrita retornou linha");
        const int changed = sqlite3_changes(db_);
        check(db_, sqlite3_reset(get()));
        return changed;
    }

    void insertOne() {
        if (write() != 1) throw std::runtime_error("SQLite: inserção não gravou uma linha");
    }

    sqlite3_int64 wideInteger(int column) const {
        return sqlite3_column_int64(get(), column);
    }

    int integer(int column) const {
        const auto value = wideInteger(column);
        if (!std::in_range<int>(value)) throw std::runtime_error("SQLite: inteiro fora do intervalo");
        return static_cast<int>(value);
    }

    double real(int column) const { return sqlite3_column_double(get(), column); }

    std::string text(int column) const {
        const auto* value = sqlite3_column_text(get(), column);
        if (!value) fail(db_, sqlite3_errcode(db_));
        return {reinterpret_cast<const char*>(value),
                static_cast<std::size_t>(sqlite3_column_bytes(get(), column))};
    }

private:
    sqlite3_stmt* get() const { return statement_.get(); }

    sqlite3* db_;
    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> statement_{nullptr, sqlite3_finalize};
};

class Transaction {
public:
    Transaction(sqlite3* db, const char* begin) : db_(db) { exec(db_, begin); }

    ~Transaction() {
        // Erros de escrita podem ter disparado rollback automático no SQLite.
        if (!committed_ && !sqlite3_get_autocommit(db_)) {
            sqlite3_exec(db_, "ROLLBACK", nullptr, nullptr, nullptr);
        }
    }

    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;

    void commit() {
        exec(db_, "COMMIT");
        committed_ = true;
    }

private:
    sqlite3* db_;
    bool committed_ = false;
};

constexpr char schema[] = R"sql(
CREATE TABLE IF NOT EXISTS orders (
    id INTEGER PRIMARY KEY AUTOINCREMENT CHECK(id BETWEEN 1 AND 2147483647),
    client_id INTEGER NOT NULL,
    mechanic_id INTEGER NOT NULL,
    plate TEXT NOT NULL,
    model TEXT NOT NULL,
    vehicle_year INTEGER NOT NULL,
    diagnosis TEXT NOT NULL,
    labor REAL NOT NULL,
    deadline INTEGER NOT NULL,
    status INTEGER NOT NULL CHECK(status IN (0, 1, 2))
) STRICT;
CREATE TABLE IF NOT EXISTS order_parts (
    order_id INTEGER NOT NULL REFERENCES orders(id) ON DELETE CASCADE,
    position INTEGER NOT NULL CHECK(position >= 0),
    description TEXT NOT NULL,
    quantity INTEGER NOT NULL,
    PRIMARY KEY(order_id, position)
) STRICT;
CREATE TABLE IF NOT EXISTS order_budgets (
    order_id INTEGER PRIMARY KEY REFERENCES orders(id) ON DELETE CASCADE,
    parts_value REAL NOT NULL,
    labor_value REAL NOT NULL,
    deadline INTEGER NOT NULL
) STRICT;
CREATE TABLE IF NOT EXISTS order_history (
    order_id INTEGER NOT NULL REFERENCES orders(id) ON DELETE CASCADE,
    position INTEGER NOT NULL CHECK(position >= 0),
    previous_status INTEGER NOT NULL CHECK(previous_status IN (0, 1, 2)),
    new_status INTEGER NOT NULL CHECK(new_status IN (0, 1, 2)),
    responsible_id INTEGER NOT NULL,
    instant INTEGER NOT NULL,
    PRIMARY KEY(order_id, position)
) STRICT;
CREATE INDEX IF NOT EXISTS orders_client ON orders(client_id, id);
CREATE INDEX IF NOT EXISTS orders_mechanic ON orders(mechanic_id, id);
CREATE INDEX IF NOT EXISTS orders_status ON orders(status, id);
)sql";

static_assert(static_cast<int>(OrderStatus::PendingBudget) == 0);
static_assert(static_cast<int>(OrderStatus::PendingAcceptance) == 1);
static_assert(static_cast<int>(OrderStatus::RejectedLackOfStock) == 2);

void bindOrder(Statement& statement, const ServiceOrder& order) {
    statement.bind(1, order.clientId());
    statement.bind(2, order.mechanicId());
    statement.bind(3, order.vehicle().plate());
    statement.bind(4, order.vehicle().model());
    statement.bind(5, order.vehicle().year());
    statement.bind(6, order.diagnosis());
    statement.bind(7, order.labor());
    statement.bind(8, order.deadline());
    statement.bind(9, static_cast<int>(order.state()));
}

}  // namespace

/// @internal Mapeia snapshots relacionais sem reproduzir transições ou serializar a OS.
class SqliteOrderMapper {
public:
    static ServiceOrder read(sqlite3* db, const Statement& row) {
        const int id = row.integer(0);
        OpeningData data(row.integer(1), Vehicle(row.text(3), row.text(4), row.integer(5)),
                         row.text(6), {}, row.real(7), row.integer(8));
        Statement parts(db, "SELECT description, quantity FROM order_parts "
                            "WHERE order_id = ? ORDER BY position");
        parts.bind(1, id);
        while (parts.step()) data.parts.emplace_back(parts.text(0), parts.integer(1));

        ServiceOrder result(data, row.integer(2));
        result.assignId(id);
        result.state_ = status(row.integer(9));

        Statement budget(db, "SELECT parts_value, labor_value, deadline FROM order_budgets "
                             "WHERE order_id = ?");
        budget.bind(1, id);
        if (budget.step()) result.budget_.emplace(budget.real(0), budget.real(1), budget.integer(2));

        Statement history(db, "SELECT previous_status, new_status, responsible_id, instant "
                              "FROM order_history WHERE order_id = ? ORDER BY position");
        history.bind(1, id);
        while (history.step()) {
            const auto instant = history.wideInteger(3);
            if (!std::in_range<std::time_t>(instant)) throw std::runtime_error("SQLite: instante inválido");
            result.history_.emplace_back(status(history.integer(0)), status(history.integer(1)),
                                         history.integer(2), static_cast<std::time_t>(instant));
        }
        return result;
    }

    static void writeChildren(sqlite3* db, int id, const ServiceOrder& order) {
        Statement parts(db, "INSERT INTO order_parts VALUES (?, ?, ?, ?)");
        parts.bind(1, id);
        sqlite3_int64 position = 0;
        for (const auto& part : order.parts()) {
            parts.bind(2, position++);
            parts.bind(3, part.description());
            parts.bind(4, part.quantity());
            parts.insertOne();
        }

        if (const auto budget = order.budget()) {
            Statement statement(db, "INSERT INTO order_budgets VALUES (?, ?, ?, ?)");
            statement.bind(1, id);
            statement.bind(2, budget->partsValue());
            statement.bind(3, budget->laborValue());
            statement.bind(4, budget->deadline());
            statement.insertOne();
        }

        Statement history(db, "INSERT INTO order_history VALUES (?, ?, ?, ?, ?, ?)");
        history.bind(1, id);
        position = 0;
        for (const auto& event : order.history()) {
            history.bind(2, position++);
            history.bind(3, static_cast<int>(event.previousState()));
            history.bind(4, static_cast<int>(event.newState()));
            history.bind(5, event.responsibleId());
            if (!std::in_range<sqlite3_int64>(event.instant())) {
                throw std::runtime_error("SQLite: instante fora do intervalo");
            }
            history.bind(6, static_cast<sqlite3_int64>(event.instant()));
            history.insertOne();
        }
    }

private:
    static OrderStatus status(int value) {
        if (value < 0 || value > 2) throw std::runtime_error("SQLite: estado inválido");
        return static_cast<OrderStatus>(value);
    }
};

class SqliteRepository::Body {
public:
    explicit Body(const std::string& path) {
        if (path.empty() || path.find('\0') != std::string::npos) {
            throw std::invalid_argument("SQLite: caminho inválido");
        }
        sqlite3* opened = nullptr;
        const int code = sqlite3_open_v2(path.c_str(), &opened,
                                        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
        db_.reset(opened);
        check(opened, code);
        check(opened, sqlite3_busy_timeout(opened, 5000));
        exec(opened, "PRAGMA foreign_keys = ON");

        Transaction initialization(opened, "BEGIN IMMEDIATE");
        {
            Statement version(opened, "PRAGMA user_version");
            if (!version.step()) throw std::runtime_error("SQLite: versão do esquema ausente");
            const int current = version.integer(0);
            if (current != 0 && current != 1) {
                throw std::runtime_error("SQLite: versão de esquema incompatível");
            }
            if (current == 0) {
                Statement collision(opened, "SELECT 1 FROM sqlite_schema "
                    "WHERE name COLLATE NOCASE IN ('orders', 'order_parts', 'order_budgets', "
                    "'order_history', 'orders_client', 'orders_mechanic', 'orders_status') LIMIT 1");
                if (collision.step()) {
                    throw std::runtime_error("SQLite: objetos do esquema sem versão reconhecida");
                }
            }
        }
        exec(opened, schema);
        exec(opened, "PRAGMA user_version = 1");
        initialization.commit();
    }

    int insert(const ServiceOrder& order) {
        const std::lock_guard lock(mutex_);
        auto* db = db_.get();
        Transaction transaction(db, "BEGIN IMMEDIATE");
        Statement statement(db, "INSERT INTO orders (client_id, mechanic_id, plate, model, "
                                "vehicle_year, diagnosis, labor, deadline, status) "
                                "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)");
        bindOrder(statement, order);
        statement.insertOne();
        const int id = static_cast<int>(sqlite3_last_insert_rowid(db));
        SqliteOrderMapper::writeChildren(db, id, order);
        transaction.commit();
        return id;
    }

    bool update(const ServiceOrder& order, std::optional<OrderStatus> expected = {}) {
        const std::lock_guard lock(mutex_);
        auto* db = db_.get();
        Transaction transaction(db, "BEGIN IMMEDIATE");
        if (expected) {
            Statement current(db, "SELECT status FROM orders WHERE id = ?");
            current.bind(1, order.id());
            if (!current.step() || current.integer(0) != static_cast<int>(*expected)) return false;
        }
        Statement statement(db, "UPDATE orders SET client_id = ?, mechanic_id = ?, plate = ?, "
                                "model = ?, vehicle_year = ?, diagnosis = ?, labor = ?, "
                                "deadline = ?, status = ? WHERE id = ?");
        bindOrder(statement, order);
        statement.bind(10, order.id());
        if (statement.write() != 1) {
            Statement exists(db, "SELECT 1 FROM orders WHERE id = ?");
            exists.bind(1, order.id());
            if (!exists.step()) throw std::out_of_range("SQLite: ordem inexistente");
            throw std::runtime_error("SQLite: atualização não gravou a ordem");
        }
        for (const auto* sql : {"DELETE FROM order_parts WHERE order_id = ?",
                                "DELETE FROM order_budgets WHERE order_id = ?",
                                "DELETE FROM order_history WHERE order_id = ?"}) {
            Statement remove(db, sql);
            remove.bind(1, order.id());
            remove.write();
        }
        {
            Statement remaining(db, "SELECT EXISTS(SELECT 1 FROM order_parts WHERE order_id = ?1) "
                                "OR EXISTS(SELECT 1 FROM order_budgets WHERE order_id = ?1) "
                                "OR EXISTS(SELECT 1 FROM order_history WHERE order_id = ?1)");
            remaining.bind(1, order.id());
            if (!remaining.step() || remaining.integer(0) != 0) {
                throw std::runtime_error("SQLite: dependentes da ordem não foram removidos");
            }
        }
        SqliteOrderMapper::writeChildren(db, order.id(), order);
        transaction.commit();
        return true;
    }

    std::vector<ServiceOrder> query(const char* filter = "", std::optional<int> argument = {}) const {
        const std::lock_guard lock(mutex_);
        auto* db = db_.get();
        Transaction transaction(db, "BEGIN");
        const auto sql = std::string("SELECT id, client_id, mechanic_id, plate, model, vehicle_year, "
                                     "diagnosis, labor, deadline, status FROM orders ") +
                         filter + " ORDER BY id";
        Statement statement(db, sql.c_str());
        if (argument) statement.bind(1, *argument);
        std::vector<ServiceOrder> orders;
        while (statement.step()) orders.push_back(SqliteOrderMapper::read(db, statement));
        transaction.commit();
        return orders;
    }

private:
    std::unique_ptr<sqlite3, decltype(&sqlite3_close_v2)> db_{nullptr, sqlite3_close_v2};
    mutable std::mutex mutex_;
};

SqliteRepository::SqliteRepository(const std::string& path) : body_(std::make_unique<Body>(path)) {}
SqliteRepository::~SqliteRepository() = default;

int SqliteRepository::insert(ServiceOrder order) { return body_->insert(order); }
void SqliteRepository::update(const ServiceOrder& order) { body_->update(order); }

bool SqliteRepository::updateIfState(const ServiceOrder& order, OrderStatus expected) {
    return body_->update(order, expected);
}

std::optional<ServiceOrder> SqliteRepository::findById(int id) const {
    auto orders = body_->query("WHERE id = ?", id);
    if (orders.empty()) return std::nullopt;
    return std::move(orders.front());
}

std::vector<ServiceOrder> SqliteRepository::listByState(OrderStatus status) const {
    return body_->query("WHERE status = ?", static_cast<int>(status));
}

std::vector<ServiceOrder> SqliteRepository::listByCustomer(int clientId) const {
    return body_->query("WHERE client_id = ?", clientId);
}

std::vector<ServiceOrder> SqliteRepository::listByMechanic(int mechanicId) const {
    return body_->query("WHERE mechanic_id = ?", mechanicId);
}

std::vector<ServiceOrder> SqliteRepository::listAll() const { return body_->query(); }

}  // namespace mecanica360
