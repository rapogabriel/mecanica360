/**
 * @file ApplicationSettingsValidation.h
 * @brief Separa a validação da identidade visual das regras do repositório padrão.
 */

#pragma once

namespace mecanica360 {

struct ApplicationSettings;

/// @brief Rejeita nome da empresa ou marca inválidos antes de invocar as fábricas.
void validatePresentationSettings(const ApplicationSettings& settings);

}  // namespace mecanica360
