/**
 * @file preview.cpp
 * @brief Pre-visualizacao da GUI com usuarios de DEMONSTRACAO (nao usa negocio nem dados reais).
 */

#include <QApplication>
#include <QString>
#include <QStringList>

#include "Types.h"
#include "ValueClasses.h"
#include "gui/ErrorPresenter.h"
#include "gui/MainWindow.h"

int main(int argc, char** argv) {
    QApplication app(argc, argv);

    QString role;
    QString shot;
    bool showError = false;
    const QStringList args = app.arguments();
    for (int i = 1; i < args.size(); ++i) {
        if (args[i] == QLatin1String("--role") && i + 1 < args.size()) {
            role = args[++i];
        } else if (args[i] == QLatin1String("--shot") && i + 1 < args.size()) {
            shot = args[++i];
        } else if (args[i] == QLatin1String("--error")) {
            showError = true;
        }
    }

    mecanica360::gui::MainWindow window(QStringLiteral("Mecânica360 · Oficina (pré-visualização)"));

    using mecanica360::Role;
    using mecanica360::User;
    if (role == QLatin1String("mechanic")) {
        window.setCurrentUser(User(7, "Carlos (demo)", Role::Mechanic));
    } else if (role == QLatin1String("stockroom")) {
        window.setCurrentUser(User(5, "Ana (demo)", Role::Stockroom));
    } else if (role == QLatin1String("customer")) {
        window.setCurrentUser(User(10, "Cliente (demo)", Role::Customer));
    } else if (role == QLatin1String("manager")) {
        window.setCurrentUser(User(1, "Gerente (demo)", Role::Manager));
    }
    if (showError) {
        window.errors().show(mecanica360::OrderError::InvalidData);
    }

    window.show();
    if (!shot.isEmpty()) {
        app.processEvents();
        return window.grab().save(shot) ? 0 : 1;
    }
    return app.exec();
}
