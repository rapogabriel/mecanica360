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

/// @brief Relaciona operações aos perfis antes de considerar o conteúdo de uma ordem.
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

/// @brief Aplica o vínculo com a ordem e o estado à consulta individual.
bool DefaultServicePolicy::canView(const User& user, const ServiceOrder& order) const {
    return mecanica360::canSee(user, order);
}

/// @brief Traduz a rejeição dos campos de abertura em InvalidData.
std::expected<void, OrderError> DefaultServicePolicy::validateOpening(const OpeningData& data) const {
    if (!validOpening(data)) return std::unexpected(OrderError::InvalidData);
    return {};
}

/// @brief Rejeita custos negativos ou não finitos e prazo não positivo.
std::expected<void, OrderError> DefaultServicePolicy::validateBudget(const Budget& budget) const {
    if (!validBudget(budget)) return std::unexpected(OrderError::InvalidData);
    return {};
}

/// @brief Demonstra a substituição do validador aceitando qualquer abertura.
std::expected<void, OrderError> ExampleOpenAccessPolicy::validateOpening(const OpeningData&) const {
    return {};
}

/// @brief Dispensa a validação de valores na política de exemplo.
std::expected<void, OrderError> ExampleOpenAccessPolicy::validateBudget(const Budget&) const {
    return {};
}

/// @brief Mantém uma referência ao armazenamento e as regras selecionadas pelo cliente.
struct ServiceOrderService::Body {
    ServiceOrderRepository& repository;
    ServiceRules rules;
};

/// @brief Copia o corpo preservando o vínculo com o mesmo repositório.
ServiceOrderService::ServiceOrderService(const ServiceOrderService&) = default;
/// @brief Libera as regras do corpo sem destruir o repositório emprestado.
ServiceOrderService::~ServiceOrderService() = default;

/// @brief Associa as regras à instância de persistência fornecida.
/// @pre O repositório deve sobreviver ao serviço e às suas cópias.
ServiceOrderService::ServiceOrderService(ServiceOrderRepository& repository, ServiceRules rules)
    : body_(std::in_place, repository, std::move(rules)) {}

/// @brief Usa a decisão local apenas na ausência de política injetada.
bool ServiceOrderService::allows(const User& user, Operation operation, bool defaultAllowed) const {
    return body_->rules.accessPolicy ? body_->rules.accessPolicy->allows(user, operation) : defaultAllowed;
}

/// @brief Remove da cópia as ordens que a política proíbe exibir ao usuário.
std::vector<ServiceOrder> ServiceOrderService::filterVisibility(
    const User& user, std::vector<ServiceOrder> orders) const {
    if (body_->rules.accessPolicy) {
        std::erase_if(orders, [&](const ServiceOrder& order) {
            return !body_->rules.accessPolicy->canView(user, order);
        });
    }
    return orders;
}

/// @brief Verifica autorização e dados antes de inserir a ordem com a identidade do solicitante.
/// @param user Autor da abertura.
/// @param data Campos enviados pelo formulário ou cliente externo.
/// @return Identificador atribuído ou erro de autorização ou validação.
std::expected<int, OrderError> ServiceOrderService::openSO(const User& user,
                                                           const OpeningData& data) {
    if (!allows(user, Operation::Open, user.role() == Role::Mechanic)) {
        return std::unexpected(OrderError::AcessDenied);
    }
    if (body_->rules.openingValidator) {
        if (const auto result = body_->rules.openingValidator->validate(data); !result) {
            return std::unexpected(result.error());
        }
    } else if (!validOpening(data)) {
        return std::unexpected(OrderError::InvalidData);
    }
    return body_->repository.insert(ServiceOrder{data, user.id()});
}

/// @brief Restringe a fila a ordens pendentes visíveis para o solicitante autorizado.
std::expected<std::vector<ServiceOrder>, OrderError> ServiceOrderService::searchNewSO(
    const User& user) {
    if (!allows(user, Operation::ListPending, user.role() == Role::Stockroom)) {
        return std::unexpected(OrderError::AcessDenied);
    }
    return filterVisibility(user, body_->repository.listByState(OrderStatus::PendingBudget));
}

/// @brief Valida antes de consultar e anexa o orçamento a uma cópia da ordem.
/// @param user Responsável pelo envio.
/// @param soId Chave da ordem solicitada.
/// @param budget Custos e prazo propostos.
/// @return Sucesso ou erro de negócio, inclusive InvalidTransition em conflito de estado.
/// @see ServiceOrderRepository::updateIfState
std::expected<void, OrderError> ServiceOrderService::sendBudget(const User& user, int soId,
                                                                const Budget& budget) {
    if (!allows(user, Operation::SendBudget, user.role() == Role::Stockroom)) {
        return std::unexpected(OrderError::AcessDenied);
    }
    if (body_->rules.budgetValidator) {
        if (const auto result = body_->rules.budgetValidator->validate(budget); !result) {
            return std::unexpected(result.error());
        }
    } else if (!validBudget(budget)) {
        return std::unexpected(OrderError::InvalidData);
    }

    auto found = body_->repository.findById(soId);
    if (!found) return std::unexpected(OrderError::ServiceOrderNotFound);

    // Trabalha sobre uma cópia para garantir que erros não alterem o repositório.
    ServiceOrder order = *found;
    if (!order.canTransition(OrderStatus::PendingAcceptance)) {
        return std::unexpected(OrderError::InvalidTransition);
    }
    order.attachBudget(budget);
    order.transition(OrderStatus::PendingAcceptance, user.id());
    if (!body_->repository.updateIfState(order, found->state())) {
        return std::unexpected(OrderError::InvalidTransition);
    }
    return {};
}

/// @brief Registra a recusa em uma cópia e exige o estado lido para confirmar a alteração.
/// @note Uma transição concorrente impede a substituição da versão vencedora.
std::expected<void, OrderError> ServiceOrderService::rejectDueLackOfStock(const User& user,
                                                                           int soId) {
    if (!allows(user, Operation::RejectLackOfStock, user.role() == Role::Stockroom)) {
        return std::unexpected(OrderError::AcessDenied);
    }

    auto found = body_->repository.findById(soId);
    if (!found) return std::unexpected(OrderError::ServiceOrderNotFound);

    ServiceOrder order = *found;
    if (!order.canTransition(OrderStatus::RejectedLackOfStock)) {
        return std::unexpected(OrderError::InvalidTransition);
    }
    order.transition(OrderStatus::RejectedLackOfStock, user.id());
    if (!body_->repository.updateIfState(order, found->state())) {
        return std::unexpected(OrderError::InvalidTransition);
    }
    return {};
}

/// @brief Distingue ordem inexistente de acesso negado após localizar a chave.
std::expected<ServiceOrder, OrderError> ServiceOrderService::checkSOById(const User& user,
                                                                         int soId) {
    auto found = body_->repository.findById(soId);
    if (!found) return std::unexpected(OrderError::ServiceOrderNotFound);
    const bool visible = body_->rules.accessPolicy
        ? body_->rules.accessPolicy->allows(user, Operation::Find) && body_->rules.accessPolicy->canView(user, *found)
        : canSee(user, *found);
    if (!visible) return std::unexpected(OrderError::AcessDenied);
    return *found;
}

/// @brief Delega a busca individual para manter os mesmos erros de checkSOById.
std::expected<ServiceOrder, OrderError> ServiceOrderService::checkSO(const User& user,
                                                                     int soId) {
    return checkSOById(user, soId);
}

/// @brief Aplica a política de listagem ou restringe por perfil e vínculo, ocultando recusas do cliente.
std::expected<std::vector<ServiceOrder>, OrderError> ServiceOrderService::checkSO(
    const User& user) {
    if (body_->rules.accessPolicy) {
        if (!body_->rules.accessPolicy->allows(user, Operation::List)) {
            return std::unexpected(OrderError::AcessDenied);
        }
        return filterVisibility(user, body_->repository.listAll());
    }
    switch (user.role()) {
        case Role::Manager:
            return body_->repository.listAll();
        case Role::Customer: {
            auto orders = body_->repository.listByCustomer(user.id());
            std::erase_if(orders, [](const ServiceOrder& so) {
                return so.state() == OrderStatus::RejectedLackOfStock;
            });
            return orders;
        }
        case Role::Mechanic:
            return body_->repository.listByMechanic(user.id());
        case Role::Stockroom:
            break;
    }
    return std::unexpected(OrderError::AcessDenied);
}

/// @brief Verifica a permissão de relatório antes de filtrar as recusas por visibilidade.
std::expected<std::vector<ServiceOrder>, OrderError>
ServiceOrderService::listRejectedDueLackOfStock(const User& user) {
    if (!allows(user, Operation::ListRejected, user.role() == Role::Manager)) {
        return std::unexpected(OrderError::AcessDenied);
    }
    return filterVisibility(user, body_->repository.listByState(OrderStatus::RejectedLackOfStock));
}

}  // namespace mecanica360
