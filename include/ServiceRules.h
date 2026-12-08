#pragma once

#include <expected>
#include <memory>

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

}  // namespace mecanica360
