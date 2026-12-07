/// @file cliente.cpp
/// @brief Cliente externo com backends selecionáveis e um validador de orçamento próprio.
#include "ServiceOrderApi.h"

#include <cmath>
#include <exception>
#include <iostream>
#include <string_view>

using namespace mecanica360;

namespace {

class BudgetLimit final : public IBudgetValidator {
    std::expected<void, OrderError> validate(const Budget& budget) const override {
        if (!std::isfinite(budget.partsValue()) || budget.partsValue() < 0 ||
            !std::isfinite(budget.laborValue()) || budget.laborValue() < 0 ||
            budget.total() > 500 || budget.deadline() <= 0) {
            return std::unexpected(OrderError::InvalidData);
        }
        return {};
    }
};

class DemoView final : public IServiceOrderView {
    int run(IServiceOrderService& service, const ApplicationSettings& settings) override {
        const User mechanic{7, "Carlos", Role::Mechanic};
        const User stockroom{5, "Ana", Role::Stockroom};
        const OpeningData input{
            42, Vehicle{"ABC1D23", "Gol", 2015}, "Freios",
            {NecessaryPart{"Pastilha", 2}}, 100.0, 3,
        };
        const auto opened = service.openSO(mechanic, input);
        if (!opened) return 1;

        const auto rejected = service.sendBudget(stockroom, *opened, Budget{450.0, 100.0, 3});
        if (rejected || rejected.error() != OrderError::InvalidData) return 1;
        if (!service.sendBudget(stockroom, *opened, Budget{90.0, 100.0, 3})) return 1;

        const auto order = service.checkSOById(mechanic, *opened);
        if (!order || order->state() != OrderStatus::PendingAcceptance) return 1;
        std::cout << settings.companyName << " | OS " << order->id() << " orçada\n";
        return 0;
    }
};

class DemoViewFactory final : public IViewFactory {
    std::unique_ptr<IServiceOrderView> create(const ApplicationSettings&) const override {
        return std::make_unique<DemoView>();
    }
};

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Uso: m360_cliente memory|file|sqlite\n";
        return 2;
    }

    ApplicationSettings settings;
    const std::string_view mode = argv[1];
    if (mode == "memory") {
        settings.repository = RepositoryKind::Memory;
    } else if (mode == "file") {
        settings.repository = RepositoryKind::File;
        settings.dataPath = "exemplo.dat";
        settings.indexPath = "exemplo.idx";
    } else if (mode == "sqlite") {
        settings.repository = RepositoryKind::Sqlite;
        settings.sqlitePath = "exemplo.db";
    } else {
        std::cerr << "Backend desconhecido\n";
        return 2;
    }

    try {
        const auto factory = makeServiceFactory({.budgetValidator = std::make_shared<BudgetLimit>()});
        return runApplication(DemoViewFactory{}, settings, defaultRepositoryFactory(), *factory);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
