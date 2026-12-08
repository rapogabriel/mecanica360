/**
 * @file OpeningData.h
 * @brief Define a estrutura de dados utilizada na abertura de uma ordem de serviço.
 */

#pragma once

#include <utility>
#include <vector>

#include "ValueClasses.h"

namespace mecanica360 {

/**
 * @brief Dados iniciais fornecidos pelo mecânico para abrir uma ordem de serviço.
 * @details Pode ser preenchido por um formulário ou construído com os seis campos.
 * A validação dos dados de entrada cabe ao serviço.
 */
struct OpeningData {
    OpeningData() = default;
    OpeningData(const OpeningData&) = default;
    OpeningData& operator=(const OpeningData&) = default;
    OpeningData(OpeningData&&) noexcept = default;
    OpeningData& operator=(OpeningData&&) noexcept = default;
    ~OpeningData() = default;

    OpeningData(int clientId, Vehicle vehicle, std::string diagnosis,
                std::vector<NecessaryPart> parts, double labor, int deadline)
        : clientId(clientId), vehicle(std::move(vehicle)), diagnosis(std::move(diagnosis)),
          parts(std::move(parts)), labor(labor), deadline(deadline) {}

    int clientId = 0;                  ///< Identificador único do cliente proprietário do veículo.
    Vehicle vehicle;                   ///< Dados do veículo atendido.
    std::string diagnosis;             ///< Descrição do diagnóstico inicial realizado pelo mecânico.
    std::vector<NecessaryPart> parts;  ///< Lista de peças necessárias para o reparo.
    double labor = 0.0;                ///< Valor estimado de mão de obra.
    int deadline = 0;                  ///< Prazo estimado para conclusão do serviço (em dias).
};

}  // namespace mecanica360
