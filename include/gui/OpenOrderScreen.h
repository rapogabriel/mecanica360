/**
 * @file OpenOrderScreen.h
 * @brief Tela T1: formulário de abertura de ordem de serviço (perfil Mecânico).
 */

#pragma once

#include <optional>

#include <QString>
#include <QWidget>

#include "OpeningData.h"
#include "ValueClasses.h"

class QDoubleSpinBox;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace mecanica360::gui {

class ErrorPresenter;
class OrderGateway;

/**
 * @brief Formulário que reúne os dados de abertura e chama `OrderGateway::openSO`.
 *
 * A tela só confere o preenchimento dos campos obrigatórios (código do cliente, placa, modelo
 * e diagnóstico): se algum estiver vazio, mostra `InvalidData` sem chamar o serviço. As regras
 * de negócio continuam sendo do serviço, cujos erros são exibidos pelo `ErrorPresenter`
 * (formulário preservado para correção). Em caso de sucesso o formulário é limpo e
 * `orderOpened` é emitido.
 */
class OpenOrderScreen : public QWidget {
    Q_OBJECT
public:
    /**
     * @param gateway Porta de negócio (deve viver mais que a tela).
     * @param errors Componente de exibição de erros (deve viver mais que a tela).
     * @param parent Widget pai.
     */
    OpenOrderScreen(OrderGateway& gateway, ErrorPresenter& errors, QWidget* parent = nullptr);

    /// @brief Define o usuário que abrirá a OS.
    void setUser(const mecanica360::User& user);

    /// @brief Acrescenta uma linha à tabela de peças necessárias.
    void addPartRow(const QString& description = QString(), int quantity = 1);

    /// @brief Volta todos os campos aos valores iniciais.
    void clearForm();

    /// @brief Converte o conteúdo atual do formulário em `OpeningData` (linhas de peça sem descrição são ignoradas).
    mecanica360::OpeningData collect() const;

signals:
    /// @brief Emitido quando a OS foi aberta, com o identificador devolvido pelo serviço.
    void orderOpened(int orderId);

private:
    void submit();
    void removeSelectedPart();

    OrderGateway& gateway_;
    ErrorPresenter& errors_;
    std::optional<mecanica360::User> user_;

    QSpinBox* clientId_ = nullptr;
    QLineEdit* plate_ = nullptr;
    QLineEdit* model_ = nullptr;
    QSpinBox* year_ = nullptr;
    QPlainTextEdit* diagnosis_ = nullptr;
    QTableWidget* parts_ = nullptr;
    QDoubleSpinBox* labor_ = nullptr;
    QSpinBox* deadline_ = nullptr;
};

}  // namespace mecanica360::gui
