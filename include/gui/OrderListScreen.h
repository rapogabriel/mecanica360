/**
 * @file OrderListScreen.h
 * @brief Tela T4: listagem de OS conforme o perfil (Mecânico, Cliente e Gerente) e busca direta
 *        por número da OS.
 */

#pragma once

#include <optional>
#include <vector>

#include <QWidget>

#include "ServiceOrder.h"
#include "ValueClasses.h"

class QLabel;
class QLineEdit;
class QTableWidget;

namespace mecanica360::gui {

class ErrorPresenter;
class OrderGateway;

/**
 * @brief Lista as OS que o serviço considera visíveis ao usuário (`OrderGateway::checkSO`) e
 *        permite localizar uma OS diretamente pelo número (`OrderGateway::checkSOById`).
 *
 * A regra de visibilidade por perfil pertence ao serviço; a tela só apresenta o resultado
 * e permite abrir o detalhe (T5) de uma OS.
 *
 * A busca por número valida a entrada (vazia ou não numérica) antes de chamar o serviço. Se a
 * OS for localizada, a tela emite `detailRequested` e o fluxo de detalhe existente mostra
 * estado e histórico; se o serviço negar o acesso ou não encontrar a OS, a mensagem é
 * exibida pelo `ErrorPresenter` e a tela permanece na lista, sem selecionar nenhuma linha.
 */
class OrderListScreen : public QWidget {
    Q_OBJECT
public:
    OrderListScreen(OrderGateway& gateway, ErrorPresenter& errors, QWidget* parent = nullptr);

    /// @brief Define o usuário que consulta.
    void setUser(const mecanica360::User& user);

    /// @brief Recarrega a lista (sem usuário, apenas esvazia).
    void refresh();

    /// @brief Quantidade de OS listadas.
    int orderCount() const;

    /// @brief Limpa o campo de busca por número (usado ao trocar de usuário).
    void clearSearch();

signals:
    /// @brief O usuário pediu o detalhe da OS indicada.
    void detailRequested(int orderId);

private:
    void openSelected();
    void searchById();

    OrderGateway& gateway_;
    ErrorPresenter& errors_;
    std::optional<mecanica360::User> user_;
    std::vector<mecanica360::ServiceOrder> orders_;

    QTableWidget* table_ = nullptr;
    QLabel* emptyLabel_ = nullptr;
    QLineEdit* searchEdit_ = nullptr;
};

}  // namespace mecanica360::gui
