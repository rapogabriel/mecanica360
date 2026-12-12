/**
 * @file OrderFormat.cpp
 * @brief Formata estados, valores em reais e instantes do histórico para a GUI.
 */

#include "gui/OrderFormat.h"

#include <QDateTime>
#include <QLocale>

namespace mecanica360::gui {

/// @brief Converte o estado de domínio para a descrição exibida nas listas e detalhes.
QString statusName(OrderStatus status) {
    switch (status) {
        case OrderStatus::PendingBudget:
            return QStringLiteral("Aguardando orçamento");
        case OrderStatus::PendingAcceptance:
            return QStringLiteral("Aguardando aceite do cliente");
        case OrderStatus::RejectedLackOfStock:
            return QStringLiteral("Recusada por falta de estoque");
    }
    return {};
}

/// @brief Exibe reais com duas casas decimais e separadores brasileiros.
QString formatMoney(double value) {
    const QLocale locale(QLocale::Portuguese, QLocale::Brazil);
    return QStringLiteral("R$ %1").arg(locale.toString(value, 'f', 2));
}

/// @brief Converte segundos desde a época Unix para data e hora locais com precisão de minutos.
QString formatInstant(std::time_t instant) {
    return QDateTime::fromSecsSinceEpoch(static_cast<qint64>(instant))
        .toString(QStringLiteral("dd/MM/yyyy HH:mm"));
}

}  // namespace mecanica360::gui
