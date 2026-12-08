/**
 * @file PlaceholderScreen.cpp
 * @brief Implementação da tela provisória.
 */

#include "PlaceholderScreen.h"

#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>

namespace mecanica360::gui {

QWidget* makePlaceholderScreen(const QString& title, QWidget* parent) {
    auto* page = new QWidget(parent);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(32, 32, 32, 32);
    layout->setSpacing(8);

    auto* heading = new QLabel(title, page);
    heading->setObjectName(QStringLiteral("title"));
    auto* note = new QLabel(QStringLiteral("Tela provisória. Será implementada nas próximas etapas."), page);
    note->setObjectName(QStringLiteral("subtitle"));

    layout->addWidget(heading);
    layout->addWidget(note);
    layout->addStretch(1);
    return page;
}

}  // namespace mecanica360::gui
