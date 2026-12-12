/**
 * @file IServiceOrderService.h
 * @brief Expõe operações de abertura, orçamento, recusa e consulta e seus erros de domínio.
 */

#pragma once

#include <expected>
#include <vector>

namespace mecanica360 {

class User;
class Budget;
class ServiceOrder;
struct OpeningData;
enum class OrderError;

/// @brief Operações dos casos de uso de ordens de serviço.
/// @details Erros de negócio são retornados por std::expected e preservam os registros.
/// Falhas de infraestrutura podem propagar exceções do repositório.
class IServiceOrderService {
public:
    virtual ~IServiceOrderService() = default;

    /**
     * @brief Abre uma nova ordem de serviço no estado `PendingBudget`.
     *
     * Operação restrita ao perfil de Mecânico.
     *
     * @param user Usuário que solicita a abertura da ordem.
     * @param data Dados iniciais necessários para criação da ordem de serviço.
     * @return Identificador único da ordem criada ou `OrderError`
     *         (`AcessDenied`, `InvalidData`).
     */
    virtual std::expected<int, OrderError> openSO(const User& user, const OpeningData& data) = 0;

    /**
     * @brief Lista todas as ordens de serviço no estado `PendingBudget`.
     *
     * Operação restrita ao perfil de Almoxarife.
     *
     * @param user Usuário que solicita a consulta.
     * @return Vetor com as ordens pendentes de orçamento ou `OrderError`
     *         (`AcessDenied`).
     */
    virtual std::expected<std::vector<ServiceOrder>, OrderError> searchNewSO(const User& user) = 0;

    /**
     * @brief Anexa um orçamento a uma ordem de serviço e altera seu estado para `PendingAcceptance`.
     *
     * Operação restrita ao perfil de Almoxarife.
     *
     * @param user Usuário que envia o orçamento.
     * @param soId Identificador único da ordem de serviço.
     * @param budget Orçamento a ser vinculado à ordem.
     * @return `void` em caso de sucesso ou `OrderError`
     *         (`AcessDenied`, `InvalidData`, `ServiceOrderNotFound`, `InvalidTransition`).
     */
    virtual std::expected<void, OrderError> sendBudget(const User& user, int soId,
                                               const Budget& budget) = 0;

    /**
     * @brief Recusa uma ordem de serviço por falta de estoque, alterando seu estado para `RejectedLackOfStock`.
     *
     * Operação restrita ao perfil de Almoxarife.
     *
     * @param user Usuário que registra a recusa.
     * @param soId Identificador único da ordem de serviço.
     * @return `void` em caso de sucesso ou `OrderError`
     *         (`AcessDenied`, `ServiceOrderNotFound`, `InvalidTransition`).
     */
    virtual std::expected<void, OrderError> rejectDueLackOfStock(const User& user, int soId) = 0;

    /**
     * @brief Consulta uma ordem de serviço específica conforme a visibilidade do usuário.
     *
     * Equivalente a `checkSOById()`.
     *
     * @param user Usuário que realiza a consulta.
     * @param soId Identificador único da ordem de serviço.
     * @return A ordem de serviço encontrada ou `OrderError`
     *         (`AcessDenied`, `ServiceOrderNotFound`).
     */
    virtual std::expected<ServiceOrder, OrderError> checkSO(const User& user, int soId) = 0;

    /**
     * @brief Lista as ordens de serviço visíveis para o perfil do usuário.
     *
     * Regras de visibilidade por perfil:
     * - Gerente: todas as ordens cadastradas.
     * - Cliente: próprias ordens que não foram recusadas.
     * - Mecânico: ordens abertas por ele.
     * - Almoxarife: acesso negado (`AcessDenied`).
     *
     * @param user Usuário que realiza a consulta.
     * @return Vetor com as ordens acessíveis ao usuário ou `OrderError`
     *         (`AcessDenied`).
     */
    virtual std::expected<std::vector<ServiceOrder>, OrderError> checkSO(const User& user) = 0;

    /**
     * @brief Consulta uma ordem de serviço pelo seu identificador, respeitando a visibilidade do perfil.
     *
     * @param user Usuário que realiza a consulta.
     * @param soId Identificador único da ordem de serviço.
     * @return A ordem de serviço encontrada ou `OrderError`
     *         (`AcessDenied`, `ServiceOrderNotFound`).
     */
    virtual std::expected<ServiceOrder, OrderError> checkSOById(const User& user, int soId) = 0;

    /**
     * @brief Lista todas as ordens de serviço no estado `RejectedLackOfStock`.
     *
     * Operação restrita ao perfil de Gerente.
     *
     * @param user Usuário que solicita a listagem.
     * @return Vetor com as ordens recusadas por falta de estoque ou `OrderError`
     *         (`AcessDenied`).
     */
    virtual std::expected<std::vector<ServiceOrder>, OrderError> listRejectedDueLackOfStock(
        const User& user) = 0;

protected:
    IServiceOrderService() = default;
    IServiceOrderService(const IServiceOrderService&) = default;
    IServiceOrderService& operator=(const IServiceOrderService&) = default;
};

}  // namespace mecanica360
