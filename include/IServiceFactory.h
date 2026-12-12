/**
 * @file IServiceFactory.h
 * @brief Define como criar o serviço sobre o repositório fornecido pelo cliente.
 */

#pragma once

#include <concepts>
#include <memory>
#include <utility>

#include "ComponentExport.h"
#include "ServiceRules.h"

namespace mecanica360 {

class IServiceOrderService;
class ServiceOrderRepository;

/// @brief Cria serviços que usam a persistência injetada pelo cliente ou framework.
class IServiceFactory {
public:
    virtual ~IServiceFactory() = default;

    /// @return Um serviço de propriedade do chamador.
    /// @pre O repositório deve sobreviver ao serviço. Sua posse permanece com o chamador.
    virtual std::unique_ptr<IServiceOrderService> create(ServiceOrderRepository& repository) const = 0;

protected:
    IServiceFactory() = default;
};

/// @brief Fábrica do serviço com as regras padrão. A referência tem duração de processo.
M360_BUSINESS_API const IServiceFactory& defaultServiceFactory();

/// @brief Cria a fábrica do serviço padrão com regras fornecidas pelo cliente.
/// @details Os serviços compartilham a posse das regras com a fábrica.
/// @hidecallergraph
M360_BUSINESS_API std::unique_ptr<IServiceFactory> makeServiceFactory(ServiceRules rules);

/// @brief Seleciona pelo tipo as regras do cliente, sem recompilar a biblioteca.
/// @hidecallergraph
template<ServicePolicy Policy>
std::unique_ptr<IServiceFactory> makeServiceFactory() {
    auto adapter = std::make_shared<const StaticServicePolicy<Policy>>();
    return makeServiceFactory(ServiceRules{adapter, adapter, adapter});
}

namespace detail {

template<class Policy, class Input>
concept StaticValidator = requires(const Input& input) {
    { Policy::validate(input) } -> std::same_as<std::expected<void, OrderError>>;
};

template<class Policy>
concept StaticAccessPolicy = requires(const User& user, Operation operation, const ServiceOrder& order) {
    { Policy::allows(user, operation) } -> std::same_as<bool>;
    { Policy::canView(user, order) } -> std::same_as<bool>;
};

template<class Policy, class Input, class Contract>
class ValidatorAdapter final : public Contract {
public:
    std::expected<void, OrderError> validate(const Input& input) const override {
        return Policy::validate(input);
    }
};

template<class Policy>
class AccessPolicyAdapter final : public IAccessPolicy {
public:
    bool allows(const User& user, Operation operation) const override {
        return Policy::allows(user, operation);
    }

    bool canView(const User& user, const ServiceOrder& order) const override {
        return Policy::canView(user, order);
    }
};

}  // namespace detail

/// @brief Cria uma fábrica com políticas selecionadas pelo cliente em compilação.
/// @tparam Opening Tipo com operação estática de validação de OpeningData, ou void para o padrão.
/// @tparam BudgetPolicy Tipo com operação estática de validação de Budget, ou void para o padrão.
/// @tparam Access Tipo com operações estáticas de autorização e visibilidade, ou void para o padrão.
/// @details A adaptação usa os contratos existentes. As transições continuam no serviço compartilhado.
/// @hidecallergraph
template<class Opening = void, class BudgetPolicy = void, class Access = void>
    requires (!ServicePolicy<Opening> || !std::same_as<BudgetPolicy, void> ||
              !std::same_as<Access, void>) &&
             (std::same_as<Opening, void> || detail::StaticValidator<Opening, OpeningData>) &&
             (std::same_as<BudgetPolicy, void> || detail::StaticValidator<BudgetPolicy, Budget>) &&
             (std::same_as<Access, void> || detail::StaticAccessPolicy<Access>)
std::unique_ptr<IServiceFactory> makeServiceFactory() {
    ServiceRules rules;
    if constexpr (!std::same_as<Opening, void>) {
        rules.openingValidator =
            std::make_shared<detail::ValidatorAdapter<Opening, OpeningData, IOpeningValidator>>();
    }
    if constexpr (!std::same_as<BudgetPolicy, void>) {
        rules.budgetValidator =
            std::make_shared<detail::ValidatorAdapter<BudgetPolicy, Budget, IBudgetValidator>>();
    }
    if constexpr (!std::same_as<Access, void>) {
        rules.accessPolicy = std::make_shared<detail::AccessPolicyAdapter<Access>>();
    }
    return makeServiceFactory(std::move(rules));
}

}  // namespace mecanica360
