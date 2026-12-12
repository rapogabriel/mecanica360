/**
 * @file ServiceOrderService.h
 * @brief Define o serviço de regras de negócio para gerenciamento de ordens de serviço.
 */

#pragma once


#include "IServiceOrderService.h"
#include "HandleBody.h"
#include "ServiceRules.h"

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
class ServiceOrderService : public IServiceOrderService {
public:
    /**
     * @brief Constrói o serviço associado a um repositório de ordens de serviço.
     *
     * @param repository Referência ao repositório concreto que armazenará as ordens.
     * @param rules Validadores e política opcionais para as operações de negócio.
     */
    ServiceOrderService(ServiceOrderRepository& repository, ServiceRules rules);

    /// Duplica as regras mantendo o mesmo repositório emprestado.
    ServiceOrderService(const ServiceOrderService&);
    ServiceOrderService& operator=(const ServiceOrderService&) = delete;
    /// Libera o corpo sem destruir a dependência injetada.
    ~ServiceOrderService() override;

    /// @brief Valida a solicitação antes de associar a ordem ao autor.
    std::expected<int, OrderError> openSO(const User& user, const OpeningData& data) override;

    /// @brief Obtém a fila de orçamento visível ao solicitante.
    std::expected<std::vector<ServiceOrder>, OrderError> searchNewSO(const User& user) override;

    /// @brief Condiciona a gravação do orçamento ao estado pendente.
    std::expected<void, OrderError> sendBudget(const User& user, int soId,
                                               const Budget& budget) override;

    /// @brief Registra a recusa se a ordem continuar pendente.
    std::expected<void, OrderError> rejectDueLackOfStock(const User& user, int soId) override;

    /// @brief Consulta por perfil respeitando as regras de acesso.
    std::expected<ServiceOrder, OrderError> checkSO(const User& user, int soId) override;

    /// @brief Consulta por perfil respeitando as regras de acesso.
    std::expected<std::vector<ServiceOrder>, OrderError> checkSO(const User& user) override;

    /// @brief Verifica a visibilidade antes de entregar a ordem encontrada.
    std::expected<ServiceOrder, OrderError> checkSOById(const User& user, int soId) override;

    /// @brief Restringe o relatório às recusas visíveis ao solicitante.
    std::expected<std::vector<ServiceOrder>, OrderError> listRejectedDueLackOfStock(
        const User& user) override;
private:
    /// @brief Resolve a autorização com a política injetada ou a decisão padrão.
    bool allows(const User& user, Operation operation, bool defaultAllowed) const;
    /// @brief Aplica o filtro de acesso às cópias recebidas.
    std::vector<ServiceOrder> filterVisibility(const User& user, std::vector<ServiceOrder> orders) const;

    struct Body;
    HandleBody<Body> body_;
};

}  // namespace mecanica360