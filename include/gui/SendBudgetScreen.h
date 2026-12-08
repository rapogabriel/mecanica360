/**
 * @file SendBudgetScreen.h
 * @brief Tela T3: envio de orçamento de uma OS (perfil Almoxarife).
 */

#pragma once

#include <optional>

#include <QWidget>

#include "ServiceOrder.h"
#include "ValueClasses.h"

class QDoubleSpinBox;
class QLabel;
class QSpinBox;

namespace mecanica360::gui {

class ErrorPresenter;
class OrderGateway;

/**
 * @brief Formulário de orçamento (peças, mão de obra e prazo) de uma OS escolhida na tela T2.
 *
 * Chama `OrderGateway::sendBudget`. Valores inválidos ou transições não permitidas são
 * rejeitados pelo serviço e exibidos pelo `ErrorPresenter`, mantendo o formulário.
 */
class SendBudgetScreen : public QWidget {
    Q_OBJECT
public:
    /**
     * @param gateway Porta de negócio (deve viver mais que a tela).
     * @param errors Componente de exibição de erros (deve viver mais que a tela).
     * @param parent Widget pai.
     */
    SendBudgetScreen(OrderGateway& gateway, ErrorPresenter& errors, QWidget* parent = nullptr);

    /// @brief Define o usuário que envia o orçamento.
    void setUser(const mecanica360::User& user);

    /// @brief Escolhe a OS e pré-preenche mão de obra e prazo com as estimativas do Mecânico.
    void setOrder(const mecanica360::ServiceOrder& order);

    /// @brief Identificador da OS em edição, se houver.
    std::optional<int> orderId() const;

signals:
    /// @brief Orçamento aceito pelo serviço.
    void budgetSent(int orderId);

    /// @brief O usuário voltou à lista sem enviar.
    void cancelled();

private:
    void updateTotal();
    void submit();

    OrderGateway& gateway_;
    ErrorPresenter& errors_;
    std::optional<mecanica360::User> user_;
    std::optional<int> orderId_;

    QLabel* summary_ = nullptr;
    QDoubleSpinBox* partsValue_ = nullptr;
    QDoubleSpinBox* laborValue_ = nullptr;
    QSpinBox* deadline_ = nullptr;
    QLabel* total_ = nullptr;
};

}  // namespace mecanica360::gui
