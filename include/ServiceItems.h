/**
 * @file ServiceItems.h
 * @brief Define estimativas de mão de obra e prazo para itens e pacotes de serviço.
 */

#pragma once

#include <concepts>
#include <cstddef>
#include <memory>
#include <vector>

#include "ComponentExport.h"
#include "ValueClasses.h"

namespace mecanica360 {

/// Estimativa de execução, com custo de mão de obra e prazo em dias corridos.
struct ServiceEstimate {
    double labor; ///< Custo de mão de obra.
    int days; ///< Prazo em dias corridos.
};

/// Contrato uniforme dos itens e pacotes usados para elaborar um orçamento.
class M360_BUSINESS_API ServiceComponent {
public:
    virtual ~ServiceComponent() = default;
    /// Obtém a estimativa de execução.
    virtual ServiceEstimate estimate() const = 0;
    /// Cria uma cópia independente.
    virtual std::unique_ptr<ServiceComponent> clone() const = 0;

private:
    friend class ServicePackage;
    virtual bool contains(const ServiceComponent* component) const noexcept;
};

/// Folha: uma tarefa com mão de obra não negativa, finita e prazo positivo.
class M360_BUSINESS_API ServiceItem final : public ServiceComponent {
public:
    /// @throws std::invalid_argument Para custo ou prazo inválido.
    ServiceItem(double labor, int days);
    ServiceEstimate estimate() const override;
    std::unique_ptr<ServiceComponent> clone() const override;

private:
    ServiceEstimate estimate_;
};

/** @brief Composto com posse exclusiva e cópia profunda dos componentes.
 * @details Um pacote vazio tem custo e prazo zero. Pode receber itens e outros
 * pacotes. Custo e prazo de execução são somados recursivamente.
 */
class M360_BUSINESS_API ServicePackage final : public ServiceComponent {
public:
    ServicePackage() = default;
    ServicePackage(const ServicePackage& other);
    ServicePackage& operator=(const ServicePackage& other);
    ServicePackage(ServicePackage&&) noexcept = default;
    /// Move os filhos, rejeitando a atribuição de um ancestral a um descendente.
    ServicePackage& operator=(ServicePackage&& other);

    /// Adota o componente após validar que ele existe e não contém este pacote.
    template<std::derived_from<ServiceComponent> Component>
    void add(std::unique_ptr<Component>&& component) {
        validateAddition(component.get());
        components_.emplace_back();
        components_.back() = std::move(component);
    }

    /// Rejeita um ponteiro nulo.
    void add(std::nullptr_t);
    /// Remove e destrói o componente na posição indicada.
    void remove(std::size_t index);
    /// Devolve o número de filhos imediatos.
    std::size_t size() const noexcept;
    /// Acessa um filho imediato. Lança std::out_of_range para índice inválido.
    const ServiceComponent& component(std::size_t index) const;
    /// @throws std::overflow_error Se o custo ou o prazo agregados excederem a faixa.
    ServiceEstimate estimate() const override;
    std::unique_ptr<ServiceComponent> clone() const override;

private:
    void validateAddition(const ServiceComponent* component) const;
    M360_LOCAL bool contains(const ServiceComponent* component) const noexcept override;

    std::vector<std::unique_ptr<ServiceComponent>> components_;
};

/**
 * @brief Consolida uma árvore de serviços no orçamento aceito por sendBudget().
 * @param partsValue Valor das peças separado da mão de obra da árvore.
 * @param services Item ou pacote a executar.
 * @return Orçamento com custo de mão de obra e prazo consolidados.
 * @throws std::invalid_argument Se o valor das peças for inválido ou o prazo for zero.
 * @throws std::overflow_error Se a soma não for representável.
 */
M360_BUSINESS_API Budget makeServiceBudget(double partsValue, const ServiceComponent& services);

} // namespace mecanica360
