/**
 * @file ServiceOrderGatewayAdapter.h
 * @brief Adaptador de teste que liga o `ServiceOrderService` real à porta `gui::OrderGateway`.
 *
 * Permite que os testes de aceitação da GUI usem as regras de negócio reais (permissões,
 * validações, máquina de estados) sem depender do dublê `StubOrderGateway`.
 *
 * @note Existe apenas para os testes. O adaptador de produção pertence à integração
 *       (issue #75) e fica fora do módulo `gui`; quando `IServiceOrderService` (issue #43)
 *       estiver disponível na `develop`, este adaptador deve ser substituído por ela.
 */

#pragma once

#include <expected>
#include <vector>

#include "OpeningData.h"
#include "ServiceOrder.h"
#include "ServiceOrderService.h"
#include "Types.h"
#include "ValueClasses.h"
#include "gui/OrderGateway.h"

/**
 * @brief Encaminha cada operação de `gui::OrderGateway` ao `ServiceOrderService` injetado.
 *
 * Não acrescenta nem altera regra alguma: devolve exatamente o `std::expected` do serviço.
 */
class ServiceOrderGatewayAdapter : public mecanica360::gui::OrderGateway {
public:
    using Error = mecanica360::OrderError;
    using Orders = std::vector<mecanica360::ServiceOrder>;

    /// @param service Serviço de negócio; precisa viver mais que o adaptador.
    explicit ServiceOrderGatewayAdapter(mecanica360::ServiceOrderService& service)
        : service_(service) {}

    std::expected<int, Error> openSO(const mecanica360::User& user,
                                     const mecanica360::OpeningData& data) override {
        return service_.openSO(user, data);
    }

    std::expected<Orders, Error> searchNewSO(const mecanica360::User& user) override {
        return service_.searchNewSO(user);
    }

    std::expected<void, Error> sendBudget(const mecanica360::User& user, int soId,
                                          const mecanica360::Budget& budget) override {
        return service_.sendBudget(user, soId, budget);
    }

    std::expected<void, Error> rejectDueLackOfStock(const mecanica360::User& user,
                                                    int soId) override {
        return service_.rejectDueLackOfStock(user, soId);
    }

    std::expected<Orders, Error> checkSO(const mecanica360::User& user) override {
        return service_.checkSO(user);
    }

    std::expected<mecanica360::ServiceOrder, Error> checkSOById(const mecanica360::User& user,
                                                                int soId) override {
        return service_.checkSOById(user, soId);
    }

    std::expected<Orders, Error> listRejectedDueLackOfStock(
        const mecanica360::User& user) override {
        return service_.listRejectedDueLackOfStock(user);
    }

 private:
    mecanica360::ServiceOrderService& service_;
};
