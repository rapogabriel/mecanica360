/**
 * @file test_gui_persistence.cpp
 * @brief Persistência da GUI entre execuções e troca de repositório (issue #75).
 *
 * Os testes entram pela IoC (`runApplication` com `qtViewFactory`) e dirigem a GUI oficial por
 * seus widgets, na plataforma Qt offscreen. Não há `main` próprio (Catch2WithMain).
 *
 * Repositórios existentes: `RepositoryKind::Sqlite` (persistente) e `RepositoryKind::Memory`
 * (volátil). O repositório binário em arquivo citado no texto original da issue foi aposentado
 * (S10-E3-01, !38) e não é coberto aqui.
 *
 * O processo de teste cria uma única `QApplication`. Cada "execução da aplicação" é uma chamada
 * a `runApplication`, que cria e destrói vista, serviço e repositório; o reinício é, portanto,
 * simulado dentro do mesmo processo.
 */

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QString>
#include <QTableWidget>
#include <QTimer>
#include <QWidget>

#include <exception>
#include <filesystem>
#include <functional>

#include "GuiViewFactory.h"
#include "ServiceOrderApi.h"
#include "../../TemporaryDirectory.h"

using namespace mecanica360;

namespace {

QApplication& application() {
    static int argc = 1;
    static char appName[] = "m360-gui-persistence";
    static char* argv[] = {appName, nullptr};
    if (auto* existing = qobject_cast<QApplication*>(QCoreApplication::instance())) {
        return *existing;
    }
    static auto* instance = new QApplication(argc, argv);
    return *instance;
}

/// Roda a GUI oficial pela IoC. Quando o loop de eventos inicia, localiza a janela com a tela de
/// identificação, executa `drive` sobre ela e encerra o loop com o código 17.
void runGui(const ApplicationSettings& settings, const std::function<void(QWidget&)>& drive) {
    QApplication& app = application();
    bool driven = false;
    std::exception_ptr failure;
    QTimer::singleShot(0, &app, [&] {
        try {
            for (auto* widget : app.topLevelWidgets()) {
                if (widget->findChild<QPushButton*>("confirmButton") == nullptr) continue;
                drive(*widget);
                driven = true;
                break;
            }
        } catch (...) {
            failure = std::current_exception();
        }
        app.exit(17);
    });
    CHECK(runApplication(qtViewFactory(), settings) == 17);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    if (failure) std::rethrow_exception(failure);
    REQUIRE(driven);
}

/// Preenche a tela de identificação e confirma.
void identify(QWidget& window, int id, const QString& name, Role role) {
    auto* userId = window.findChild<QSpinBox*>("idEdit");
    auto* userName = window.findChild<QLineEdit*>("nameEdit");
    auto* roleCombo = window.findChild<QComboBox*>("roleCombo");
    auto* confirm = window.findChild<QPushButton*>("confirmButton");
    REQUIRE(userId != nullptr);
    REQUIRE(userName != nullptr);
    REQUIRE(roleCombo != nullptr);
    REQUIRE(confirm != nullptr);
    userId->setValue(id);
    userName->setText(name);
    const int index = roleCombo->findData(static_cast<int>(role));
    REQUIRE(index >= 0);
    roleCombo->setCurrentIndex(index);
    confirm->click();
}

/// Como Mecânico, preenche e envia o formulário de abertura de OS.
void openOrderAsMechanic(QWidget& window) {
    identify(window, 7, QStringLiteral("Mecânico"), Role::Mechanic);
    auto* client = window.findChild<QSpinBox*>("clientIdEdit");
    auto* plate = window.findChild<QLineEdit*>("plateEdit");
    auto* model = window.findChild<QLineEdit*>("modelEdit");
    auto* diagnosis = window.findChild<QPlainTextEdit*>("diagnosisEdit");
    auto* deadline = window.findChild<QSpinBox*>("deadlineEdit");
    auto* addPart = window.findChild<QPushButton*>("addPartButton");
    auto* parts = window.findChild<QTableWidget*>("partsTable");
    auto* submit = window.findChild<QPushButton*>("submitButton");
    REQUIRE(client != nullptr);
    REQUIRE(plate != nullptr);
    REQUIRE(model != nullptr);
    REQUIRE(diagnosis != nullptr);
    REQUIRE(deadline != nullptr);
    REQUIRE(addPart != nullptr);
    REQUIRE(parts != nullptr);
    REQUIRE(submit != nullptr);
    client->setValue(42);
    plate->setText(QStringLiteral("ABC1D23"));
    model->setText(QStringLiteral("Gol"));
    diagnosis->setPlainText(QStringLiteral("Freios"));
    deadline->setValue(3);
    addPart->click();
    REQUIRE(parts->rowCount() == 1);
    auto* description = parts->item(0, 0);
    auto* quantity = qobject_cast<QSpinBox*>(parts->cellWidget(0, 1));
    REQUIRE(description != nullptr);
    REQUIRE(quantity != nullptr);
    description->setText(QStringLiteral("Pastilha"));
    quantity->setValue(2);
    submit->click();
}

ApplicationSettings sqliteSettings(const fx::TemporaryDirectory& dir) {
    ApplicationSettings settings;
    settings.repository = RepositoryKind::Sqlite;
    settings.sqlitePath = (dir.path / "orders.db").string();
    settings.companyName = "Oficina de teste";
    settings.brand = "Marca de teste";
    return settings;
}

}  // namespace

TEST_CASE("OS criada pela GUI persiste e aparece para o Gerente na execução seguinte (SQLite)",
          "[gui][persistence]") {
    fx::TemporaryDirectory dir;
    const ApplicationSettings settings = sqliteSettings(dir);

    // Primeira execução: o Mecânico abre a OS pelo formulário e a aplicação termina.
    runGui(settings, [](QWidget& window) { openOrderAsMechanic(window); });
    REQUIRE(std::filesystem::is_regular_file(settings.sqlitePath));

    // Segunda execução (reinício): outro perfil enxerga a OS gravada pela execução anterior.
    int rows = -1;
    QString plate;
    runGui(settings, [&](QWidget& window) {
        identify(window, 1, QStringLiteral("Gerente"), Role::Manager);
        auto* table = window.findChild<QTableWidget*>("ordersTable");
        REQUIRE(table != nullptr);
        rows = table->rowCount();
        if (rows == 1 && table->item(0, 1) != nullptr) plate = table->item(0, 1)->text();
    });
    CHECK(rows == 1);
    CHECK(plate == QStringLiteral("ABC1D23"));

    // O repositório também confirma o estado gravado, sem passar pela GUI.
    auto repository = defaultRepositoryFactory().create(settings);
    const auto orders = repository->listAll();
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].state() == OrderStatus::PendingBudget);
    CHECK(orders[0].clientId() == 42);
    CHECK(orders[0].mechanicId() == 7);
}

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