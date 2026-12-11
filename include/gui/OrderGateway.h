/**
 * @file OrderGateway.h
 * @brief Porta de acesso da GUI às operações de ordem de serviço.
 *
 * A GUI conhece apenas esta interface abstrata, nunca o serviço concreto nem a persistência.
 * As assinaturas espelham as 7 operações de `IServiceOrderService`.
 *
 * @note Em produção, `OrderGatewayAdapter` (`src/presentation/QtViewFactory.cpp`) adapta esta
 *       porta a `IServiceOrderService`, que já existe na `develop`. Manter a porta ou
 *       substituí-la pela interface pública (mesmas operações, mesmos tipos) é decisão do grupo.
 */

#pragma once

#include <expected>
#include <vector>

#include "OpeningData.h"
#include "ServiceOrder.h"
#include "Types.h"
#include "ValueClasses.h"

namespace mecanica360::gui {

/**
 * @brief Contrato que as telas usam para pedir operações de negócio.
 *
 * Cada operação devolve `std::expected` e quem decide permissões e validade dos dados é o
 * serviço por trás da porta; a GUI só apresenta o resultado.
 */
class OrderGateway {
public:
    virtual ~OrderGateway() = default;

    /// @brief Abre uma OS (perfil Mecânico). Devolve o identificador da OS criada.
    virtual std::expected<int, OrderError> openSO(const User& user, const OpeningData& data) = 0;

    /// @brief Lista as OS pendentes de orçamento (perfil Almoxarife).
    virtual std::expected<std::vector<ServiceOrder>, OrderError> searchNewSO(const User& user) = 0;

    /// @brief Envia o orçamento de uma OS (perfil Almoxarife).
    virtual std::expected<void, OrderError> sendBudget(const User& user, int soId,
                                                       const Budget& budget) = 0;

    /// @brief Recusa uma OS por falta de estoque (perfil Almoxarife).
    virtual std::expected<void, OrderError> rejectDueLackOfStock(const User& user, int soId) = 0;

    /// @brief Lista as OS visíveis ao perfil do usuário.
    virtual std::expected<std::vector<ServiceOrder>, OrderError> checkSO(const User& user) = 0;

    /// @brief Consulta uma OS pelo identificador, respeitando a visibilidade do perfil.
    virtual std::expected<ServiceOrder, OrderError> checkSOById(const User& user, int soId) = 0;

    /// @brief Lista as OS recusadas por falta de estoque (perfil Gerente).
    virtual std::expected<std::vector<ServiceOrder>, OrderError> listRejectedDueLackOfStock(
        const User& user) = 0;
};

}  // namespace mecanica360::gui
