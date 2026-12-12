/**
 * @file SqliteRepository.h
 * @brief Declara o repositório relacional com conexão e mapeador encapsulados.
 */

#pragma once


#include <memory>
#include <string>

#include "ServiceOrder.h"
#include "ServiceOrderRepository.h"

namespace mecanica360 {

/// @brief Repositório relacional com conexão e mapeamento privados (Handle-Body).
/// @details As operações são serializadas por instância. Falhas SQLite lançam std::runtime_error.
class SqliteRepository final : public ServiceOrderRepository {
public:
    /// @brief Abre ou cria um banco no caminho indicado e inicializa seu esquema.
    /// @throws std::invalid_argument Se o caminho estiver vazio ou contiver byte nulo.
    /// @throws std::runtime_error Se a abertura ou inicialização falhar.
    explicit SqliteRepository(const std::string& path);
    /// Libera o corpo proprietário da conexão.
    ~SqliteRepository() override;

    SqliteRepository(const SqliteRepository&) = delete;
    SqliteRepository& operator=(const SqliteRepository&) = delete;

    /// @brief Persiste a ordem e devolve a chave gerada.
    int insert(ServiceOrder order) override;
    /// @throws std::out_of_range Se o ID não estiver cadastrado.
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
    class Body;
    std::unique_ptr<Body> body_;
};

}  // namespace mecanica360
