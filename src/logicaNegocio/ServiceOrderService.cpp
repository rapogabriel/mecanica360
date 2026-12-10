/**
 * @file ServiceOrderService.cpp
 * @brief Implementação do serviço de regras de negócio para ordens de serviço.
 */

#include "ServiceOrderService.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>
#include <utility>

namespace mecanica360 {

namespace {

/**
 * @brief Verifica se uma string está vazia ou contém apenas espaços em branco.
 *
 * @param s String a ser avaliada.
 * @return `true` se a string estiver em branco; `false` caso contrário.
 */
bool isBlank(const std::string& s) {
    return std::all_of(s.begin(), s.end(),
                       [](unsigned char c) { return std::isspace(c) != 0; });
}

/**
 * @brief Verifica se um valor de ponto flutuante é finito e não negativo.
 *
 * @param v Valor numérico a ser validado.
 * @return `true` se `v` for finito e maior ou igual a zero; `false` caso contrário.
 */
bool nonNegative(double v) { return std::isfinite(v) && v >= 0.0; }

/**
 * @brief Valida os dados necessários para a abertura de uma ordem de serviço.
 *
 * Exige identificador de cliente positivo, placa e diagnóstico preenchidos,
 * ao menos uma peça válida (descrição não vazia e quantidade positiva),
 * valor de mão de obra não negativo e prazo positivo.
 *
 * @param d Estrutura com os dados de abertura da ordem.
 * @return `true` se todos os critérios forem atendidos; `false` caso contrário.
 */
bool validOpening(const OpeningData& d) {
    if (d.clientId <= 0) return false;
    if (isBlank(d.vehicle.plate())) return false;
    if (isBlank(d.diagnosis)) return false;
    if (d.parts.empty()) return false;
    for (const auto& p : d.parts) {
        if (isBlank(p.description()) || p.quantity() <= 0) return false;
    }
    return nonNegative(d.labor) && d.deadline > 0;
}

/**
 * @brief Valida os valores e o prazo de um orçamento.
 *
 * @param b Orçamento a ser verificado.
 * @return `true` se os valores de peças e mão de obra forem não negativos e o prazo for positivo.
 */
bool validBudget(const Budget& b) {
    return nonNegative(b.partsValue()) && nonNegative(b.laborValue()) && b.deadline() > 0;
}

/**
 * @brief Verifica se um usuário tem permissão para visualizar uma ordem de serviço específica.
 *
 * @param user Usuário que solicita o acesso.
 * @param so Ordem de serviço alvo da consulta.
 * @return `true` se o perfil do usuário puder visualizar a ordem; `false` caso contrário.
 */
bool canSee(const User& user, const ServiceOrder& so) {
    switch (user.role()) {
        case Role::Manager:
            return true;
        case Role::Customer:
            return so.clientId() == user.id() &&
                   so.state() != OrderStatus::RejectedLackOfStock;
        case Role::Mechanic:
            return so.mechanicId() == user.id();
        case Role::Stockroom:
            return so.state() == OrderStatus::PendingBudget;
    }
    return false;
}

}  // namespace

bool DefaultServicePolicy::allows(const User& user, Operation operation) const {
    switch (operation) {
        case Operation::Open: return user.role() == Role::Mechanic;
        case Operation::ListPending:
        case Operation::SendBudget:
        case Operation::RejectLackOfStock: return user.role() == Role::Stockroom;
        case Operation::ListRejected: return user.role() == Role::Manager;
        case Operation::Find: return true;  // canView limita por estado para o almoxarife.
        case Operation::List: return user.role() != Role::Stockroom;
    }
    return false;
}

bool DefaultServicePolicy::canView(const User& user, const ServiceOrder& order) const {
    return mecanica360::canSee(user, order);
}

std::expected<void, OrderError> DefaultServicePolicy::validateOpening(const OpeningData& data) const {
    if (!validOpening(data)) return std::unexpected(OrderError::InvalidData);
    return {};
}

std::expected<void, OrderError> DefaultServicePolicy::validateBudget(const Budget& budget) const {
    if (!validBudget(budget)) return std::unexpected(OrderError::InvalidData);
    return {};
}

std::expected<void, OrderError> ExampleOpenAccessPolicy::validateOpening(const OpeningData&) const {
    return {};
}

std::expected<void, OrderError> ExampleOpenAccessPolicy::validateBudget(const Budget&) const {
    return {};
}

ServiceOrderService::ServiceOrderService(ServiceOrderRepository& repository, ServiceRules rules)
    : repository_(repository), rules_(std::move(rules)) {}

bool ServiceOrderService::allows(const User& user, Operation operation, bool defaultAllowed) const {
    return rules_.accessPolicy ? rules_.accessPolicy->allows(user, operation) : defaultAllowed;
}

std::vector<ServiceOrder> ServiceOrderService::filterVisibility(
    const User& user, std::vector<ServiceOrder> orders) const {
    if (rules_.accessPolicy) {
        std::erase_if(orders, [&](const ServiceOrder& order) {
            return !rules_.accessPolicy->canView(user, order);
        });
    }
    return orders;
}

std::expected<int, OrderError> ServiceOrderService::openSO(const User& user,
                                                           const OpeningData& data) {
    if (!allows(user, Operation::Open, user.role() == Role::Mechanic)) {
        return std::unexpected(OrderError::AcessDenied);
    }
    if (rules_.openingValidator) {
        if (const auto result = rules_.openingValidator->validate(data); !result) {
            return std::unexpected(result.error());
        }
    } else if (!validOpening(data)) {
        return std::unexpected(OrderError::InvalidData);
    }
    return repository_.insert(ServiceOrder{data, user.id()});
}

std::expected<std::vector<ServiceOrder>, OrderError> ServiceOrderService::searchNewSO(
    const User& user) {
    if (!allows(user, Operation::ListPending, user.role() == Role::Stockroom)) {
        return std::unexpected(OrderError::AcessDenied);
    }
    return filterVisibility(user, repository_.listByState(OrderStatus::PendingBudget));
}

std::expected<void, OrderError> ServiceOrderService::sendBudget(const User& user, int soId,
                                                                const Budget& budget) {
    if (!allows(user, Operation::SendBudget, user.role() == Role::Stockroom)) {
        return std::unexpected(OrderError::AcessDenied);
    }
    if (rules_.budgetValidator) {
        if (const auto result = rules_.budgetValidator->validate(budget); !result) {
            return std::unexpected(result.error());
        }
    } else if (!validBudget(budget)) {
        return std::unexpected(OrderError::InvalidData);
    }

    auto found = repository_.findById(soId);
    if (!found) return std::unexpected(OrderError::ServiceOrderNotFound);

    // Trabalha sobre uma cópia para garantir que erros não alterem o repositório.
    ServiceOrder order = *found;
    if (!order.canTransition(OrderStatus::PendingAcceptance)) {
        return std::unexpected(OrderError::InvalidTransition);
    }
    order.attachBudget(budget);
    order.transition(OrderStatus::PendingAcceptance, user.id());
    if (!repository_.updateIfState(order, found->state())) {
        return std::unexpected(OrderError::InvalidTransition);
    }
    return {};
}

std::expected<void, OrderError> ServiceOrderService::rejectDueLackOfStock(const User& user,
                                                                           int soId) {
    if (!allows(user, Operation::RejectLackOfStock, user.role() == Role::Stockroom)) {
        return std::unexpected(OrderError::AcessDenied);
    }

    auto found = repository_.findById(soId);
    if (!found) return std::unexpected(OrderError::ServiceOrderNotFound);

    ServiceOrder order = *found;
    if (!order.canTransition(OrderStatus::RejectedLackOfStock)) {
        return std::unexpected(OrderError::InvalidTransition);
    }
    order.transition(OrderStatus::RejectedLackOfStock, user.id());
    if (!repository_.updateIfState(order, found->state())) {
        return std::unexpected(OrderError::InvalidTransition);
    }
    return {};
}

std::expected<ServiceOrder, OrderError> ServiceOrderService::checkSOById(const User& user,
                                                                         int soId) {
    auto found = repository_.findById(soId);
    if (!found) return std::unexpected(OrderError::ServiceOrderNotFound);
    const bool visible = rules_.accessPolicy
        ? rules_.accessPolicy->allows(user, Operation::Find) && rules_.accessPolicy->canView(user, *found)
        : canSee(user, *found);
    if (!visible) return std::unexpected(OrderError::AcessDenied);
    return *found;
}

std::expected<ServiceOrder, OrderError> ServiceOrderService::checkSO(const User& user,
                                                                     int soId) {
    return checkSOById(user, soId);
}

std::expected<std::vector<ServiceOrder>, OrderError> ServiceOrderService::checkSO(
    const User& user) {
    if (rules_.accessPolicy) {
        if (!rules_.accessPolicy->allows(user, Operation::List)) {
            return std::unexpected(OrderError::AcessDenied);
        }
        return filterVisibility(user, repository_.listAll());
    }
    switch (user.role()) {
        case Role::Manager:
            return repository_.listAll();
        case Role::Customer: {
            auto orders = repository_.listByCustomer(user.id());
            std::erase_if(orders, [](const ServiceOrder& so) {
                return so.state() == OrderStatus::RejectedLackOfStock;
            });
            return orders;
        }
        case Role::Mechanic:
            return repository_.listByMechanic(user.id());
        case Role::Stockroom:
            break;
    }
    return std::unexpected(OrderError::AcessDenied);
}

std::expected<std::vector<ServiceOrder>, OrderError>
ServiceOrderService::listRejectedDueLackOfStock(const User& user) {
    if (!allows(user, Operation::ListRejected, user.role() == Role::Manager)) {
        return std::unexpected(OrderError::AcessDenied);
    }
    return filterVisibility(user, repository_.listByState(OrderStatus::RejectedLackOfStock));
}

}  // namespace mecanica360
