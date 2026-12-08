#include "IServiceFactory.h"

#include <utility>

#include "ServiceOrderService.h"

namespace mecanica360 {
namespace {

class ServiceFactory final : public IServiceFactory {
public:
    explicit ServiceFactory(ServiceRules rules = {}) : rules_(std::move(rules)) {}

    std::unique_ptr<IServiceOrderService> create(ServiceOrderRepository& repository) const override {
        return std::make_unique<ServiceOrderService>(repository, rules_);
    }

private:
    ServiceRules rules_;
};

}  // namespace

const IServiceFactory& defaultServiceFactory() {
    static const ServiceFactory factory;
    return factory;
}

std::unique_ptr<IServiceFactory> makeServiceFactory(ServiceRules rules) {
    return std::make_unique<ServiceFactory>(std::move(rules));
}

}  // namespace mecanica360
