/**
 * @file test_gui_persistence.cpp
 * @brief Persistência da GUI entre execuções (issue #75).
 *
 * Os testes entram pela IoC (`runApplication` com `qtViewFactory`) e dirigem a GUI oficial por
 * seus widgets, na plataforma Qt offscreen. Não há `main` próprio (Catch2WithMain).
 *
 * Contexto histórico dos repositórios: `RepositoryKind::Sqlite` (persistente) e `RepositoryKind::Memory`
 * (volátil). O repositório binário em arquivo citado no texto original da issue foi aposentado
 * (S10-E3-01, !38) e não é coberto aqui.
 *
 * Os estágios restart-write e restart-read executam jornadas separadas pelo CTest,
 * em processos diferentes e sobre o mesmo banco temporário.
 */

#include "../GuiSession.h"

using namespace mecanica360;
using namespace gui_session;

TEST_CASE("OS criada pela GUI persiste e aparece para o Gerente na execução seguinte (SQLite)",
          "[gui][persistence]") {
    GIVEN("um banco exclusivo para a oficina") {
        fx::TemporaryDirectory dir;
        const ApplicationSettings settings = sqliteSettings(dir);

        WHEN("o mecânico cadastra a ordem e encerra a sessão") {
            // Primeira execução: o Mecânico abre a OS pelo formulário e a aplicação termina.
            runGui(settings, [&](QWidget& window) { openOrderAsMechanic(window); });
            REQUIRE(std::filesystem::is_regular_file(settings.sqlitePath));

            THEN("o gerente recupera uma única ordem pendente com os dados originais") {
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
                CHECK(message->currentMessage() ==
                      QStringLiteral("Os dados informados são inválidos ou estão incompletos."));
                auto repository = defaultRepositoryFactory().create(settings);
                const auto pending = repository->listAll();
                REQUIRE(pending.size() == 1);
                CHECK(pending.front().state() == OrderStatus::PendingBudget);
                CHECK_FALSE(pending.front().budget());
                CHECK(pending.front().history().empty());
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
                CHECK(saved.front().budget()->deadline() == 3);
                REQUIRE(saved.front().history().size() == 1);
                CHECK(saved.front().history().front().responsibleId() == 5);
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
