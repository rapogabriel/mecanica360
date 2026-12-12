/**
 * @file NavigationMap.cpp
 * @brief Implementação do mapa de telas por perfil.
 */

#include "gui/NavigationMap.h"

#include <algorithm>

namespace mecanica360::gui {

namespace {

/// @brief Inclui destinos secundários alcançáveis pelo perfil mesmo fora do menu.
std::vector<Screen> allowedScreens(Role role) {
    switch (role) {
        case Role::Mechanic:
            return {Screen::OpenOrder, Screen::OrderList, Screen::OrderDetail};
        case Role::Stockroom:
            return {Screen::PendingOrders, Screen::SendBudget};
        case Role::Customer:
            return {Screen::OrderList, Screen::OrderDetail};
        case Role::Manager:
            return {Screen::OrderList, Screen::OrderDetail, Screen::RejectedOrders};
    }
    return {};
}

}  // namespace

/// @brief Traduz o destino para o título usado na navegação.
QString screenTitle(Screen screen) {
    switch (screen) {
        case Screen::Identification:
            return QStringLiteral("Identificação");
        case Screen::OpenOrder:
            return QStringLiteral("Abrir ordem de serviço");
        case Screen::PendingOrders:
            return QStringLiteral("OS pendentes de orçamento");
        case Screen::SendBudget:
            return QStringLiteral("Enviar orçamento");
        case Screen::OrderList:
            return QStringLiteral("Ordens de serviço");
        case Screen::OrderDetail:
            return QStringLiteral("Detalhe da OS");
        case Screen::RejectedOrders:
            return QStringLiteral("Recusadas por falta de estoque");
    }
    return {};
}

/// @brief Apresenta o perfil em português na identificação da sessão.
QString roleName(Role role) {
    switch (role) {
        case Role::Customer:
            return QStringLiteral("Cliente");
        case Role::Mechanic:
            return QStringLiteral("Mecânico");
        case Role::Stockroom:
            return QStringLiteral("Almoxarife");
        case Role::Manager:
            return QStringLiteral("Gerente");
    }
    return {};
}

/// @brief Ordena os pontos de entrada do perfil, com a tela inicial na primeira posição.
std::vector<Screen> menuFor(Role role) {
    switch (role) {
        case Role::Mechanic:
            return {Screen::OpenOrder, Screen::OrderList};
        case Role::Stockroom:
            return {Screen::PendingOrders};
        case Role::Customer:
            return {Screen::OrderList};
        case Role::Manager:
            return {Screen::OrderList, Screen::RejectedOrders};
    }
    return {};
}

/// @brief Libera a identificação e restringe os demais destinos pelo mapa do perfil.
bool isAllowed(Role role, Screen screen) {
    if (screen == Screen::Identification) {
        return true;
    }
    const std::vector<Screen> allowed = allowedScreens(role);
    return std::find(allowed.begin(), allowed.end(), screen) != allowed.end();
}

}  // namespace mecanica360::gui
