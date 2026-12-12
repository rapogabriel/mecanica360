/**
 * @file ErrorMessages.cpp
 * @brief Implementação do mapeamento `OrderError` -> mensagem.
 */

#include "gui/ErrorMessages.h"

namespace mecanica360::gui {

/// @brief Mapeia os erros do serviço para mensagens em português.
QString errorMessage(OrderError error) {
    switch (error) {
        case OrderError::AcessDenied:
            return QStringLiteral("Você não tem permissão para executar esta operação.");
        case OrderError::InvalidData:
            return QStringLiteral("Os dados informados são inválidos ou estão incompletos.");
        case OrderError::ServiceOrderNotFound:
            return QStringLiteral("Nenhuma ordem de serviço encontrada com esse número.");
        case OrderError::InvalidTransition:
            return QStringLiteral("Esta ordem não pode mudar para o estado solicitado.");
    }
    return QStringLiteral("Ocorreu um erro inesperado.");
}

}  // namespace mecanica360::gui
