#include "AppConfig.h"

#include <filesystem>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace mecanica360 {
namespace {

bool validText(std::string_view value) {
    return value.find_first_not_of(" \t\r\n") != std::string_view::npos &&
           value.find('\0') == std::string_view::npos;
}

}  // namespace

void validateSettings(const ApplicationSettings& settings) {
    if (!validText(settings.companyName) || !validText(settings.brand)) {
        throw std::invalid_argument("Nome da empresa ou marca inválidos");
    }
    switch (settings.repository) {
        case RepositoryKind::Memory:
            return;
        case RepositoryKind::Sqlite:
            if (!validText(settings.sqlitePath)) throw std::invalid_argument("Caminho SQLite inválido");
            return;
        case RepositoryKind::File:
            if (!validText(settings.dataPath) || !validText(settings.indexPath) ||
                std::filesystem::path(settings.dataPath).lexically_normal() ==
                    std::filesystem::path(settings.indexPath).lexically_normal()) {
                throw std::invalid_argument("Caminhos de dados e índice devem ser válidos e distintos");
            }
            return;
    }
    throw std::invalid_argument("Tipo de repositório desconhecido");
}

AppConfig& AppConfig::instance() {
    static AppConfig config;
    return config;
}

ApplicationSettings AppConfig::snapshot() const {
    const std::lock_guard lock(mutex_);
    return settings_;
}

void AppConfig::configure(ApplicationSettings settings) {
    validateSettings(settings);
    const std::lock_guard lock(mutex_);
    settings_ = std::move(settings);
}

}  // namespace mecanica360
