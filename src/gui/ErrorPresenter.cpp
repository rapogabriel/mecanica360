/**
 * @file ErrorPresenter.cpp
 * @brief Implementação de gui::ErrorPresenter.
 */

#include "gui/ErrorPresenter.h"

#include <QStatusBar>
#include <QStyle>

#include "gui/ErrorMessages.h"

namespace mecanica360::gui {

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

void ErrorPresenter::show(OrderError error) {
    const QString message = errorMessage(error);
    if (statusBar_ != nullptr) {
        setErrorStyle(true);
        statusBar_->showMessage(message, 8000);
    }
    emit errorShown(message);
}

void ErrorPresenter::showInfo(const QString& message) {
    if (statusBar_ != nullptr) {
        setErrorStyle(false);
        statusBar_->showMessage(message, 6000);
    }
}

void ErrorPresenter::setErrorStyle(bool on) {
    statusBar_->setProperty("error", on);
    statusBar_->style()->unpolish(statusBar_);
    statusBar_->style()->polish(statusBar_);
}

}  // namespace mecanica360::gui
