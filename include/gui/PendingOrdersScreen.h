/**
 * @file PendingOrdersScreen.h
 * @brief Tela T2: OS pendentes de orçamento, com recusa por falta de estoque (perfil Almoxarife).
 */

#pragma once

#include <functional>
#include <optional>
#include <vector>

#include <QString>
#include <QWidget>

#include "ServiceOrder.h"
#include "ValueClasses.h"

class QLabel;
class QTableWidget;

namespace mecanica360::gui {

class ErrorPresenter;
class OrderGateway;

/**
 * @brief Lista as OS em `PendingBudget` (`OrderGateway::searchNewSO`).
 *
 * Daqui o Almoxarife pede o envio de orçamento (a tela T3 é aberta por quem escuta
 * `budgetRequested`) ou recusa a OS por falta de estoque (`rejectDueLackOfStock`),
 * esta última sempre depois de uma confirmação. Permissões e estados válidos são decididos
 * pelo serviço; a tela só apresenta o resultado.
 */
class PendingOrdersScreen : public QWidget {
    Q_OBJECT
public:
    /**
     * @param gateway Porta de negócio (deve viver mais que a tela).
     * @param errors Componente de exibição de erros (deve viver mais que a tela).
     * @param parent Widget pai.
     */
    PendingOrdersScreen(OrderGateway& gateway, ErrorPresenter& errors, QWidget* parent = nullptr);

    /// @brief Define o usuário que consulta e opera as OS.
    void setUser(const mecanica360::User& user);

    /// @brief Recarrega a lista a partir do serviço (sem usuário, apenas esvazia).
    void refresh();

    /**
     * @brief Substitui a pergunta de confirmação da recusa (por padrão, uma caixa Sim/Não).
     *
     * Permite testes automatizados sem diálogo modal.
     */
    void setConfirmation(std::function<bool(const QString&)> confirm);

    /// @brief Quantidade de OS atualmente listadas.
    int orderCount() const;

signals:
    /// @brief O Almoxarife pediu para enviar orçamento da OS selecionada.
    void budgetRequested(const mecanica360::ServiceOrder& order);

    /// @brief A OS foi recusada por falta de estoque (já confirmada pelo serviço).
    void orderRejected(int orderId);

private:
    std::optional<int> selectedIndex() const;
    void requestBudget();
    void rejectSelected();

    OrderGateway& gateway_;
    ErrorPresenter& errors_;
    std::optional<mecanica360::User> user_;
    std::vector<mecanica360::ServiceOrder> orders_;
    std::function<bool(const QString&)> confirm_;

    QTableWidget* table_ = nullptr;
    QLabel* emptyLabel_ = nullptr;
};

}  // namespace mecanica360::gui
