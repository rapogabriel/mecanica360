/**
 * @file Console.h
 * @brief Declara o processamento dos comandos do cliente textual sobre a API de serviço.
 */

#pragma once

#include <span>

namespace mecanica360 {

class IServiceOrderService;

/// @brief Descreve opções e argumentos do cliente textual.
void printUsage();
/// @brief Executa uma operação pelo contrato injetado e devolve o código de saída.
int runConsole(IServiceOrderService& service, std::span<char* const> args);

}  // namespace mecanica360
