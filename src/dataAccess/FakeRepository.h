/**
 * @file FakeRepository.h
 * @brief Define a implementação em memória do repositório de ordens de serviço para testes.
 */

#pragma once


#include <vector>

#include "ServiceOrder.h"
#include "ServiceOrderRepository.h"

namespace mecanica360 {

/**
 * @brief Repositório em memória utilizado na execução de testes automatizados.
 *
 * Atribui identificadores sequenciais a partir de 1 e preserva a ordem de
 * inserção nas listagens (comportamento esperado pelos casos de teste CT-04.x).
 */
class FakeRepository : public ServiceOrderRepository {
public:
    /// @brief Persiste a ordem e devolve a chave gerada.
    int insert(ServiceOrder order) override;
    /// @brief Substitui o agregado identificado pela chave recebida.
    void update(const ServiceOrder& order) override;
    /// @brief Substitui a ordem somente se o estado persistido ainda coincidir.
    bool updateIfState(const ServiceOrder& order, OrderStatus expected) override;
    /// @brief Obtém uma cópia opcional sem expor referências internas.
    std::optional<ServiceOrder> findById(int id) const override;
    /// @brief Seleciona por etapa do ciclo de vida.
    std::vector<ServiceOrder> listByState(OrderStatus status) const override;
    /// @brief Filtra pelo vínculo com o cliente.
    std::vector<ServiceOrder> listByCustomer(int clientId) const override;
    /// @brief Filtra pelo autor da abertura.
    std::vector<ServiceOrder> listByMechanic(int mechanicId) const override;
    /// @brief Obtém as ordens sem filtro de perfil.
    std::vector<ServiceOrder> listAll() const override;

private:
    std::vector<ServiceOrder> orders_;  ///< Armazenamento em memória das ordens de serviço.
    int nextId_ = 1;                    ///< Próximo identificador sequencial a ser atribuído.
};

}  // namespace mecanica360