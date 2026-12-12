/**
 * @file Application.h
 * @brief Declara o ponto de composição das fábricas de persistência, serviço e apresentação.
 */

#pragma once

#include "AppConfig.h"
#include "IRepositoryFactory.h"
#include "IServiceFactory.h"

namespace mecanica360 {

class IViewFactory;

/// @brief Ponto de entrada do framework Mecânica360.
/// @pre As fábricas fornecidas pelo cliente devem permanecer válidas até o retorno.
/// @post Vista, serviço e repositório são destruídos nessa ordem, inclusive em exceções.
/// @return Código de saída da apresentação.
/// @throws std::invalid_argument Se a configuração for inválida.
/// @throws std::logic_error Se uma fábrica não entregar um componente.
/// @details Falhas das fábricas ou da execução são propagadas ao cliente.
/// Cada fábrica valida os parâmetros que utiliza. O framework valida o nome e a marca.
M360_BUSINESS_API int runApplication(const IViewFactory& viewFactory,
                                    const ApplicationSettings& settings = {},
                                    const IRepositoryFactory& repositoryFactory = defaultRepositoryFactory(),
                                    const IServiceFactory& serviceFactory = defaultServiceFactory());

}  // namespace mecanica360
