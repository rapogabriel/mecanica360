/**
 * @file AppConfig.h
 * @brief Reúne a identidade visual e as opções de persistência em uma configuração compartilhada.
 */

#pragma once

#include "ComponentExport.h"

#include <mutex>
#include <string>

namespace mecanica360 {

/// @brief Backends disponíveis. O valor 0 pertencia ao backend binário aposentado.
enum class RepositoryKind { Sqlite = 1, Memory = 2 };

/// @brief Parâmetros de composição. O cliente pode fornecer uma cópia ao framework.
struct ApplicationSettings {
    RepositoryKind repository = RepositoryKind::Sqlite;
    std::string sqlitePath = "mecanica360.db";
    std::string companyName = "Oficina";
    std::string brand = "Mecânica360";
};

/// @throws std::invalid_argument Se os parâmetros estiverem incompletos ou o tipo for inválido.
M360_BUSINESS_API void validateSettings(const ApplicationSettings& settings);

/// @brief Configuração de partida do executável convencional, com snapshots independentes.
class M360_BUSINESS_API AppConfig final {
public:
    static AppConfig& instance();
    AppConfig(const AppConfig&) = delete;
    AppConfig& operator=(const AppConfig&) = delete;

    ApplicationSettings snapshot() const;

    /// @brief Valida e substitui a configuração atomicamente. Em caso de erro, preserva a anterior.
    void configure(ApplicationSettings settings);

private:
    AppConfig() = default;
    ~AppConfig() = default;
    mutable std::mutex mutex_;
    ApplicationSettings settings_;
};

}  // namespace mecanica360
