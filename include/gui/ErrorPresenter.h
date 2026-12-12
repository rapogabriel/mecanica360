/**
 * @file ErrorPresenter.h
 * @brief Exibe erros de negócio na barra de status da janela.
 */

#pragma once

#include <QObject>
#include <QString>

#include "Types.h"

class QStatusBar;

namespace mecanica360::gui {

/**
 * @brief Componente único de apresentação de `OrderError`.
 *
 * Usa a barra de status (sem diálogo modal), o que também facilita os testes
 * automatizados. Não contém regra de negócio.
 */
class ErrorPresenter : public QObject {
    Q_OBJECT
public:
    /**
     * @param statusBar Barra de status onde a mensagem será mostrada (pode ser nula).
     * @param parent Objeto pai.
     */
    explicit ErrorPresenter(QStatusBar* statusBar, QObject* parent = nullptr);

    /// @brief Mostra a mensagem do erro e emite `errorShown`.
    void show(mecanica360::OrderError error);

    /// @brief Mostra uma mensagem informativa (sucesso) na barra de status, sem estilo de erro.
    void showInfo(const QString& message);

signals:
    /// @brief Emitido a cada erro exibido, com o texto mostrado ao usuário.
    void errorShown(const QString& message);

private:
    void setErrorStyle(bool on);

    QStatusBar* statusBar_;
};

}  // namespace mecanica360::gui
