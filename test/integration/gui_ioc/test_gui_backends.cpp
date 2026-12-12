/**
 * @file test_gui_backends.cpp
 * @brief Verifica a troca entre memória e SQLite na mesma apresentação Qt.
 */

#include "../../GuiSession.h"

using namespace mecanica360;
using namespace gui_session;

TEST_CASE("A mesma GUI funciona com os repositórios Sqlite e Memory", "[gui][persistence]") {
    for (const RepositoryKind kind : {RepositoryKind::Sqlite, RepositoryKind::Memory}) {
        CAPTURE(static_cast<int>(kind));
        fx::TemporaryDirectory dir;
        ApplicationSettings settings = sqliteSettings(dir);
        settings.repository = kind;

        QString title;
        bool formReady = false;
        runGui(settings, [&](QWidget& window) {
            title = window.windowTitle();
            identify(window, 7, QStringLiteral("Mecânico"), Role::Mechanic);
            formReady = window.findChild<QPushButton*>("submitButton") != nullptr &&
                        window.findChild<QSpinBox*>("clientIdEdit") != nullptr;
        });

        CHECK(title.contains(QStringLiteral("Oficina de teste")));
        CHECK(title.contains(QStringLiteral("Marca de teste")));
        CHECK(formReady);
        if (kind == RepositoryKind::Memory) {
            CHECK_FALSE(std::filesystem::exists(settings.sqlitePath));
        } else {
            CHECK(std::filesystem::is_regular_file(settings.sqlitePath));
        }
    }
}
