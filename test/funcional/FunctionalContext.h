/**
 * @file FunctionalContext.h
 * @brief Prepara o serviço e o armazenamento dos cenários funcionais dos quatro casos de uso.
 */

#pragma once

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
        repository_ = defaultRepositoryFactory().create(settings);
        service_ = defaultServiceFactory().create(*repository_);
    }

    IServiceOrderService& service() { return *service_; }
    ServiceOrderRepository& repository() { return *repository_; }

private:
    TemporaryDirectory directory_;
    std::unique_ptr<ServiceOrderRepository> repository_;
    std::unique_ptr<IServiceOrderService> service_;
};

inline Snapshot snapOf(IServiceOrderService& service, int id) {
    return snap(service.checkSOById(manager(), id).value());
}

}  // namespace fx
