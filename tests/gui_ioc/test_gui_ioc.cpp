#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>

#include "GuiViewFactory.h"
#include "ServiceOrderApi.h"
#include "gui/MainWindow.h"
#include "gui/OpenOrderScreen.h"
#include "../TemporaryDirectory.h"

using namespace mecanica360;

TEST_CASE("IoC abre a GUI oficial e persiste a ordem criada pelo formulario", "[gui][ioc]") {
    static int argc = 1;
    static char name[] = "m360-gui-ioc";
    static char* argv[] = {name, nullptr};
    static QApplication app(argc, argv);
    fx::TemporaryDirectory dir;
    ApplicationSettings settings;
    SECTION("SQLite") { settings.repository = RepositoryKind::Sqlite; }
    SECTION("Arquivo binário") { settings.repository = RepositoryKind::File; }
    settings.sqlitePath = (dir.path / "orders.db").string();
    settings.dataPath = (dir.path / "orders.dat").string();
    settings.indexPath = (dir.path / "orders.idx").string();
    settings.companyName = "Oficina de teste";
    settings.brand = "Marca de teste";

    QString title;
    bool submitted = false;
    QTimer::singleShot(0, &app, [&] {
        for (auto* widget : app.topLevelWidgets()) {
            auto* window = dynamic_cast<gui::MainWindow*>(widget);
            if (!window) continue;
            title = window->windowTitle();
            window->setCurrentUser(User(7, "Mecânico", Role::Mechanic));
            auto* form = window->findChild<gui::OpenOrderScreen*>();
            if (!form) break;
            auto* client = form->findChild<QSpinBox*>("clientIdEdit");
            auto* plate = form->findChild<QLineEdit*>("plateEdit");
            auto* diagnosis = form->findChild<QPlainTextEdit*>("diagnosisEdit");
            auto* deadline = form->findChild<QSpinBox*>("deadlineEdit");
            auto* submit = form->findChild<QPushButton*>("submitButton");
            if (!client || !plate || !diagnosis || !deadline || !submit) break;
            client->setValue(42);
            plate->setText("ABC1D23");
            diagnosis->setPlainText("Freios");
            deadline->setValue(3);
            form->addPartRow("Pastilha", 2);
            submit->click();
            submitted = true;
            break;
        }
        app.exit(17);
    });

    CHECK(runApplication(qtViewFactory(), settings) == 17);
    CHECK(title.contains("Oficina de teste"));
    CHECK(title.contains("Marca de teste"));
    REQUIRE(submitted);
    auto repository = defaultRepositoryFactory().create(settings);
    const auto orders = repository->listAll();
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].clientId() == 42);
    CHECK(orders[0].mechanicId() == 7);
    CHECK(orders[0].state() == OrderStatus::PendingBudget);
}

TEST_CASE("Fabrica Qt rejeita execucao fora de uma QApplication", "[gui][ioc]") {
    ApplicationSettings settings;
    settings.repository = RepositoryKind::Memory;
    CHECK_THROWS_AS(runApplication(qtViewFactory(), settings), std::logic_error);
}
