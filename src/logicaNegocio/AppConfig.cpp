#include "AppConfig.h"
#include "ApplicationSettingsValidation.h"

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

void validatePresentationSettings(const ApplicationSettings& settings) {
    if (!validText(settings.companyName) || !validText(settings.brand)) {
        throw std::invalid_argument("Nome da empresa ou marca inválidos");
    }
}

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
