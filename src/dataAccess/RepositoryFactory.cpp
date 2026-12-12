/**
 * @file RepositoryFactory.cpp
 * @brief Seleciona memória ou SQLite e devolve a implementação pelo contrato de persistência.
 */

#include "IRepositoryFactory.h"

#include <stdexcept>

#include "AppConfig.h"
#include "FakeRepository.h"
#include "SqliteRepository.h"

namespace mecanica360 {
namespace {

/// @brief Concentra a seleção do backend na biblioteca de acesso a dados.
class RepositoryFactory final : public IRepositoryFactory {
    /// @brief Valida as opções antes de criar uma instância independente de memória ou SQLite.
    /// @return Propriedade exclusiva do repositório por sua interface.
    std::unique_ptr<ServiceOrderRepository> create(const ApplicationSettings& settings) const override {
        validateSettings(settings);
        switch (settings.repository) {
            case RepositoryKind::Memory:
                return std::make_unique<FakeRepository>();
            case RepositoryKind::Sqlite:
                return std::make_unique<SqliteRepository>(settings.sqlitePath);
        }
        throw std::invalid_argument("Tipo de repositório desconhecido");
    }
};

}  // namespace

/// @brief Compartilha a fábrica sem compartilhar a instância de armazenamento criada.
const IRepositoryFactory& defaultRepositoryFactory() {
    static const RepositoryFactory factory;
    return factory;
}

}  // namespace mecanica360
