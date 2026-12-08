/**
 * @file NavigationMap.h
 * @brief Mapa de telas por perfil (contrato da GUI, ver MapaDeTelas.md).
 */

#pragma once

#include <vector>

#include <QString>

#include "Types.h"

namespace mecanica360::gui {

/// @brief Telas da aplicação (T0 a T6 do contrato da GUI).
enum class Screen {
    Identification,  ///< T0: identificação do usuário e perfil.
    OpenOrder,       ///< T1: abrir ordem de serviço (Mecânico).
    PendingOrders,   ///< T2: OS pendentes de orçamento (Almoxarife).
    SendBudget,      ///< T3: enviar orçamento (Almoxarife, a partir de T2).
    OrderList,       ///< T4: listagem de OS (Mecânico, Cliente, Gerente).
    OrderDetail,     ///< T5: detalhe da OS (a partir de T4/T6).
    RejectedOrders   ///< T6: OS recusadas por falta de estoque (Gerente).
};

/// @brief Título da tela em português.
QString screenTitle(Screen screen);

/// @brief Nome do perfil em português (Cliente, Mecânico, Almoxarife, Gerente).
QString roleName(mecanica360::Role role);

/// @brief Telas que aparecem no menu lateral do perfil, na ordem de exibição.
std::vector<Screen> menuFor(mecanica360::Role role);

/**
 * @brief Indica se o perfil pode acessar a tela (inclui telas alcançadas por navegação).
 *
 * Apenas organiza a exibição: a decisão de acesso a cada operação continua sendo do serviço.
 */
bool isAllowed(mecanica360::Role role, Screen screen);

}  // namespace mecanica360::gui
