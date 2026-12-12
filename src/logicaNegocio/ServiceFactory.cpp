/**
 * @file ServiceFactory.cpp
 * @brief Vincula políticas de compilação ou regras injetadas à implementação do serviço.
 */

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

/// @brief Retém as regras escolhidas pelo cliente para criar serviços com a mesma política.
class ServiceFactory final : public IServiceFactory {
public:
    /// @brief Recebe os validadores e a política sem vinculá-los a um repositório.
    explicit ServiceFactory(ServiceRules rules = {}) : rules_(std::move(rules)) {}

    /// @brief Injeta o repositório por referência e copia as regras para o serviço.
    /// @pre O repositório deve sobreviver ao serviço.
    std::unique_ptr<IServiceOrderService> create(ServiceOrderRepository& repository) const override {
        return std::make_unique<ServiceOrderService>(repository, rules_);
    }

private:
    ServiceRules rules_;
};

}  // namespace

/// @brief Compartilha um adaptador da política selecionada na compilação entre validação e autorização.
const IServiceFactory& defaultServiceFactory() {
    static const ServiceFactory factory([] {
        auto policy = std::make_shared<const StaticServicePolicy<BuiltServicePolicy>>();
        return ServiceRules{policy, policy, policy};
    }());
    return factory;
}

/// @brief Entrega uma fábrica própria ao cliente sem modificar a política da fábrica padrão.
std::unique_ptr<IServiceFactory> makeServiceFactory(ServiceRules rules) {
    return std::make_unique<ServiceFactory>(std::move(rules));
}

}  // namespace mecanica360
