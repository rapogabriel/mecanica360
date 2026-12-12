/**
 * @file ServiceRules.h
 * @brief Define políticas de acesso e validadores substituíveis para abertura e orçamento.
 */

#pragma once

#include <expected>
#include <memory>
#include <concepts>

#include "ComponentExport.h"

namespace mecanica360 {

class User;
class Budget;
class ServiceOrder;
struct OpeningData;
enum class OrderError;

enum class Operation { Open, ListPending, SendBudget, RejectLackOfStock, Find, List, ListRejected };

/// @brief Validação dos dados de abertura após a autorização.
class IOpeningValidator {
public:
    virtual ~IOpeningValidator() = default;
    virtual std::expected<void, OrderError> validate(const OpeningData& data) const = 0;
};

/// @brief Validação do orçamento após a autorização.
class IBudgetValidator {
public:
    virtual ~IBudgetValidator() = default;
    virtual std::expected<void, OrderError> validate(const Budget& budget) const = 0;
};

/// @brief Autorização da operação e visibilidade dos registros nas consultas.
class IAccessPolicy {
public:
    virtual ~IAccessPolicy() = default;
    virtual bool allows(const User& user, Operation operation) const = 0;
    virtual bool canView(const User& user, const ServiceOrder& order) const = 0;
};

/// @brief Regras opcionais. Um ponteiro vazio seleciona a regra padrão correspondente.
struct ServiceRules {
    std::shared_ptr<const IOpeningValidator> openingValidator;
    std::shared_ptr<const IBudgetValidator> budgetValidator;
    std::shared_ptr<const IAccessPolicy> accessPolicy;
};

/// @brief Contrato estrutural para as regras selecionadas pelo tipo na compilação.
template <typename Policy>
concept ServicePolicy = requires(const Policy& policy, const User& user,
                                 const ServiceOrder& order, Operation operation,
                                 const OpeningData& opening, const Budget& budget) {
    { policy.allows(user, operation) } -> std::convertible_to<bool>;
    { policy.canView(user, order) } -> std::convertible_to<bool>;
    { policy.validateOpening(opening) } -> std::same_as<std::expected<void, OrderError>>;
    { policy.validateBudget(budget) } -> std::same_as<std::expected<void, OrderError>>;
};

/// @brief Política padrão de acesso por perfil e validação.
struct M360_BUSINESS_API DefaultServicePolicy {
    bool allows(const User& user, Operation operation) const;
    bool canView(const User& user, const ServiceOrder& order) const;
    std::expected<void, OrderError> validateOpening(const OpeningData& data) const;
    std::expected<void, OrderError> validateBudget(const Budget& budget) const;
};

/// @brief Política alternativa de demonstração: permite operações e visibilidade.
/// @details Serve como ponto de partida para políticas próprias escolhidas em compilação.
struct M360_BUSINESS_API ExampleOpenAccessPolicy {
    constexpr bool allows(const User&, Operation) const { return true; }
    constexpr bool canView(const User&, const ServiceOrder&) const { return true; }
    std::expected<void, OrderError> validateOpening(const OpeningData&) const;
    std::expected<void, OrderError> validateBudget(const Budget&) const;
};

/// @brief Adapta a política selecionada em compilação às interfaces do serviço.
template <ServicePolicy Policy>
class StaticServicePolicy final : public IOpeningValidator,
                                  public IBudgetValidator,
                                  public IAccessPolicy {
public:
    std::expected<void, OrderError> validate(const OpeningData& data) const override {
        return policy_.validateOpening(data);
    }
    std::expected<void, OrderError> validate(const Budget& budget) const override {
        return policy_.validateBudget(budget);
    }
    bool allows(const User& user, Operation operation) const override {
        return policy_.allows(user, operation);
    }
    bool canView(const User& user, const ServiceOrder& order) const override {
        return policy_.canView(user, order);
    }
private:
    Policy policy_;
};

}  // namespace mecanica360
