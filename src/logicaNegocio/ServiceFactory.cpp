#include "IServiceFactory.h"

#include "ServiceOrderService.h"

namespace mecanica360 {
namespace {

class ServiceFactory final : public IServiceFactory {
    std::unique_ptr<IServiceOrderService> create(ServiceOrderRepository& repository) const override {
        return std::make_unique<ServiceOrderService>(repository);
    }
};

}  // namespace

const IServiceFactory& defaultServiceFactory() {
    static const ServiceFactory factory;
    return factory;
}

}  // namespace mecanica360
