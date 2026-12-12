/**
 * @file test_public_api.cpp
 * @brief Exercita fábricas, políticas e duração das dependências como consumidor da API pública.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>

#include <array>
#include <stdexcept>
#include <type_traits>

#include "ServiceOrderApi.h"
#include "../TemporaryDirectory.h"

using namespace mecanica360;

namespace {

const User mechanic(7, "Mecânico", Role::Mechanic);
const User stockroom(5, "Almoxarife", Role::Stockroom);
const User customer(10, "Cliente", Role::Customer);
const User manager(1, "Gerente", Role::Manager);

OpeningData opening() {
    return {10, Vehicle("ABC1D23", "Gol", 2020), "Freios",
            {NecessaryPart("Pastilha", 4)}, 300, 3};
}

class TestView final : public IServiceOrderView {
public:
    int run(IServiceOrderService& service, const ApplicationSettings& settings) override {
        CHECK(settings.brand == "Mecânica360");
        auto opened = service.openSO(mechanic, opening());
        REQUIRE(opened);
        auto rejected = service.openSO(mechanic, opening());
        REQUIRE(rejected);
        CHECK(service.searchNewSO(stockroom).value().size() == 2);
        REQUIRE(service.sendBudget(stockroom, *opened, Budget(50, 15, 2)));
        REQUIRE(service.rejectDueLackOfStock(stockroom, *rejected));
        CHECK(service.searchNewSO(stockroom).value().empty());
        CHECK(service.checkSO(customer).value().size() == 1);
        CHECK(service.checkSO(manager).value().size() == 2);
        CHECK(service.checkSO(mechanic).value().size() == 2);
        const auto stockroomList = service.checkSO(stockroom);
        REQUIRE_FALSE(stockroomList);
        CHECK(stockroomList.error() == OrderError::AcessDenied);
        const auto customerDetail = service.checkSOById(customer, *rejected);
        REQUIRE_FALSE(customerDetail);
        CHECK(customerDetail.error() == OrderError::AcessDenied);
        CHECK(service.listRejectedDueLackOfStock(manager).value().size() == 1);
        return 42;
    }
};

class TestViewFactory final : public IViewFactory {
    std::unique_ptr<IServiceOrderView> create(const ApplicationSettings&) const override {
        return std::make_unique<TestView>();
    }
};

class MissingServiceFactory final : public IServiceFactory {
    std::unique_ptr<IServiceOrderService> create(ServiceOrderRepository&) const override {
        return nullptr;
    }
};

class MissingRepositoryFactory final : public IRepositoryFactory {
    std::unique_ptr<ServiceOrderRepository> create(const ApplicationSettings&) const override {
        return nullptr;
    }
};

class CustomRepositoryFactory final : public IRepositoryFactory {
public:
    mutable bool called = false;

    std::unique_ptr<ServiceOrderRepository> create(const ApplicationSettings&) const override {
        called = true;
        ApplicationSettings settings;
        settings.repository = RepositoryKind::Memory;
        return defaultRepositoryFactory().create(settings);
    }
};

}  // namespace

TEST_CASE("Fabricas da API criam repositorios em memoria e SQLite", "[api][factory]") {
    static_assert(std::has_virtual_destructor_v<IServiceOrderService>);
    static_assert(std::has_virtual_destructor_v<ServiceOrderRepository>);
    static_assert(std::has_virtual_destructor_v<IServiceOrderView>);
    static_assert(std::is_abstract_v<IServiceOrderService>);

    fx::TemporaryDirectory dir;
    ApplicationSettings settings;
    settings.sqlitePath = (dir.path / "orders.sqlite").string();
    SECTION("Memória") { settings.repository = RepositoryKind::Memory; }
    SECTION("SQLite") { settings.repository = RepositoryKind::Sqlite; }
    int id;
    {
        auto repository = defaultRepositoryFactory().create(settings);
        REQUIRE(repository);
        auto service = defaultServiceFactory().create(*repository);
        REQUIRE(service);
        auto opened = service->openSO(mechanic, opening());
        REQUIRE(opened);
        id = *opened;
        CHECK(id > 0);
    }
    auto reopened = defaultRepositoryFactory().create(settings);
    CHECK(reopened->findById(id).has_value() == (settings.repository != RepositoryKind::Memory));
}

TEST_CASE("Fabrica padrão persiste em SQLite sem selecionar um backend", "[api][factory]") {
    fx::TemporaryDirectory dir;
    ApplicationSettings settings;
    settings.sqlitePath = (dir.path / "default.sqlite").string();
    int id;
    {
        auto repository = defaultRepositoryFactory().create(settings);
        auto service = defaultServiceFactory().create(*repository);
        const auto opened = service->openSO(mechanic, opening());
        REQUIRE(opened);
        id = *opened;
    }
    REQUIRE(std::filesystem::is_regular_file(settings.sqlitePath));
    auto reopened = defaultRepositoryFactory().create(settings);
    const auto order = reopened->findById(id);
    REQUIRE(order);
    CHECK(order->clientId() == opening().clientId);
}

TEST_CASE("Fabrica padrão rejeita o valor legado do backend de arquivo", "[api][factory]") {
    fx::TemporaryDirectory dir;
    ApplicationSettings settings;
    settings.repository = static_cast<RepositoryKind>(0);
    settings.sqlitePath = (dir.path / "orders.sqlite").string();
    CHECK_THROWS_AS(defaultRepositoryFactory().create(settings), std::invalid_argument);
    CHECK_FALSE(std::filesystem::exists(settings.sqlitePath));
}

TEST_CASE("Fabrica padrao rejeita repositorio desconhecido", "[api][factory]") {
    ApplicationSettings settings;
    settings.repository = static_cast<RepositoryKind>(-1);
    CHECK_THROWS_AS(defaultRepositoryFactory().create(settings), std::invalid_argument);
}

TEST_CASE("IoC executa os quatro casos de uso e aceita substituicao", "[api][ioc]") {
    fx::TemporaryDirectory dir;
    ApplicationSettings settings;
    settings.repository = RepositoryKind::Sqlite;
    settings.sqlitePath = (dir.path / "orders.sqlite").string();
    const TestViewFactory view;
    SECTION("Configuração padrão das fábricas, com SQLite") {
        CHECK(runApplication(view, settings) == 42);
        auto repository = defaultRepositoryFactory().create(settings);
        CHECK(repository->listAll().size() == 2);
    }
    SECTION("Cliente fornece fábrica de memória") {
        const CustomRepositoryFactory custom;
        CHECK(runApplication(view, settings, custom) == 42);
        CHECK(custom.called);
        CHECK_FALSE(std::filesystem::exists(settings.sqlitePath));
    }
}

TEST_CASE("IoC rejeita dependencias ausentes", "[api][ioc]") {
    ApplicationSettings settings;
    settings.repository = RepositoryKind::Memory;
    const TestViewFactory view;
    CHECK_THROWS_AS(runApplication(view, settings, MissingRepositoryFactory{}), std::logic_error);
    CHECK_THROWS_AS(runApplication(view, settings, defaultRepositoryFactory(), MissingServiceFactory{}),
                    std::logic_error);
}

namespace {

struct ExecutionLog {
    std::array<char, 3> destruction{};
    std::size_t count = 0;

    void append(char component) noexcept { destruction[count++] = component; }
};

class LifetimeRepository final : public ServiceOrderRepository {
public:
    explicit LifetimeRepository(ExecutionLog& log) : log_(log) {}
    ~LifetimeRepository() override { log_.append('R'); }

    int insert(ServiceOrder) override { return 123; }
    void update(const ServiceOrder&) override {}
    bool updateIfState(const ServiceOrder&, OrderStatus) override { return false; }
    std::optional<ServiceOrder> findById(int) const override { return {}; }
    std::vector<ServiceOrder> listAll() const override { return {}; }
    std::vector<ServiceOrder> listByCustomer(int) const override { return {}; }
    std::vector<ServiceOrder> listByMechanic(int) const override { return {}; }
    std::vector<ServiceOrder> listByState(OrderStatus) const override { return {}; }

private:
    ExecutionLog& log_;
};

class LifetimeRepositoryFactory final : public IRepositoryFactory {
public:
    explicit LifetimeRepositoryFactory(ExecutionLog& log) : log_(log) {}

    std::unique_ptr<ServiceOrderRepository> create(const ApplicationSettings&) const override {
        return std::make_unique<LifetimeRepository>(log_);
    }

private:
    ExecutionLog& log_;
};

class LifetimeService final : public IServiceOrderService {
public:
    LifetimeService(std::unique_ptr<IServiceOrderService> delegate, ExecutionLog& log)
        : delegate_(std::move(delegate)), log_(log) {}
    ~LifetimeService() override { log_.append('S'); }

    std::expected<int, OrderError> openSO(const User& user, const OpeningData& data) override {
        return delegate_->openSO(user, data);
    }

    std::expected<std::vector<ServiceOrder>, OrderError> searchNewSO(const User& user) override {
        return delegate_->searchNewSO(user);
    }

    std::expected<void, OrderError> sendBudget(const User& user, int id, const Budget& budget) override {
        return delegate_->sendBudget(user, id, budget);
    }

    std::expected<void, OrderError> rejectDueLackOfStock(const User& user, int id) override {
        return delegate_->rejectDueLackOfStock(user, id);
    }

    std::expected<ServiceOrder, OrderError> checkSO(const User& user, int id) override {
        return delegate_->checkSO(user, id);
    }

    std::expected<std::vector<ServiceOrder>, OrderError> checkSO(const User& user) override {
        return delegate_->checkSO(user);
    }

    std::expected<ServiceOrder, OrderError> checkSOById(const User& user, int id) override {
        return delegate_->checkSOById(user, id);
    }

    std::expected<std::vector<ServiceOrder>, OrderError> listRejectedDueLackOfStock(
        const User& user) override {
        return delegate_->listRejectedDueLackOfStock(user);
    }

private:
    std::unique_ptr<IServiceOrderService> delegate_;
    ExecutionLog& log_;
};

class LifetimeServiceFactory final : public IServiceFactory {
public:
    explicit LifetimeServiceFactory(ExecutionLog& log) : log_(log) {}

    std::unique_ptr<IServiceOrderService> create(ServiceOrderRepository& repository) const override {
        return std::make_unique<LifetimeService>(defaultServiceFactory().create(repository), log_);
    }

private:
    ExecutionLog& log_;
};

class LifetimeView final : public IServiceOrderView {
public:
    LifetimeView(ExecutionLog& log, bool fail) : log_(log), fail_(fail) {}
    ~LifetimeView() override { log_.append('V'); }

    int run(IServiceOrderService& service, const ApplicationSettings& settings) override {
        CHECK(settings.companyName == ApplicationSettings{}.companyName);
        CHECK(service.openSO(mechanic, opening()).value() == 123);
        if (fail_) throw std::runtime_error("Falha da apresentação");
        return 7;
    }

private:
    ExecutionLog& log_;
    bool fail_;
};

class LifetimeViewFactory final : public IViewFactory {
public:
    explicit LifetimeViewFactory(ExecutionLog& log) : log_(log) {}
    bool fail = false;

    std::unique_ptr<IServiceOrderView> create(const ApplicationSettings&) const override {
        return std::make_unique<LifetimeView>(log_, fail);
    }

private:
    ExecutionLog& log_;
};

class MissingViewFactory final : public IViewFactory {
    std::unique_ptr<IServiceOrderView> create(const ApplicationSettings&) const override {
        return nullptr;
    }
};

}  // namespace

TEST_CASE("IoC gerencia a vida de componentes fornecidos pelo cliente", "[api][ioc]") {
    ExecutionLog log;
    LifetimeViewFactory view(log);
    const LifetimeRepositoryFactory repository(log);
    const LifetimeServiceFactory service(log);
    SECTION("Término normal") {
        CHECK(runApplication(view, {}, repository, service) == 7);
    }
    SECTION("Falha da apresentação") {
        view.fail = true;
        CHECK_THROWS_WITH(runApplication(view, {}, repository, service), "Falha da apresentação");
    }
    CHECK(log.count == 3);
    CHECK(log.destruction == std::array<char, 3>{'V', 'S', 'R'});
}

TEST_CASE("IoC valida a configuracao e exige uma apresentacao", "[api][ioc]") {
    ApplicationSettings settings;
    settings.repository = RepositoryKind::Memory;
    CHECK_THROWS_AS(runApplication(MissingViewFactory{}, settings), std::logic_error);
    settings.brand.clear();
    CHECK_THROWS_AS(runApplication(MissingViewFactory{}, settings), std::invalid_argument);
}

TEST_CASE("IoC delega a validação da persistência à fábrica fornecida", "[api][ioc][audit]") {
    ApplicationSettings settings;
    settings.repository = RepositoryKind::Sqlite;
    settings.sqlitePath.clear();
    const CustomRepositoryFactory custom;
    const TestViewFactory view;
    CHECK(runApplication(view, settings, custom) == 42);
    CHECK(custom.called);
    CHECK_THROWS_AS(runApplication(view, settings), std::invalid_argument);
}

namespace {

class ClientOpeningValidator final : public IOpeningValidator {
public:
    std::expected<void, OrderError> validate(const OpeningData& data) const override {
        if (data.clientId != 11) return std::unexpected(OrderError::InvalidData);
        return {};
    }
};

class ClientBudgetValidator final : public IBudgetValidator {
public:
    std::expected<void, OrderError> validate(const Budget& budget) const override {
        if (budget.total() > 100.0) return std::unexpected(OrderError::InvalidData);
        return {};
    }
};

class ClientAccessPolicy final : public IAccessPolicy {
public:
    bool allows(const User& user, Operation operation) const override {
        if (operation == Operation::Open || operation == Operation::List) {
            return user.role() == Role::Manager;
        }
        return user.role() == Role::Stockroom;
    }

    bool canView(const User& user, const ServiceOrder& order) const override {
        return user.role() == Role::Manager && order.clientId() == 11;
    }
};

class ClientRulesView final : public IServiceOrderView {
public:
    int run(IServiceOrderService& service, const ApplicationSettings&) override {
        const auto unauthorized = service.openSO(mechanic, opening());
        REQUIRE_FALSE(unauthorized);
        CHECK(unauthorized.error() == OrderError::AcessDenied);
        const auto invalid = service.openSO(manager, opening());
        REQUIRE_FALSE(invalid);
        CHECK(invalid.error() == OrderError::InvalidData);
        auto data = opening();
        data.clientId = 11;
        const auto opened = service.openSO(manager, data);
        REQUIRE(opened.has_value());
        const auto visible = service.checkSO(manager);
        REQUIRE(visible.has_value());
        REQUIRE(visible->size() == 1);
        CHECK(visible->front().clientId() == 11);
        const auto invalidBudget = service.sendBudget(stockroom, *opened, Budget(110, 0, 1));
        REQUIRE_FALSE(invalidBudget);
        CHECK(invalidBudget.error() == OrderError::InvalidData);
        REQUIRE(service.sendBudget(stockroom, *opened, Budget(50, 0, 1)).has_value());
        return 19;
    }
};

class ClientRulesViewFactory final : public IViewFactory {
    std::unique_ptr<IServiceOrderView> create(const ApplicationSettings&) const override {
        return std::make_unique<ClientRulesView>();
    }
};

}  // namespace

TEST_CASE("Cliente injeta validadores e política no serviço padrão", "[api][ioc][rules]") {
    const fx::TemporaryDirectory dir;
    ApplicationSettings settings;
    settings.repository = RepositoryKind::Sqlite;
    settings.sqlitePath = (dir.path / "client.sqlite").string();

    auto repository = defaultRepositoryFactory().create(settings);
    REQUIRE(defaultServiceFactory().create(*repository)->openSO(mechanic, opening()).has_value());

    const auto factory = makeServiceFactory({
        std::make_shared<ClientOpeningValidator>(),
        std::make_shared<ClientBudgetValidator>(),
        std::make_shared<ClientAccessPolicy>(),
    });
    CHECK(runApplication(ClientRulesViewFactory{}, settings, defaultRepositoryFactory(), *factory) == 19);

    const auto orders = repository->listAll();
    REQUIRE(orders.size() == 2);
    CHECK(orders.front().state() == OrderStatus::PendingBudget);
    CHECK(orders.back().state() == OrderStatus::PendingAcceptance);
    REQUIRE(orders.back().history().size() == 1);
    CHECK(orders.back().history().front().responsibleId() == stockroom.id());
}

namespace {

/// Política estática que delega às regras padrão, como no exemplo cliente_qt.
struct WorkshopAccess {
    static bool allows(const User& user, Operation operation) {
        return DefaultServicePolicy{}.allows(user, operation);
    }
    static bool canView(const User& user, const ServiceOrder& order) {
        return DefaultServicePolicy{}.canView(user, order);
    }
};

}  // namespace

TEST_CASE("Política estática da oficina permite ao Mecânico abrir a OS", "[api][ioc][rules]") {
    ApplicationSettings settings;
    settings.repository = RepositoryKind::Memory;
    auto repository = defaultRepositoryFactory().create(settings);
    const auto factory = makeServiceFactory<void, void, WorkshopAccess>();
    auto service = factory->create(*repository);

    const auto opened = service->openSO(mechanic, opening());
    REQUIRE(opened);
    REQUIRE(service->sendBudget(stockroom, *opened, Budget(50, 15, 2)));
    CHECK(service->checkSOById(mechanic, *opened).value().state() == OrderStatus::PendingAcceptance);
    CHECK(service->checkSO(manager).value().size() == 1);

    const auto denied = service->openSO(manager, opening());
    REQUIRE_FALSE(denied);
    CHECK(denied.error() == OrderError::AcessDenied);
}
