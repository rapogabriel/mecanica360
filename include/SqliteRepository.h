#pragma once

#include "ComponentExport.h"

#include <memory>
#include <string>

#include "ServiceOrder.h"
#include "ServiceOrderRepository.h"

namespace mecanica360 {

/// @brief Repositório relacional com conexão e mapeamento privados (Handle-Body).
/// @details As operações são serializadas por instância. Falhas SQLite lançam std::runtime_error.
class M360_DATA_API SqliteRepository final : public ServiceOrderRepository {
public:
    /// @brief Abre ou cria um banco no caminho indicado e inicializa seu esquema.
    /// @throws std::invalid_argument Se o caminho estiver vazio ou contiver byte nulo.
    /// @throws std::runtime_error Se a abertura ou inicialização falhar.
    explicit SqliteRepository(const std::string& path);
    ~SqliteRepository() override;

    SqliteRepository(const SqliteRepository&) = delete;
    SqliteRepository& operator=(const SqliteRepository&) = delete;

    int insert(ServiceOrder order) override;
    /// @throws std::out_of_range Se o ID não estiver cadastrado.
    void update(const ServiceOrder& order) override;
    bool updateIfState(const ServiceOrder& order, OrderStatus expected) override;
    std::optional<ServiceOrder> findById(int id) const override;
    std::vector<ServiceOrder> listByState(OrderStatus status) const override;
    std::vector<ServiceOrder> listByCustomer(int clientId) const override;
    std::vector<ServiceOrder> listByMechanic(int mechanicId) const override;
    std::vector<ServiceOrder> listAll() const override;

private:
    class Body;
    std::unique_ptr<Body> body_;
};

}  // namespace mecanica360
