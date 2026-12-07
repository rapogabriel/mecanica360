/// @file cliente_qt.cpp
/// @brief Cliente Qt externo ligado aos três módulos compartilhados.
#include <QApplication>
#include <QTimer>

#include "GuiViewFactory.h"
#include "ServiceOrderApi.h"

int main(int argc, char** argv) {
    QApplication application(argc, argv);
    const bool smoke = application.arguments().contains("--smoke");
    if (smoke) {
        QTimer::singleShot(0, &application, &QApplication::quit);
    }

    mecanica360::ApplicationSettings settings;
    settings.repository = mecanica360::RepositoryKind::Sqlite;
    settings.sqlitePath = "oficina-qt.db";
    return mecanica360::runApplication(mecanica360::qtViewFactory(), settings);
}
