/**
 * @file AcceptanceSupport.h
 * @brief Cenário e utilitários compartilhados pelos testes de aceitação da GUI.
 *
 * O cenário monta um banco SQLite temporário e um serviço padrão pelas fábricas públicas.
 * `ServiceOrderGatewayAdapter` encaminha as operações da GUI ao serviço real.
 */

#pragma once

#include <string>

#include <catch2/catch_test_macros.hpp>

#include <QObject>
#include <QString>
#include <QTableWidget>

#include "ServiceOrderApi.h"
#include "TemporaryDirectory.h"
#include "GuiLookup.h"
#include "ServiceOrderGatewayAdapter.h"

/// @brief Dados de abertura válidos (cliente, placa e peça) para preparar OS nos cenários.
inline mecanica360::OpeningData makeOpeningData(int clientId, const std::string& plate,
                                                const std::string& model = "Fiat Uno",
                                                int year = 2015) {
    mecanica360::OpeningData data;
    data.clientId = clientId;
    data.vehicle = mecanica360::Vehicle(plate, model, year);
    data.diagnosis = "Freio com ruído";
    data.parts.emplace_back("Pastilha de freio", 2);
    data.labor = 100.0;
    data.deadline = 3;
    return data;
}

/**
 * @brief Banco SQLite exclusivo, serviço real e adaptador, prontos para alimentar a GUI.
 *
 * Os métodos `seed*` preparam o estado inicial pelo próprio serviço (nunca pelo repositório),
 * de modo que as OS criadas respeitam as regras de negócio.
 */
struct AcceptanceWorld {
    // Destruído por último, após a conexão ser fechada.
    fx::TemporaryDirectory directory;
    std::unique_ptr<mecanica360::ServiceOrderRepository> repository =
        mecanica360::defaultRepositoryFactory().create({
            .repository = mecanica360::RepositoryKind::Sqlite,
            .sqlitePath = (directory.path / "orders.db").string()});
    std::unique_ptr<mecanica360::IServiceOrderService> service =
        mecanica360::defaultServiceFactory().create(*repository);
    ServiceOrderGatewayAdapter gateway{*service};

    /// @brief Abre uma OS (estado `PendingBudget`) e devolve o identificador.
    int seedOrder(int clientId, const std::string& plate, int mechanicId = 7) {
        const mecanica360::User mechanic(mechanicId, "Mecanico", mecanica360::Role::Mechanic);
        const auto opened = service->openSO(mechanic, makeOpeningData(clientId, plate));
        REQUIRE(opened.has_value());
        return *opened;
    }

    /// @brief Envia o orçamento da OS pelo Almoxarife (vai para `PendingAcceptance`).
    void seedBudget(int orderId, double partsValue = 250.5, int deadline = 5) {
        const mecanica360::User stockroom(3, "Ana", mecanica360::Role::Stockroom);
        const auto sent =
            service->sendBudget(stockroom, orderId, mecanica360::Budget(partsValue, 100.0, deadline));
        REQUIRE(sent.has_value());
    }

    /// @brief Recusa a OS por falta de estoque pelo Almoxarife (vai para `RejectedLackOfStock`).
    void seedRejection(int orderId) {
        const mecanica360::User stockroom(3, "Ana", mecanica360::Role::Stockroom);
        const auto rejected = service->rejectDueLackOfStock(stockroom, orderId);
        REQUIRE(rejected.has_value());
    }
};
