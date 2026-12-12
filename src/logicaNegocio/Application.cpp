/**
 * @file Application.cpp
 * @brief Compõe os componentes por inversão de controle e conduz a execução da visão.
 */

#include "Application.h"
#include "ApplicationSettingsValidation.h"

#include <stdexcept>

#include "IServiceOrderService.h"
#include "IServiceOrderView.h"
#include "IViewFactory.h"
#include "ServiceOrder.h"
#include "ServiceOrderRepository.h"

namespace mecanica360 {

/// @brief Monta repositório, serviço e visão nessa ordem e os destrói na ordem inversa.
/// @param viewFactory Fornece a apresentação escolhida pelo cliente.
/// @param settings Configuração copiada antes da criação das dependências.
/// @param repositoryFactory Decide a persistência e valida suas opções específicas.
/// @param serviceFactory Constrói o serviço sobre o repositório ainda vivo.
/// @return Código devolvido pela visão.
/// @throws std::logic_error Se qualquer fábrica devolver ponteiro nulo.
int runApplication(const IViewFactory& viewFactory, const ApplicationSettings& settings,
                   const IRepositoryFactory& repositoryFactory, const IServiceFactory& serviceFactory) {
    const auto configuration = settings;
    validatePresentationSettings(configuration);
    auto repository = repositoryFactory.create(configuration);
    if (!repository) throw std::logic_error("A fábrica não retornou um repositório");
    auto service = serviceFactory.create(*repository);
    if (!service) throw std::logic_error("A fábrica não retornou um serviço");
    auto view = viewFactory.create(configuration);
    if (!view) throw std::logic_error("A fábrica não retornou uma apresentação");
    return view->run(*service, configuration);
}

}  // namespace mecanica360
