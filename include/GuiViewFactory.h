/**
 * @file GuiViewFactory.h
 * @brief Exporta a fábrica Qt sem exigir que clientes conheçam as telas concretas.
 */

#pragma once

#include "ComponentExport.h"
#include "IViewFactory.h"

namespace mecanica360 {

/// @brief Fábrica da apresentação Qt oficial, exportada pelo componente gui.
/// @pre Uma QApplication deve existir e a execução deve ocorrer na sua thread antes do loop de eventos.
M360_GUI_API const IViewFactory& qtViewFactory();

}  // namespace mecanica360
