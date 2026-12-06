/**
 * @file OrderSamples.h
 * @brief Ordens de serviço de exemplo para os testes de GUI.
 */

#pragma once

#include <string>

#include "OpeningData.h"
#include "ServiceOrder.h"
#include "ValueClasses.h"

/// @brief Cria uma OS em `PendingBudget` com o identificador e a placa indicados.
inline mecanica360::ServiceOrder makeOrder(int id, const std::string& plate, int mechanicId = 7) {
    mecanica360::OpeningData data;
    data.clientId = 1;
    data.vehicle = mecanica360::Vehicle(plate, "Fiat Uno", 2015);
    data.diagnosis = "Freio com ruído";
    data.parts.emplace_back("Pastilha de freio", 2);
    data.labor = 100.0;
    data.deadline = 3;
    mecanica360::ServiceOrder order(data, mechanicId);
    order.assignId(id);
    return order;
}
