/**
 * @file ErrorPresenter.cpp
 * @brief Apresenta erros e avisos temporários na barra de status e sinaliza falhas à janela.
 */

#include "gui/ErrorPresenter.h"

#include <QStatusBar>
#include <QStyle>

#include "gui/ErrorMessages.h"

namespace mecanica360::gui {

/// @brief Restaura o estilo normal quando a mensagem da barra expira.
ErrorPresenter::ErrorPresenter(QStatusBar* statusBar, QObject* parent)
    : QObject(parent), statusBar_(statusBar) {
    if (statusBar_ != nullptr) {
        connect(statusBar_, &QStatusBar::messageChanged, this, [this](const QString& message) {
            if (message.isEmpty()) {
                setErrorStyle(false);
            }
        });
    }
}

/// @brief Sinaliza o erro traduzido mesmo quando não há barra de status.
void ErrorPresenter::show(OrderError error) {
    const QString message = errorMessage(error);
    if (statusBar_ != nullptr) {
        setErrorStyle(true);
        statusBar_->showMessage(message, 8000);
    }
    emit errorShown(message);
}

/// @brief Substitui o destaque de erro por uma informação temporária.
void ErrorPresenter::showInfo(const QString& message) {
    if (statusBar_ != nullptr) {
        setErrorStyle(false);
        statusBar_->showMessage(message, 6000);
    }
}

/// @brief Reaplica o estilo Qt após alterar a propriedade de erro da barra.
void ErrorPresenter::setErrorStyle(bool on) {
    statusBar_->setProperty("error", on);
    statusBar_->style()->unpolish(statusBar_);
    statusBar_->style()->polish(statusBar_);
}

}  // namespace mecanica360::gui
