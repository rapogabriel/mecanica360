/**
 * @file AcceptanceSupport.h
 * @brief Cenário e utilitários compartilhados pelos testes de aceitação da GUI.
 *
 * O cenário (`AcceptanceWorld`) monta o conjunto real: `FakeRepository` -> `ServiceOrderService`
 * -> `ServiceOrderGatewayAdapter`. A GUI é exercitada sobre ele, sem dublês de negócio.
 */

#pragma once

#include <string>

#include <catch2/catch_test_macros.hpp>

#include <QObject>
#include <QString>
#include <QTableWidget>

#include "FakeRepository.h"
#include "OpeningData.h"
#include "ServiceOrderGatewayAdapter.h"
#include "ServiceOrderService.h"
#include "Types.h"
#include "ValueClasses.h"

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
 * @brief Repositório falso, serviço real e adaptador, prontos para alimentar a GUI.
 *
 * Os métodos `seed*` preparam o estado inicial pelo próprio serviço (nunca pelo repositório),
 * de modo que as OS criadas respeitam as regras de negócio.
 */
struct AcceptanceWorld {
    mecanica360::FakeRepository repository;
    mecanica360::ServiceOrderService service{repository};
    ServiceOrderGatewayAdapter gateway{service};

    /// @brief Abre uma OS (estado `PendingBudget`) e devolve o identificador.
    int seedOrder(int clientId, const std::string& plate, int mechanicId = 7) {
        const mecanica360::User mechanic(mechanicId, "Mecanico", mecanica360::Role::Mechanic);
        const auto opened = service.openSO(mechanic, makeOpeningData(clientId, plate));
        REQUIRE(opened.has_value());
        return *opened;
    }

    /// @brief Envia o orçamento da OS pelo Almoxarife (vai para `PendingAcceptance`).
    void seedBudget(int orderId, double partsValue = 250.5, int deadline = 5) {
        const mecanica360::User stockroom(3, "Ana", mecanica360::Role::Stockroom);
        const auto sent =
            service.sendBudget(stockroom, orderId, mecanica360::Budget(partsValue, 100.0, deadline));
        REQUIRE(sent.has_value());
    }

    /// @brief Recusa a OS por falta de estoque pelo Almoxarife (vai para `RejectedLackOfStock`).
    void seedRejection(int orderId) {
        const mecanica360::User stockroom(3, "Ana", mecanica360::Role::Stockroom);
        const auto rejected = service.rejectDueLackOfStock(stockroom, orderId);
        REQUIRE(rejected.has_value());
    }
};

/**
 * @brief Localiza um filho pelo nome do objeto e falha o teste (sem travar) se não existir.
 *
 * É chamada em quase todos os cenários; o grafo de chamadores (acima de `DOT_GRAPH_MAX_NODES`)
 * não agrega informação e por isso é omitido.
 *
 * @hidecallergraph
 */
template <typename T>
T* require(QObject* root, const char* objectName) {
    T* child = root->findChild<T*>(QString::fromLatin1(objectName));
    REQUIRE(child != nullptr);
    return child;
}

/// @brief Texto da célula (linha, coluna) da tabela; falha o teste se a célula não existir.
inline QString cellText(const QTableWidget* table, int row, int column) {
    const QTableWidgetItem* item = table->item(row, column);
    REQUIRE(item != nullptr);
    return item->text();
}
