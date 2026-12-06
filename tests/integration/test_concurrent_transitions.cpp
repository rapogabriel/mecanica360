#include <catch2/catch_test_macros.hpp>
#include <barrier>
#include <future>

#include "ServiceOrderApi.h"
#include "../Fixtures.h"
#include "../TemporaryDirectory.h"

using namespace fx;

namespace {
class CoordinatedRepository final : public ServiceOrderRepository {
public:
    CoordinatedRepository(ServiceOrderRepository& repository, std::barrier<>& reads)
        : repository_(repository), reads_(reads) {}

    int insert(ServiceOrder order) override { return repository_.insert(std::move(order)); }
    void update(const ServiceOrder& order) override { repository_.update(order); }
    bool updateIfState(const ServiceOrder& order, OrderStatus expected) override {
        return repository_.updateIfState(order, expected);
    }
    std::optional<ServiceOrder> findById(int id) const override {
        auto found = repository_.findById(id);
        reads_.arrive_and_wait();
        return found;
    }
    std::vector<ServiceOrder> listByState(OrderStatus status) const override {
        return repository_.listByState(status);
    }
    std::vector<ServiceOrder> listByCustomer(int id) const override {
        return repository_.listByCustomer(id);
    }
    std::vector<ServiceOrder> listByMechanic(int id) const override {
        return repository_.listByMechanic(id);
    }
    std::vector<ServiceOrder> listAll() const override { return repository_.listAll(); }

private:
    ServiceOrderRepository& repository_;
    std::barrier<>& reads_;
};
}

TEST_CASE("Transicoes concorrentes confirmam apenas um resultado", "[concurrency]") {
    TemporaryDirectory dir;
    ApplicationSettings settings;
    settings.sqlitePath = (dir.path / "orders.db").string();
    settings.dataPath = (dir.path / "orders.dat").string();
    settings.indexPath = (dir.path / "orders.idx").string();

    SECTION("SQLite com conexoes independentes") { settings.repository = RepositoryKind::Sqlite; }
    SECTION("Arquivo com instancias independentes") { settings.repository = RepositoryKind::File; }
    SECTION("Memoria com armazenamento compartilhado") { settings.repository = RepositoryKind::Memory; }
    auto first = defaultRepositoryFactory().create(settings);
    auto second = settings.repository == RepositoryKind::Memory
        ? nullptr : defaultRepositoryFactory().create(settings);
    const int id = seed(*first, 10, 7);
    std::barrier reads(2);
    CoordinatedRepository a(*first, reads);
    CoordinatedRepository b(second ? *second : *first, reads);
    auto budgetService = defaultServiceFactory().create(a);
    auto rejectionService = defaultServiceFactory().create(b);
    auto quote = std::async(std::launch::async, [&] {
        return budgetService->sendBudget(stockroom(31), id, Budget(100, 50, 2));
    });
    auto reject = std::async(std::launch::async, [&] {
        return rejectionService->rejectDueLackOfStock(stockroom(32), id);
    });

    const auto quoted = quote.get();
    const auto rejected = reject.get();
    REQUIRE(quoted.has_value() != rejected.has_value());
    CHECK((quoted ? rejected.error() : quoted.error()) == OrderError::InvalidTransition);

    const auto saved = first->findById(id).value();
    const auto expected = quoted ? OrderStatus::PendingAcceptance : OrderStatus::RejectedLackOfStock;
    CHECK(saved.state() == expected);
    CHECK(saved.budget().has_value() == quoted.has_value());
    if (quoted) CHECK(saved.budget()->total() == 150);
    REQUIRE(saved.history().size() == 1);
    CHECK(saved.history().front().previousState() == OrderStatus::PendingBudget);
    CHECK(saved.history().front().newState() == expected);
    CHECK(saved.history().front().responsibleId() == (quoted ? 31 : 32));
}
