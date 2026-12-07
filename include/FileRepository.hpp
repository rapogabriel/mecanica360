/**
 * @file FileRepository.hpp
 * @brief Define a implementação de persistência em arquivos binários para ordens de serviço.
 */

#pragma once

#include "ComponentExport.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "ServiceOrder.h"
#include "ServiceOrderRepository.h"

namespace mecanica360 {

/**
 * @brief Repositório concreto de ordens de serviço baseado em arquivos binários.
 *
 * Persiste os registros serializados em um arquivo principal de dados e mantém
 * um arquivo auxiliar de índice primário (mapeando ID para deslocamento em bytes)
 * para acelerar consultas e atualizações.
 */
class M360_DATA_API FileRepository : public ServiceOrderRepository {
private:
    std::string dataPath_;   ///< Caminho do arquivo binário principal de dados (ex.: `"service_orders.dat"`).
    std::string indexPath_;  ///< Caminho do arquivo binário de índice primário (ex.: `"index_id.idx"`).

    std::vector<ServiceOrder> findBy(
        const std::function<bool(const ServiceOrder&)>& predicate) const;

public:
#pragma pack(push, 1)
    /**
     * @brief Entrada do arquivo de índice primário sem preenchimento (*padding*) de memória.
     */
    struct IndexTuple {
        int id;            ///< Identificador único da ordem de serviço.
        long long offset;  ///< Deslocamento (*byte offset*) do registro no arquivo de dados.
    };
#pragma pack(pop)

    /**
     * @brief Constrói o repositório associando os arquivos de dados e de índice.
     *
     * @param dataPath Caminho para o arquivo binário de dados das ordens.
     * @param indexPath Caminho para o arquivo binário de índice primário.
     */
    FileRepository(const std::string& dataPath, const std::string& indexPath);
    int insert(ServiceOrder order) override;
    void update(const ServiceOrder& order) override;
    bool updateIfState(const ServiceOrder& order, OrderStatus expected) override;

    std::optional<ServiceOrder> findById(int id) const override;
    std::vector<ServiceOrder> listByState(OrderStatus status) const override;
    std::vector<ServiceOrder> listByCustomer(int clientId) const override;
    std::vector<ServiceOrder> listByMechanic(int mechanicId) const override;
    std::vector<ServiceOrder> listAll() const override;

};

}  // namespace mecanica360
