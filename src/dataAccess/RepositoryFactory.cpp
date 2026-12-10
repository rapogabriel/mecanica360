#include "IRepositoryFactory.h"

#include <stdexcept>

#include "AppConfig.h"
#include "FakeRepository.h"
#include "SqliteRepository.h"

namespace mecanica360 {
namespace {

class RepositoryFactory final : public IRepositoryFactory {
    std::unique_ptr<ServiceOrderRepository> create(const ApplicationSettings& settings) const override {
        validateSettings(settings);
        switch (settings.repository) {
            case RepositoryKind::Memory:
                return std::make_unique<FakeRepository>();
            case RepositoryKind::Sqlite:
                return std::make_unique<SqliteRepository>(settings.sqlitePath);
        }
        throw std::invalid_argument("Tipo de repositório desconhecido");
    }
};

}  // namespace

const IRepositoryFactory& defaultRepositoryFactory() {
    static const RepositoryFactory factory;
    return factory;
}

}  // namespace mecanica360
