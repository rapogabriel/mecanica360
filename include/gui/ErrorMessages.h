/**
 * @file ErrorMessages.h
 * @brief Conversão de `OrderError` em mensagem em português para exibição na GUI.
 */

#pragma once

#include <QString>

#include "Types.h"

namespace mecanica360::gui {

/**
 * @brief Devolve a mensagem em português correspondente a um erro de negócio.
 *
 * Ponto único de tradução: nenhuma tela monta mensagens de erro por conta própria.
 * Não contém lógica de negócio.
 *
 * @param error Erro retornado pelo serviço de ordens de serviço.
 * @return Mensagem não vazia. Valores fora do enum resultam em uma mensagem genérica.
 */
QString errorMessage(mecanica360::OrderError error);

}  // namespace mecanica360::gui
