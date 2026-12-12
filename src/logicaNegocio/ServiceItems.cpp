/**
 * @file ServiceItems.cpp
 * @brief Calcula estimativas de árvores de serviços e impede ciclos e estouros na composição.
 */

#include "ServiceItems.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace mecanica360 {

/// @brief Usa identidade de endereço na folha para a detecção de ciclos.
bool ServiceComponent::contains(const ServiceComponent* component) const noexcept {
    return this == component;
}

/// @brief Aceita prazo positivo e custo finito não negativo.
/// @throws std::invalid_argument Se a estimativa da folha for inválida.
ServiceItem::ServiceItem(double labor, int days) : estimate_{labor, days} {
    if (!std::isfinite(labor) || labor < 0 || days <= 0) {
        throw std::invalid_argument("Estimativa de serviço inválida");
    }
}

/// @brief Retorna a estimativa validada na construção da folha.
ServiceEstimate ServiceItem::estimate() const { return estimate_; }

/// @brief Copia a folha mantendo o tipo dinâmico na árvore de destino.
std::unique_ptr<ServiceComponent> ServiceItem::clone() const {
    return std::make_unique<ServiceItem>(*this);
}

/// @brief Clona os filhos na ordem original sem compartilhar a propriedade das subárvores.
ServicePackage::ServicePackage(const ServicePackage& other) {
    components_.reserve(other.size());
    for (const auto& component : other.components_) {
        components_.push_back(component->clone());
    }
}

/// @brief Constrói a cópia completa antes da troca para preservar o destino se um clone falhar.
ServicePackage& ServicePackage::operator=(const ServicePackage& other) {
    if (this != &other) {
        ServicePackage copy(other);
        components_.swap(copy.components_);
    }
    return *this;
}

/// @brief Recusa mover um ancestral para dentro de um descendente antes de transferir os filhos.
ServicePackage& ServicePackage::operator=(ServicePackage&& other) {
    if (this != &other) {
        validateAddition(&other);
        auto incoming = std::move(other.components_);
        components_ = std::move(incoming);
    }
    return *this;
}

/// @brief Rejeita ponteiros nulos ou subárvores que já contenham o pacote de destino.
void ServicePackage::validateAddition(const ServiceComponent* component) const {
    if (!component || component->contains(this)) {
        throw std::invalid_argument("Componente nulo ou inclusão cíclica");
    }
}

/// @brief Encaminha a inclusão nula à mesma validação dos demais componentes.
void ServicePackage::add(std::nullptr_t) { validateAddition(nullptr); }

/// @brief Pesquisa a própria raiz e recursivamente os filhos por identidade.
bool ServicePackage::contains(const ServiceComponent* component) const noexcept {
    return this == component ||
           std::ranges::any_of(components_, [component](const auto& child) {
               return child->contains(component);
           });
}

/// @brief Destrói a subárvore na posição indicada e desloca os filhos seguintes.
/// @throws std::out_of_range Se a posição não existir.
void ServicePackage::remove(std::size_t index) {
    if (index >= size()) throw std::out_of_range("Posição inválida no pacote");
    components_.erase(components_.begin() + static_cast<std::ptrdiff_t>(index));
}

/// @brief Conta apenas filhos diretos, independentemente da profundidade da árvore.
std::size_t ServicePackage::size() const noexcept { return components_.size(); }

/// @brief Empresta o filho na posição indicada, com verificação de limites.
const ServiceComponent& ServicePackage::component(std::size_t index) const {
    return *components_.at(index);
}

/// @brief Soma mão de obra e dias dos filhos, inclusive pacotes aninhados.
/// @throws std::invalid_argument Se um filho fornecer estimativa negativa ou custo não finito.
/// @throws std::overflow_error Se a soma não couber na representação.
ServiceEstimate ServicePackage::estimate() const {
    ServiceEstimate total{};
    for (const auto& component : components_) {
        const auto [labor, days] = component->estimate();
        if (days < 0 || labor < 0 || !std::isfinite(labor)) {
            throw std::invalid_argument("Estimativa de componente inválida");
        }
        if (days > std::numeric_limits<int>::max() - total.days ||
            !std::isfinite(total.labor + labor)) {
            throw std::overflow_error("Estimativa total fora da faixa");
        }
        total.labor += labor;
        total.days += days;
    }
    return total;
}

/// @brief Reproduz a subárvore com o construtor de cópia profunda.
std::unique_ptr<ServiceComponent> ServicePackage::clone() const {
    return std::make_unique<ServicePackage>(*this);
}

/// @brief Combina o custo das peças com a estimativa do Composite.
/// @return Orçamento com prazo positivo e total finito.
/// @throws std::invalid_argument Se os custos ou o prazo forem inválidos.
/// @throws std::overflow_error Se o custo total não for finito.
Budget makeServiceBudget(double partsValue, const ServiceComponent& services) {
    const auto [labor, days] = services.estimate();
    if (!std::isfinite(partsValue) || partsValue < 0 ||
        !std::isfinite(labor) || labor < 0 || days <= 0) {
        throw std::invalid_argument("Orçamento de serviços inválido");
    }
    if (!std::isfinite(partsValue + labor)) {
        throw std::overflow_error("Custo total do orçamento fora da faixa");
    }
    return Budget(partsValue, labor, days);
}

} // namespace mecanica360
