#pragma once

#include "ComponentExport.h"

#include <mutex>
#include <string>

namespace mecanica360 {

enum class RepositoryKind { File, Sqlite, Memory };

/// @brief Parâmetros de composição. O cliente pode fornecer uma cópia ao framework.
struct ApplicationSettings {
    RepositoryKind repository = RepositoryKind::File;
    std::string sqlitePath = "mecanica360.db";
    std::string dataPath = "service_orders.dat";
    std::string indexPath = "index_id.idx";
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
