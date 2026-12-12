/**
 * @file cliente_qt.cpp
 * @brief Cliente Qt externo ligado aos três módulos compartilhados.
 */
#include <QApplication>
#include <QTimer>

#include "GuiViewFactory.h"
#include "ServiceOrderApi.h"

namespace {

/// Política da oficina escolhida em compilação pelo cliente.
/// Reaproveita as regras padrão: o Mecânico abre a OS, o Almoxarife orça ou recusa
/// e o Gerente consulta tudo, inclusive as recusadas por falta de estoque.
struct WorkshopAccess {
    static bool allows(const mecanica360::User& user, mecanica360::Operation operation) {
        return mecanica360::DefaultServicePolicy{}.allows(user, operation);
    }

    static bool canView(const mecanica360::User& user, const mecanica360::ServiceOrder& order) {
        return mecanica360::DefaultServicePolicy{}.canView(user, order);
    }
};

}  // namespace

int main(int argc, char** argv) {
    QApplication application(argc, argv);
    const bool smoke = application.arguments().contains("--smoke");
    if (smoke) {
        QTimer::singleShot(0, &application, &QApplication::quit);
    }

    mecanica360::ApplicationSettings settings;
    settings.sqlitePath = "oficina-qt.db";
    settings.companyName = "Oficina Escola";
    settings.brand = "Oficina";
    using namespace mecanica360;
    const auto factory = makeServiceFactory<void, void, WorkshopAccess>();
    return runApplication(qtViewFactory(), settings, defaultRepositoryFactory(), *factory);
}
