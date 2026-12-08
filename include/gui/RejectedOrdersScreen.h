/**
 * @file RejectedOrdersScreen.h
 * @brief Tela T6: OS recusadas por falta de estoque (perfil Gerente).
 */

#pragma once

#include <optional>
#include <vector>

#include <QWidget>

#include "ServiceOrder.h"
#include "ValueClasses.h"

class QLabel;
class QTableWidget;

namespace mecanica360::gui {

class ErrorPresenter;
class OrderGateway;

/**
 * @brief Lista as OS em `RejectedLackOfStock` (`OrderGateway::listRejectedDueLackOfStock`).
 *
 * Somente leitura. A permissão (apenas Gerente) é verificada pelo serviço: outros perfis
 * recebem a mensagem de acesso negado.
 */
class RejectedOrdersScreen : public QWidget {
    Q_OBJECT
public:
    RejectedOrdersScreen(OrderGateway& gateway, ErrorPresenter& errors, QWidget* parent = nullptr);

    /// @brief Define o usuário que consulta.
    void setUser(const mecanica360::User& user);

    /// @brief Recarrega a lista (sem usuário, apenas esvazia).
    void refresh();

    /// @brief Quantidade de OS listadas.
    int orderCount() const;

signals:
    /// @brief O usuário pediu o detalhe da OS indicada.
    void detailRequested(int orderId);

private:
    void openSelected();

    OrderGateway& gateway_;
    ErrorPresenter& errors_;
    std::optional<mecanica360::User> user_;
    std::vector<mecanica360::ServiceOrder> orders_;

    QTableWidget* table_ = nullptr;
    QLabel* emptyLabel_ = nullptr;
};

}  // namespace mecanica360::gui
