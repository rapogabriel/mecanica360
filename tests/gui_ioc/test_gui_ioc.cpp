#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QComboBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTest>
#include <QTimer>

#include "GuiViewFactory.h"
#include "ServiceOrderApi.h"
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
            auto* userId = widget->findChild<QSpinBox*>("idEdit");
            auto* name = widget->findChild<QLineEdit*>("nameEdit");
            auto* role = widget->findChild<QComboBox*>("roleCombo");
            auto* confirm = widget->findChild<QPushButton*>("confirmButton");
            if (!userId || !name || !role || !confirm) continue;
            title = widget->windowTitle();
            userId->setValue(7);
            name->setText("Mecânico");
            role->setCurrentIndex(role->findData(static_cast<int>(Role::Mechanic)));
            confirm->click();

            auto* client = widget->findChild<QSpinBox*>("clientIdEdit");
            auto* plate = widget->findChild<QLineEdit*>("plateEdit");
            auto* diagnosis = widget->findChild<QPlainTextEdit*>("diagnosisEdit");
            auto* deadline = widget->findChild<QSpinBox*>("deadlineEdit");
            auto* addPart = widget->findChild<QPushButton*>("addPartButton");
            auto* parts = widget->findChild<QTableWidget*>("partsTable");
            auto* submit = widget->findChild<QPushButton*>("submitButton");
            if (!client || !plate || !diagnosis || !deadline || !addPart || !parts || !submit) break;
            client->setValue(42);
            plate->setText("ABC1D23");
            diagnosis->setPlainText("Freios");
            deadline->setValue(3);
            addPart->click();
            auto* description = parts->item(0, 0);
            auto* quantity = qobject_cast<QSpinBox*>(parts->cellWidget(0, 1));
            if (!description || !quantity) break;
            description->setText("Pastilha");
            quantity->setValue(2);
            QTest::mouseClick(submit, Qt::LeftButton);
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
    REQUIRE(orders[0].parts().size() == 1);
    CHECK(orders[0].parts().front().description() == "Pastilha");
    CHECK(orders[0].parts().front().quantity() == 2);
}

TEST_CASE("Fabrica Qt rejeita execucao fora de uma QApplication", "[gui][ioc]") {
    ApplicationSettings settings;
    settings.repository = RepositoryKind::Memory;
    CHECK_THROWS_AS(runApplication(qtViewFactory(), settings), std::logic_error);
}
