/**
 * @file cliente_qt.cpp
 * @brief Cliente Qt externo ligado aos três módulos compartilhados.
 */
#include <QApplication>
#include <QTimer>

#include "GuiViewFactory.h"
#include "ServiceOrderApi.h"

namespace {

/// Política de um cliente dedicado à consulta de auditoria.
struct ManagerAudit {
    static bool allows(const mecanica360::User& user, mecanica360::Operation operation) {
        using mecanica360::Operation;
        return user.role() == mecanica360::Role::Manager &&
               (operation == Operation::Find || operation == Operation::List ||
                operation == Operation::ListRejected);
    }

    static bool canView(const mecanica360::User& user, const mecanica360::ServiceOrder&) {
        return user.role() == mecanica360::Role::Manager;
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
    settings.brand = "Auditoria";
    using namespace mecanica360;
    const auto factory = makeServiceFactory<void, void, ManagerAudit>();
    return runApplication(qtViewFactory(), settings, defaultRepositoryFactory(), *factory);
}
