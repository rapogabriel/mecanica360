/**
 * @file FakeRepository.cpp
 * @brief Implementação em memória do repositório de ordens de serviço para testes automatizados.
 */

#include "FakeRepository.h"

#include <algorithm>
#include <iterator>
#include <limits>
#include <mutex>
#include <stdexcept>

namespace mecanica360 {
namespace {

// Mantém a construção por valor do repositório em memória.
std::mutex ordersMutex;

}  // namespace

/// @brief Atribui chave sequencial sob o mutex compartilhado e só avança o contador após inserir.
int FakeRepository::insert(ServiceOrder order) {
    const std::lock_guard lock(ordersMutex);
    if (nextId_ == std::numeric_limits<int>::max()) throw std::overflow_error("Limite de IDs");
    const int id = nextId_;
    order.assignId(id);
    orders_.push_back(std::move(order));
    ++nextId_;
    return id;
}

/// @brief Substitui a ordem pela chave e sinaliza ausência por std::out_of_range.
void FakeRepository::update(const ServiceOrder& order) {
    const std::lock_guard lock(ordersMutex);
    auto it = std::find_if(orders_.begin(), orders_.end(),
                           [&](const ServiceOrder& o) { return o.id() == order.id(); });
    if (it == orders_.end()) {
        throw std::out_of_range("FakeRepository::update: id inexistente");
    }
    *it = ServiceOrder(order);
}

/// @brief Compara e substitui na mesma seção crítica para impedir a perda de transições concorrentes.
/// @return Falso se a ordem estiver ausente ou tiver mudado de estado.
bool FakeRepository::updateIfState(const ServiceOrder& order, OrderStatus expected) {
    const std::lock_guard lock(ordersMutex);
    auto it = std::find_if(orders_.begin(), orders_.end(),
                           [&](const ServiceOrder& other) { return other.id() == order.id(); });
    if (it == orders_.end() || it->state() != expected) return false;
    *it = ServiceOrder(order);
    return true;
}

/// @brief Devolve uma cópia independente ou std::nullopt para chave ausente.
std::optional<ServiceOrder> FakeRepository::findById(int id) const {
    const std::lock_guard lock(ordersMutex);
    auto it = std::find_if(orders_.begin(), orders_.end(),
                           [&](const ServiceOrder& o) { return o.id() == id; });
    if (it == orders_.end()) return std::nullopt;
    return *it;
}

/// @brief Seleciona ordens pelo estado persistido sem aplicar regras de perfil.
std::vector<ServiceOrder> FakeRepository::listByState(OrderStatus status) const {
    const std::lock_guard lock(ordersMutex);
    std::vector<ServiceOrder> out;
    std::copy_if(orders_.begin(), orders_.end(), std::back_inserter(out),
                 [&](const ServiceOrder& o) { return o.state() == status; });
    return out;
}

/// @brief Restringe pelo cliente e deixa a visibilidade das recusas para o serviço.
std::vector<ServiceOrder> FakeRepository::listByCustomer(int clientId) const {
    const std::lock_guard lock(ordersMutex);
    std::vector<ServiceOrder> out;
    std::copy_if(orders_.begin(), orders_.end(), std::back_inserter(out),
                 [&](const ServiceOrder& o) { return o.clientId() == clientId; });
    return out;
}

/// @brief Seleciona pelo autor da abertura, independentemente do último responsável.
std::vector<ServiceOrder> FakeRepository::listByMechanic(int mechanicId) const {
    const std::lock_guard lock(ordersMutex);
    std::vector<ServiceOrder> out;
    std::copy_if(orders_.begin(), orders_.end(), std::back_inserter(out),
                 [&](const ServiceOrder& o) { return o.mechanicId() == mechanicId; });
    return out;
}

/// @brief Obtém uma cópia dos agregados sem expor o armazenamento interno.
std::vector<ServiceOrder> FakeRepository::listAll() const {
    const std::lock_guard lock(ordersMutex);
    return orders_;
}

}  // namespace mecanica360
