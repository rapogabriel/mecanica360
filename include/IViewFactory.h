/**
 * @file IViewFactory.h
 * @brief Abstrai a criação da apresentação a partir da configuração da aplicação.
 */

#pragma once

#include <memory>

namespace mecanica360 {

class IServiceOrderView;
struct ApplicationSettings;

/// @brief Cria a apresentação selecionada pelo cliente, incluindo implementações de GUI.
class IViewFactory {
public:
    virtual ~IViewFactory() = default;

    /// @return Uma apresentação de propriedade do chamador.
    /// @pre Qualquer dependência externa retida pela vista deve sobreviver à execução.
    virtual std::unique_ptr<IServiceOrderView> create(const ApplicationSettings& settings) const = 0;

protected:
    IViewFactory() = default;
};

}  // namespace mecanica360
