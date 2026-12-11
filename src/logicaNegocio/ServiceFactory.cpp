#include "IServiceFactory.h"

#include <utility>

#include "ServiceOrderService.h"

namespace mecanica360 {
namespace {

#if defined(M360_USE_EXAMPLE_POLICY)
using BuiltServicePolicy = ExampleOpenAccessPolicy;
#else
using BuiltServicePolicy = DefaultServicePolicy;
#endif

static_assert(ServicePolicy<BuiltServicePolicy>);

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
    static const ServiceFactory factory([] {
        auto policy = std::make_shared<const StaticServicePolicy<BuiltServicePolicy>>();
        return ServiceRules{policy, policy, policy};
    }());
    return factory;
}

std::unique_ptr<IServiceFactory> makeServiceFactory(ServiceRules rules) {
    return std::make_unique<ServiceFactory>(std::move(rules));
}

}  // namespace mecanica360
