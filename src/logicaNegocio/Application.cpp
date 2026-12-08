#include "Application.h"
#include "ApplicationSettingsValidation.h"

#include <stdexcept>

#include "IServiceOrderService.h"
#include "IServiceOrderView.h"
#include "IViewFactory.h"
#include "ServiceOrder.h"
#include "ServiceOrderRepository.h"

namespace mecanica360 {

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
