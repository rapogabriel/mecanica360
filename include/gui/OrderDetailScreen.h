/**
 * @file OrderDetailScreen.h
 * @brief Tela T5: detalhe de uma OS com orçamento e histórico de estados.
 */

#pragma once

#include <optional>

#include <QWidget>

#include "ServiceOrder.h"
#include "ValueClasses.h"

class QLabel;
class QTableWidget;

namespace mecanica360::gui {

class ErrorPresenter;
class OrderGateway;

/**
 * @brief Mostra os dados completos de uma OS (`OrderGateway::checkSOById`).
 *
 * Exibe veículo, diagnóstico, peças, estimativas, orçamento (se houver) e o histórico de
 * transições. Somente leitura; a visibilidade da OS é decidida pelo serviço.
 */
class OrderDetailScreen : public QWidget {
    Q_OBJECT
public:
    OrderDetailScreen(OrderGateway& gateway, ErrorPresenter& errors, QWidget* parent = nullptr);

    /// @brief Define o usuário que consulta.
    void setUser(const mecanica360::User& user);

    /// @brief Carrega e exibe a OS; em caso de erro o serviço é consultado e a mensagem é mostrada.
    void showOrder(int orderId);

    /// @brief Identificador da OS exibida, se a última consulta teve sucesso.
    std::optional<int> orderId() const;

signals:
    /// @brief O usuário pediu para voltar à tela de origem.
    void backRequested();

private:
    void display(const mecanica360::ServiceOrder& order);

    OrderGateway& gateway_;
    ErrorPresenter& errors_;
    std::optional<mecanica360::User> user_;
    std::optional<int> orderId_;

    QLabel* text_ = nullptr;
    QTableWidget* history_ = nullptr;
};

}  // namespace mecanica360::gui
