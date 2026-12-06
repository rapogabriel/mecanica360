/**
 * @file ServiceOrderService.h
 * @brief Define o serviço de regras de negócio para gerenciamento de ordens de serviço.
 */

#pragma once

#include "ComponentExport.h"

#include "IServiceOrderService.h"

#include <expected>
#include <vector>

#include "OpeningData.h"
#include "ServiceOrder.h"
#include "ServiceOrderRepository.h"
#include "Types.h"
#include "ValueClasses.h"

namespace mecanica360 {

/**
 * @brief Serviço responsável pela lógica de negócio das ordens de serviço.
 *
 * Depende da abstração `ServiceOrderRepository`, injetada por referência.
 * O repositório fornecido deve permanecer válido durante todo o ciclo de vida
 * da instância deste serviço.
 *
 * Erros de negócio (`OrderError`) são retornados via `std::expected` sem
 * alterar nenhum registro persistido. As verificações seguem a ordem:
 * permissão, validade dos dados, existência da ordem, visibilidade e estado.
 * Exceções são reservadas a violações de contrato do domínio ou do repositório.
 */
class M360_BUSINESS_API ServiceOrderService : public IServiceOrderService {
public:
    /**
     * @brief Constrói o serviço associado a um repositório de ordens de serviço.
     *
     * @param repository Referência ao repositório concreto que armazenará as ordens.
     */
    explicit ServiceOrderService(ServiceOrderRepository& repository);

    std::expected<int, OrderError> openSO(const User& user, const OpeningData& data) override;

    std::expected<std::vector<ServiceOrder>, OrderError> searchNewSO(const User& user) override;

    std::expected<void, OrderError> sendBudget(const User& user, int soId,
                                               const Budget& budget) override;

    std::expected<void, OrderError> rejectDueLackOfStock(const User& user, int soId) override;

    std::expected<ServiceOrder, OrderError> checkSO(const User& user, int soId) override;

    std::expected<std::vector<ServiceOrder>, OrderError> checkSO(const User& user) override;

    std::expected<ServiceOrder, OrderError> checkSOById(const User& user, int soId) override;

    std::expected<std::vector<ServiceOrder>, OrderError> listRejectedDueLackOfStock(
        const User& user) override;
private:
    ServiceOrderRepository& repository_;
};

}  // namespace mecanica360