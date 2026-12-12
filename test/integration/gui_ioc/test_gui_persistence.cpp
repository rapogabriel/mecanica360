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
 * Os estágios restart-write e restart-read executam jornadas separadas pelo CTest,
 * em processos diferentes e sobre o mesmo banco temporário.
 */

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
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
#include "../../GuiTestApp.h"
#include "../../GuiInteraction.h"

using namespace mecanica360;

namespace {

/// Roda a GUI oficial pela IoC. Quando o loop de eventos inicia, localiza a janela com a tela de
/// identificação, executa `drive` sobre ela e encerra o loop com o código 17.
void runGui(const ApplicationSettings& settings, const std::function<void(QWidget&)>& drive) {
    QApplication& app = ensureApp();
    bool driven = false;
    std::exception_ptr failure;
    QTimer::singleShot(0, &app, [&] {
        try {
            for (auto* widget : app.topLevelWidgets()) {
                if (widget->findChild<QPushButton*>("confirmButton") == nullptr) continue;
                showExposed(*widget);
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
    typeInteger(&window, "idEdit", id);
    typeInto(&window, "nameEdit", name);
    const int index = roleCombo->findData(static_cast<int>(role));
    REQUIRE(index >= 0);
    roleCombo->setCurrentIndex(index);
    QTest::mouseClick(confirm, Qt::LeftButton);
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
    typeInteger(&window, "clientIdEdit", 42);
    typeInto(&window, "plateEdit", QStringLiteral("ABC1D23"));
    typeInto(&window, "modelEdit", QStringLiteral("Gol"));
    typeIntoPlain(&window, "diagnosisEdit", QStringLiteral("Freios"));
    typeInteger(&window, "deadlineEdit", 3);
    QTest::mouseClick(addPart, Qt::LeftButton);
    REQUIRE(parts->rowCount() == 1);
    auto* description = parts->item(0, 0);
    auto* quantity = qobject_cast<QSpinBox*>(parts->cellWidget(0, 1));
    REQUIRE(description != nullptr);
    REQUIRE(quantity != nullptr);
    description->setText(QStringLiteral("Pastilha"));
    quantity->setValue(2);
    QTest::mouseClick(submit, Qt::LeftButton);
}

/// Identifica o Gerente e verifica a linha da OS criada pelo Mecânico.
void checkOrderAsManager(QWidget& window) {
    identify(window, 1, QStringLiteral("Gerente"), Role::Manager);
    const auto* table = require<QTableWidget>(&window, "ordersTable");
    REQUIRE(table->rowCount() == 1);
    CHECK(cellText(table, 0, 1) == QStringLiteral("ABC1D23"));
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
    runGui(settings, [&](QWidget& window) { openOrderAsMechanic(window); });
    REQUIRE(std::filesystem::is_regular_file(settings.sqlitePath));

    // Segunda execução (reinício): outro perfil enxerga a OS gravada pela execução anterior.
    runGui(settings, checkOrderAsManager);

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
SCENARIO("Mecânico grava uma ordem antes de encerrar a aplicação", "[.][restart-write]") {
    GIVEN("o caminho do banco fornecido pelo teste de reinício") {
        const auto path = qgetenv("M360_GUI_RESTART_DB").toStdString();
        REQUIRE_FALSE(path.empty());
        REQUIRE_FALSE(std::filesystem::exists(path));
        ApplicationSettings settings;
        settings.sqlitePath = path;
        settings.companyName = "Oficina Mecânica";
        settings.brand = "Marca de Abertura";

        WHEN("o mecânico abre uma OS pelo formulário e a vista é encerrada") {
            runGui(settings, [&](QWidget& window) {
                CHECK(window.windowTitle().contains(QStringLiteral("Oficina Mecânica")));
                CHECK(window.windowTitle().contains(QStringLiteral("Marca de Abertura")));
                openOrderAsMechanic(window);
            });

            THEN("o arquivo do banco existe no disco") {
                CHECK(std::filesystem::is_regular_file(path));
            }
        }
    }
}

SCENARIO("Gerente lê a ordem após iniciar outro processo", "[.][restart-read]") {
    GIVEN("o banco criado pelo processo anterior") {
        const auto path = qgetenv("M360_GUI_RESTART_DB").toStdString();
        REQUIRE(std::filesystem::is_regular_file(path));
        ApplicationSettings settings;
        settings.sqlitePath = path;
        settings.companyName = "Oficina de Consultas";
        settings.brand = "Marca de Consulta";

        WHEN("a GUI é aberta com a mesma persistência e outra identidade visual") {
            THEN("o gerente vê a ordem gravada e a marca do novo cliente") {
                runGui(settings, [&](QWidget& window) {
                    CHECK(window.windowTitle().contains(QStringLiteral("Oficina de Consultas")));
                    CHECK(window.windowTitle().contains(QStringLiteral("Marca de Consulta")));
                    checkOrderAsManager(window);
                });
            }
        }
    }
}

/** @brief A GUI pública valida o orçamento e apresenta o estado atualizado por perfil. */
SCENARIO("GUI SQLite registra orçamento e exibe apenas ordens visíveis", "[gui][persistence][cu02][cu04]") {
    GIVEN("uma ordem gravada pelo Mecânico para o Cliente 42") {
        fx::TemporaryDirectory dir;
        const auto settings = sqliteSettings(dir);
        runGui(settings, openOrderAsMechanic);
        WHEN("o Almoxarife tenta enviar prazo zero e em seguida envia dados válidos") {
            runGui(settings, [&](QWidget& window) {
                identify(window, 5, QStringLiteral("Almoxarife"), Role::Stockroom);
                auto* orders = require<QTableWidget>(&window, "ordersTable");
                REQUIRE(orders->rowCount() == 1);
                clickRow(orders, 0);
                clickButton(&window, "budgetButton");
                typeDecimal(&window, "partsValueEdit", 30);
                typeInteger(&window, "deadlineEdit", 0);
                clickButton(&window, "sendButton");
                auto* message = window.findChild<QStatusBar*>();
                REQUIRE(message);
                CHECK_FALSE(message->currentMessage().isEmpty());
                auto repository = defaultRepositoryFactory().create(settings);
                const auto pending = repository->listAll();
                REQUIRE(pending.size() == 1);
                CHECK(pending.front().state() == OrderStatus::PendingBudget);
                CHECK_FALSE(pending.front().budget());
                typeInteger(&window, "deadlineEdit", 3);
                clickButton(&window, "sendButton");
                CHECK(orders->rowCount() == 0);
            });
            THEN("somente o cliente vinculado vê a ordem, e o gerente vê o histórico") {
                runGui(settings, [&](QWidget& window) {
                    identify(window, 99, QStringLiteral("Outro cliente"), Role::Customer);
                    CHECK(require<QTableWidget>(&window, "ordersTable")->rowCount() == 0);
                });
                runGui(settings, [&](QWidget& window) {
                    identify(window, 42, QStringLiteral("Cliente"), Role::Customer);
                    auto* orders = require<QTableWidget>(&window, "ordersTable");
                    REQUIRE(orders->rowCount() == 1);
                    CHECK(cellText(orders, 0, 1) == QStringLiteral("ABC1D23"));
                });
                runGui(settings, [&](QWidget& window) {
                    checkOrderAsManager(window);
                    clickRow(require<QTableWidget>(&window, "ordersTable"), 0);
                    clickButton(&window, "detailButton");
                    CHECK(require<QTableWidget>(&window, "historyTable")->rowCount() == 1);
                });
                auto repository = defaultRepositoryFactory().create(settings);
                const auto saved = repository->listAll();
                REQUIRE(saved.size() == 1);
                CHECK(saved.front().state() == OrderStatus::PendingAcceptance);
                REQUIRE(saved.front().budget());
                CHECK(saved.front().budget()->partsValue() == 30);
            }
        }
    }
}

/** @brief CU-03, cancelamento sem escrita e recusa pela GUI pública. */
SCENARIO("GUI SQLite recusa OS somente após confirmação", "[gui][persistence][cu03]") {
    GIVEN("uma OS pendente visível na fila do Almoxarife") {
        fx::TemporaryDirectory directory;
        const auto settings = sqliteSettings(directory);
        runGui(settings, openOrderAsMechanic);

        WHEN("o Almoxarife cancela a recusa e depois confirma uma nova tentativa") {
            runGui(settings, [&](QWidget& window) {
                identify(window, 5, QStringLiteral("Almoxarife"), Role::Stockroom);
                auto* orders = require<QTableWidget>(&window, "ordersTable");
                REQUIRE(orders->rowCount() == 1);
                const auto choose = [&](QMessageBox::StandardButton answer) {
                    bool clicked = false;
                    clickRow(orders, 0);
                    QTimer answerTimer;
                    answerTimer.setSingleShot(true);
                    QObject::connect(&answerTimer, &QTimer::timeout, &window, [&] {
                        auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
                        if (dialog && dialog->button(answer)) {
                            clicked = true;
                            QTest::mouseClick(dialog->button(answer), Qt::LeftButton);
                        }
                    });
                    answerTimer.start(0);
                    clickButton(&window, "rejectButton");
                    REQUIRE(clicked);
                };

                choose(QMessageBox::No);
                CHECK(orders->rowCount() == 1);
                auto repository = defaultRepositoryFactory().create(settings);
                const auto pending = repository->listAll();
                REQUIRE(pending.size() == 1);
                CHECK(pending.front().state() == OrderStatus::PendingBudget);
                CHECK(pending.front().history().empty());

                choose(QMessageBox::Yes);
                CHECK(orders->rowCount() == 0);
            });

            THEN("uma nova abertura encontra a recusa e um único evento do Almoxarife") {
                auto repository = defaultRepositoryFactory().create(settings);
                const auto rejected = repository->listByState(OrderStatus::RejectedLackOfStock);
                REQUIRE(rejected.size() == 1);
                CHECK_FALSE(rejected.front().budget());
                const auto& history = rejected.front().history();
                REQUIRE(history.size() == 1);
                CHECK(history.front().responsibleId() == 5);
            }
        }
    }
}
