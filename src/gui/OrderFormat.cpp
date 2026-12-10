/**
 * @file OrderFormat.cpp
 * @brief Implementação das funções de formatação da GUI.
 */

#include "gui/OrderFormat.h"

#include <QDateTime>
#include <QLocale>

namespace mecanica360::gui {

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

QString formatMoney(double value) {
    const QLocale locale(QLocale::Portuguese, QLocale::Brazil);
    return QStringLiteral("R$ %1").arg(locale.toString(value, 'f', 2));
}

QString formatInstant(std::time_t instant) {
    return QDateTime::fromSecsSinceEpoch(static_cast<qint64>(instant))
        .toString(QStringLiteral("dd/MM/yyyy HH:mm"));
}

}  // namespace mecanica360::gui
