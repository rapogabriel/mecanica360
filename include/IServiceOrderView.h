/**
 * @file IServiceOrderView.h
 * @brief Define a entrada da apresentação que recebe o serviço e a configuração.
 */

#pragma once

namespace mecanica360 {

class IServiceOrderService;
struct ApplicationSettings;

/// @brief Fronteira da apresentação com o ponto de composição.
class IServiceOrderView {
public:
    virtual ~IServiceOrderView() = default;

    /// @brief Executa a apresentação até o encerramento e retorna seu código de saída.
    /// @pre Serviço e configuração permanecem válidos por toda a chamada.
    /// @post A implementação deixa de usar as duas referências ao retornar.
    virtual int run(IServiceOrderService& service, const ApplicationSettings& settings) = 0;

protected:
    IServiceOrderView() = default;
};

}  // namespace mecanica360
