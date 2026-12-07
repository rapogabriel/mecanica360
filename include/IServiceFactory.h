#pragma once

#include <memory>

#include "ComponentExport.h"
#include "ServiceRules.h"

namespace mecanica360 {

class IServiceOrderService;
class ServiceOrderRepository;

/// @brief Cria serviços que usam a persistência injetada pelo cliente ou framework.
class IServiceFactory {
public:
    virtual ~IServiceFactory() = default;

    /// @return Um serviço de propriedade do chamador.
    /// @pre O repositório deve sobreviver ao serviço. Sua posse permanece com o chamador.
    virtual std::unique_ptr<IServiceOrderService> create(ServiceOrderRepository& repository) const = 0;

protected:
    IServiceFactory() = default;
};

/// @brief Fábrica do serviço com as regras padrão. A referência tem duração de processo.
M360_BUSINESS_API const IServiceFactory& defaultServiceFactory();

/// @brief Cria a fábrica do serviço padrão com regras fornecidas pelo cliente.
/// @details Os serviços compartilham a posse das regras com a fábrica.
M360_BUSINESS_API std::unique_ptr<IServiceFactory> makeServiceFactory(ServiceRules rules);

}  // namespace mecanica360
