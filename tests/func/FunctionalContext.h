#pragma once

#include <catch2/catch_test_macros.hpp>

#include "ServiceOrderApi.h"
#include "../Fixtures.h"
#include "../TemporaryDirectory.h"

namespace fx {

class FunctionalContext {
public:
    explicit FunctionalContext(RepositoryKind kind) {
        ApplicationSettings settings;
        settings.repository = kind;
        settings.sqlitePath = (directory_.path / "orders.db").string();
        settings.dataPath = (directory_.path / "orders.dat").string();
        settings.indexPath = (directory_.path / "orders.idx").string();
        repository_ = defaultRepositoryFactory().create(settings);
        service_ = defaultServiceFactory().create(*repository_);
    }

    IServiceOrderService& service() { return *service_; }

private:
    TemporaryDirectory directory_;
    std::unique_ptr<ServiceOrderRepository> repository_;
    std::unique_ptr<IServiceOrderService> service_;
};

inline int seed(IServiceOrderService& service, int clientId, int mechanicId,
                OrderStatus status = OrderStatus::PendingBudget) {
    auto opened = service.openSO(mechanic(mechanicId), validOpening(clientId));
    REQUIRE(opened);
    const int id = *opened;
    if (status == OrderStatus::PendingAcceptance) {
        REQUIRE(service.sendBudget(stockroom(), id, Budget(800.0, 300.0, 3)));
    } else if (status == OrderStatus::RejectedLackOfStock) {
        REQUIRE(service.rejectDueLackOfStock(stockroom(), id));
    }
    return id;
}

inline Snapshot snapOf(IServiceOrderService& service, int id) {
    return snap(service.checkSOById(manager(), id).value());
}

}  // namespace fx
