/**
 * @file AppConfig.cpp
 * @brief Valida configurações e sincroniza a leitura e a substituição do estado compartilhado.
 */

#include "AppConfig.h"
#include "ApplicationSettingsValidation.h"

#include <stdexcept>
#include <string_view>
#include <utility>

namespace mecanica360 {
namespace {

/// @brief Descarta texto vazio, só com espaços de formatação ou com byte nulo embutido.
bool validText(std::string_view value) {
    return value.find_first_not_of(" \t\r\n") != std::string_view::npos &&
           value.find('\0') == std::string_view::npos;
}

}  // namespace

/// @brief Valida empresa e marca sem impor o backend da fábrica padrão.
void validatePresentationSettings(const ApplicationSettings& settings) {
    if (!validText(settings.companyName) || !validText(settings.brand)) {
        throw std::invalid_argument("Nome da empresa ou marca inválidos");
    }
}

/// @brief Exige caminho utilizável para SQLite e reconhece memória sem exigir arquivo.
/// @throws std::invalid_argument Se a identidade, o backend ou seu caminho forem inválidos.
void validateSettings(const ApplicationSettings& settings) {
    validatePresentationSettings(settings);
    switch (settings.repository) {
        case RepositoryKind::Memory:
            return;
        case RepositoryKind::Sqlite:
            if (!validText(settings.sqlitePath)) throw std::invalid_argument("Caminho SQLite inválido");
            return;
    }
    throw std::invalid_argument("Tipo de repositório desconhecido");
}

/// @brief Inicializa o Singleton local no primeiro acesso.
AppConfig& AppConfig::instance() {
    static AppConfig config;
    return config;
}

/// @brief Copia toda a configuração sob o mutex para evitar leituras de versões misturadas.
ApplicationSettings AppConfig::snapshot() const {
    const std::lock_guard lock(mutex_);
    return settings_;
}

/// @brief Valida antes de bloquear e substitui a configuração sob exclusão mútua.
/// @post Se a validação falhar, a versão publicada continua disponível.
void AppConfig::configure(ApplicationSettings settings) {
    validateSettings(settings);
    const std::lock_guard lock(mutex_);
    settings_ = std::move(settings);
}

}  // namespace mecanica360
