/**
 * @file IRepositoryFactory.h
 * @brief Especifica a criação de repositórios conforme a configuração de persistência.
 */

#pragma once

#include <memory>

#include "ComponentExport.h"

namespace mecanica360 {

struct ApplicationSettings;
class ServiceOrderRepository;

/// @brief Cria repositórios configuráveis para uma execução.
class IRepositoryFactory {
public:
    virtual ~IRepositoryFactory() = default;

    /// @return Um repositório de propriedade do chamador.
    /// @throws std::invalid_argument Se a configuração for inválida ou não suportada.
    /// @throws std::runtime_error Em caso de falha de inicialização do armazenamento.
    virtual std::unique_ptr<ServiceOrderRepository> create(const ApplicationSettings& settings) const = 0;

protected:
    IRepositoryFactory() = default;
};

/// @brief Fábrica de memória e SQLite. A referência tem duração de processo.
M360_DATA_API const IRepositoryFactory& defaultRepositoryFactory();

}  // namespace mecanica360
