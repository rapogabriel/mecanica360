/**
 * @file PlaceholderScreen.h
 * @brief Cabeçalho privado do módulo gui: tela provisória usada até a implementação das telas de negócio.
 */

#pragma once

#include <QString>

class QWidget;

namespace mecanica360::gui {

/// @brief Cria uma tela provisória com o título informado.
QWidget* makePlaceholderScreen(const QString& title, QWidget* parent);

}  // namespace mecanica360::gui
