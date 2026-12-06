/**
 * @file OrderFormat.h
 * @brief Formatação de estados, valores e datas para exibição nas telas.
 */

#pragma once

#include <ctime>

#include <QString>

#include "Types.h"

namespace mecanica360::gui {

/// @brief Nome do estado da OS em português.
QString statusName(mecanica360::OrderStatus status);

/// @brief Valor monetário no formato `R$ 1234.50` (duas casas decimais).
QString formatMoney(double value);

/// @brief Instante no formato `dd/MM/yyyy HH:mm`, no fuso local.
QString formatInstant(std::time_t instant);

}  // namespace mecanica360::gui
