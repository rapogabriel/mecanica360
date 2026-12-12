/**
 * @file test_acceptance_query_manager.cpp
 * @brief Testes de aceitação da GUI (issue #77): consulta de OS, histórico, Gerente, erros e
 *        acesso não autorizado.
 *
 * Cada cenário (Catch2 `SCENARIO`/`GIVEN`/`WHEN`/`THEN`) usa a GUI real sobre o
 * `ServiceOrderService` real e o SQLite temporário, ligados por `ServiceOrderGatewayAdapter`.
 * A interação é simulada com QTest pelos helpers de GuiInteraction.h, na
 * plataforma Qt offscreen. Não há `main` próprio.
 *
 * Operações cobertas: `checkSO`, `checkSOById` e `listRejectedDueLackOfStock`, além das
 * mensagens de erro (`OrderError`) e das negativas de permissão apresentadas pela GUI.
 */

#include <catch2/catch_test_macros.hpp>

#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QStatusBar>
#include <QString>
#include <QTableWidget>

#include "../../AcceptanceSupport.h"
#include "../../GuiInteraction.h"
#include "../../GuiTestApp.h"
#include "Types.h"
#include "ValueClasses.h"
#include "gui/ErrorPresenter.h"
#include "gui/MainWindow.h"
#include "gui/OpenOrderScreen.h"
#include "gui/OrderDetailScreen.h"
#include "gui/OrderListScreen.h"
#include "gui/PendingOrdersScreen.h"
#include "gui/RejectedOrdersScreen.h"
#include "gui/SendBudgetScreen.h"

using namespace mecanica360;
using mecanica360::gui::ErrorPresenter;
using mecanica360::gui::MainWindow;
using mecanica360::gui::OpenOrderScreen;
using mecanica360::gui::OrderDetailScreen;
using mecanica360::gui::OrderListScreen;
using mecanica360::gui::PendingOrdersScreen;
using mecanica360::gui::RejectedOrdersScreen;
using mecanica360::gui::Screen;
using mecanica360::gui::SendBudgetScreen;

namespace {

QString deniedMessage() {
    return QStringLiteral("Você não tem permissão para executar esta operação.");
}

QString notFoundMessage() {
    return QStringLiteral("Nenhuma ordem de serviço encontrada com esse número.");
}

QString invalidTransitionMessage() {
    return QStringLiteral("Esta ordem não pode mudar para o estado solicitado.");
}

/// Guarda a última mensagem de erro e quantas vezes o `ErrorPresenter` a emitiu.
struct ErrorSpy {
    explicit ErrorSpy(ErrorPresenter& presenter) {
        QObject::connect(&presenter, &ErrorPresenter::errorShown, &presenter,
                         [this](const QString& message) {
                             last = message;
                             ++count;
                         });
    }
    QString last;
    int count = 0;
};

/// Abre a janela de um perfil sobre o cenário real.
void signIn(MainWindow& window, AcceptanceWorld& world, const User& user) {
    window.setOrderGateway(&world.gateway);
    window.setCurrentUser(user);
    showExposed(window);
}

}  // namespace

// -------------------------------------------------------------------------------------------
// Consulta de OS por perfil
// -------------------------------------------------------------------------------------------

SCENARIO("Cliente consulta apenas as próprias OS não recusadas", "[acceptance][gui][query]") {
    ensureApp();
    GIVEN("OS de dois clientes, sendo uma do cliente 10 recusada por falta de estoque") {
        AcceptanceWorld world;
        const int mine = world.seedOrder(10, "AAA1A11");
        const int rejected = world.seedOrder(10, "BBB2B22");
        world.seedOrder(11, "CCC3C33");
        world.seedRejection(rejected);

        WHEN("o cliente 10 se identifica") {
            MainWindow window(QStringLiteral("Oficina Teste"));
            signIn(window, world, User(10, "Cliente", Role::Customer));

            THEN("a lista mostra só a OS dele que não foi recusada, com o estado em português") {
                REQUIRE((window.currentScreen() == Screen::OrderList));
                auto* table = require<QTableWidget>(&window, "ordersTable");
                REQUIRE((table->rowCount() == 1));
                REQUIRE((cellText(table, 0, 0) == QString::number(mine)));
                REQUIRE((cellText(table, 0, 1) == QStringLiteral("AAA1A11")));
                REQUIRE((cellText(table, 0, 3) == QStringLiteral("Aguardando orçamento")));
                REQUIRE((cellText(table, 0, 4) == QStringLiteral("3")));
            }
        }
    }
}

SCENARIO("Mecânico consulta apenas as OS que ele abriu", "[acceptance][gui][query]") {
    ensureApp();
    GIVEN("duas OS abertas pelo mecânico 7 e uma pelo mecânico 8") {
        AcceptanceWorld world;
        const int a = world.seedOrder(10, "AAA1A11", 7);
        world.seedOrder(11, "BBB2B22", 8);
        const int c = world.seedOrder(12, "CCC3C33", 7);

        WHEN("o mecânico 7 abre a lista de ordens") {
            MainWindow window(QStringLiteral("Oficina Teste"));
            signIn(window, world, User(7, "Carlos", Role::Mechanic));
            window.showScreen(Screen::OrderList);

            THEN("somente as duas OS dele são listadas") {
                REQUIRE((window.currentScreen() == Screen::OrderList));
                auto* table = require<QTableWidget>(&window, "ordersTable");
                REQUIRE((table->rowCount() == 2));
                REQUIRE((cellText(table, 0, 0) == QString::number(a)));
                REQUIRE((cellText(table, 1, 0) == QString::number(c)));
            }
        }
    }
}

SCENARIO("Gerente consulta todas as OS com o estado de cada uma", "[acceptance][gui][query]") {
    ensureApp();
    GIVEN("uma OS aguardando orçamento, uma orçada e uma recusada") {
        AcceptanceWorld world;
        world.seedOrder(10, "AAA1A11");
        const int budgeted = world.seedOrder(11, "BBB2B22");
        const int rejected = world.seedOrder(12, "CCC3C33");
        world.seedBudget(budgeted);
        world.seedRejection(rejected);

        WHEN("o Gerente se identifica") {
            MainWindow window(QStringLiteral("Oficina Teste"));
            signIn(window, world, User(1, "Gerente", Role::Manager));

            THEN("a lista traz as três OS e cada estado aparece em português") {
                REQUIRE((window.currentScreen() == Screen::OrderList));
                auto* table = require<QTableWidget>(&window, "ordersTable");
                REQUIRE((table->rowCount() == 3));
                CHECK(table->editTriggers() == QAbstractItemView::NoEditTriggers);
                REQUIRE((cellText(table, 0, 3) == QStringLiteral("Aguardando orçamento")));
                REQUIRE((cellText(table, 1, 3) == QStringLiteral("Aguardando aceite do cliente")));
                REQUIRE((cellText(table, 2, 3) == QStringLiteral("Recusada por falta de estoque")));
            }
        }
    }

    GIVEN("nenhuma OS cadastrada") {
        AcceptanceWorld world;

        WHEN("o Gerente se identifica") {
            MainWindow window(QStringLiteral("Oficina Teste"));
            signIn(window, world, User(1, "Gerente", Role::Manager));

            THEN("a tabela fica vazia e a mensagem de lista vazia é exibida") {
                auto* list = window.findChild<OrderListScreen*>();
                REQUIRE(list != nullptr);
                REQUIRE((require<QTableWidget>(list, "ordersTable")->rowCount() == 0));
                REQUIRE_FALSE(require<QLabel>(list, "emptyLabel")->isHidden());
            }
        }
    }
}

// -------------------------------------------------------------------------------------------
// Detalhamento e histórico
// -------------------------------------------------------------------------------------------

SCENARIO("Detalhe de uma OS orçada mostra veículo, peças, orçamento e histórico",
         "[acceptance][gui][query]") {
    ensureApp();
    GIVEN("uma OS que o Almoxarife já orçou e o Gerente na lista de ordens") {
        AcceptanceWorld world;
        const int orderId = world.seedOrder(10, "AAA1A11");
        world.seedBudget(orderId, 250.5, 5);
        MainWindow window(QStringLiteral("Oficina Teste"));
        signIn(window, world, User(1, "Gerente", Role::Manager));

        WHEN("ele seleciona a OS e pede os detalhes") {
            clickRow(require<QTableWidget>(&window, "ordersTable"), 0);
            clickButton(&window, "detailButton");

            THEN("o detalhe apresenta os dados da OS e o orçamento enviado") {
                REQUIRE((window.currentScreen() == Screen::OrderDetail));
                auto* detail = window.findChild<OrderDetailScreen*>();
                REQUIRE(detail != nullptr);
                REQUIRE((detail->orderId() == orderId));
                const QString text = require<QLabel>(detail, "detailText")->text();
                REQUIRE(text.contains(QStringLiteral("OS #%1").arg(orderId)));
                REQUIRE(text.contains(QStringLiteral("Estado: Aguardando aceite do cliente")));
                REQUIRE(text.contains(QStringLiteral("Veículo: AAA1A11")));
                REQUIRE(text.contains(QStringLiteral("Fiat Uno (2015)")));
                REQUIRE(text.contains(QStringLiteral("Diagnóstico: Freio com ruído")));
                REQUIRE(text.contains(QStringLiteral("Pastilha de freio × 2")));
                REQUIRE(text.contains(QStringLiteral("mão de obra R$ 100,00")));
                REQUIRE(text.contains(QStringLiteral("total R$ 350,50")));
                REQUIRE(text.contains(QStringLiteral("prazo 5 dias")));

                AND_THEN("o histórico mostra a transição feita pelo Almoxarife") {
                    auto* history = require<QTableWidget>(detail, "historyTable");
                    REQUIRE((history->rowCount() == 1));
                    CHECK(history->editTriggers() == QAbstractItemView::NoEditTriggers);
                    REQUIRE_FALSE(cellText(history, 0, 0).isEmpty());
                    REQUIRE((cellText(history, 0, 1) == QStringLiteral("Aguardando orçamento")));
                    REQUIRE((cellText(history, 0, 2) ==
                             QStringLiteral("Aguardando aceite do cliente")));
                    REQUIRE((cellText(history, 0, 3) == QStringLiteral("3")));
                }
            }

            AND_WHEN("ele clica em voltar") {
                clickButton(&window, "detailBackButton");

                THEN("retorna à lista de ordens") {
                    REQUIRE((window.currentScreen() == Screen::OrderList));
                }
            }
        }
    }
}

SCENARIO("Detalhe de uma OS sem orçamento indica que ele ainda não foi enviado",
         "[acceptance][gui][query]") {
    ensureApp();
    GIVEN("uma OS aguardando orçamento e o mecânico que a abriu na lista de ordens") {
        AcceptanceWorld world;
        const int orderId = world.seedOrder(10, "AAA1A11", 7);
        MainWindow window(QStringLiteral("Oficina Teste"));
        signIn(window, world, User(7, "Carlos", Role::Mechanic));
        window.showScreen(Screen::OrderList);

        WHEN("ele abre os detalhes da OS") {
            clickRow(require<QTableWidget>(&window, "ordersTable"), 0);
            clickButton(&window, "detailButton");

            THEN("o detalhe informa que não há orçamento e o histórico está vazio") {
                REQUIRE((window.currentScreen() == Screen::OrderDetail));
                auto* detail = window.findChild<OrderDetailScreen*>();
                REQUIRE(detail != nullptr);
                REQUIRE((detail->orderId() == orderId));
                REQUIRE(require<QLabel>(detail, "detailText")
                            ->text()
                            .contains(QStringLiteral("Orçamento: ainda não enviado")));
                REQUIRE((require<QTableWidget>(detail, "historyTable")->rowCount() == 0));
                REQUIRE(require<QLabel>(detail, "detailText")->text().contains(
                    QStringLiteral("Nenhuma mudança de estado registrada.")));
            }
        }
    }
}

// -------------------------------------------------------------------------------------------
// Gerente — OS recusadas por falta de estoque
// -------------------------------------------------------------------------------------------

SCENARIO("Gerente lista as OS recusadas por falta de estoque e abre o detalhe",
         "[acceptance][gui][manager]") {
    ensureApp();
    GIVEN("uma OS aguardando orçamento e uma recusada pelo Almoxarife") {
        AcceptanceWorld world;
        world.seedOrder(10, "AAA1A11");
        const int rejected = world.seedOrder(11, "BBB2B22");
        world.seedRejection(rejected);
        MainWindow window(QStringLiteral("Oficina Teste"));
        signIn(window, world, User(1, "Gerente", Role::Manager));

        WHEN("o Gerente abre a tela de recusadas") {
            window.showScreen(Screen::RejectedOrders);
            auto* screen = window.findChild<RejectedOrdersScreen*>();
            REQUIRE(screen != nullptr);

            THEN("somente a OS recusada é listada") {
                auto* table = require<QTableWidget>(screen, "rejectedTable");
                REQUIRE((table->rowCount() == 1));
                REQUIRE((cellText(table, 0, 0) == QString::number(rejected)));
                REQUIRE((cellText(table, 0, 1) == QStringLiteral("BBB2B22")));
                REQUIRE(require<QLabel>(screen, "emptyLabel")->isHidden());
            }

            AND_WHEN("ele abre o detalhe da OS recusada") {
                clickRow(require<QTableWidget>(screen, "rejectedTable"), 0);
                clickButton(screen, "rejectedDetailButton");

                THEN("o detalhe mostra o estado e a recusa no histórico") {
                    REQUIRE((window.currentScreen() == Screen::OrderDetail));
                    auto* detail = window.findChild<OrderDetailScreen*>();
                    REQUIRE(detail != nullptr);
                    REQUIRE(require<QLabel>(detail, "detailText")
                                ->text()
                                .contains(QStringLiteral("Estado: Recusada por falta de estoque")));
                    auto* history = require<QTableWidget>(detail, "historyTable");
                    REQUIRE((history->rowCount() == 1));
                    REQUIRE((cellText(history, 0, 1) == QStringLiteral("Aguardando orçamento")));
                    REQUIRE((cellText(history, 0, 2) ==
                             QStringLiteral("Recusada por falta de estoque")));
                    REQUIRE((cellText(history, 0, 3) == QStringLiteral("3")));

                    AND_THEN("voltar retorna à lista de recusadas") {
                        clickButton(&window, "detailBackButton");
                        REQUIRE((window.currentScreen() == Screen::RejectedOrders));
                    }
                }
            }
        }
    }

    GIVEN("nenhuma OS recusada") {
        AcceptanceWorld world;
        world.seedOrder(10, "AAA1A11");
        MainWindow window(QStringLiteral("Oficina Teste"));
        signIn(window, world, User(1, "Gerente", Role::Manager));

        WHEN("o Gerente abre a tela de recusadas") {
            window.showScreen(Screen::RejectedOrders);
            auto* screen = window.findChild<RejectedOrdersScreen*>();
            REQUIRE(screen != nullptr);

            THEN("a tabela fica vazia e a mensagem de lista vazia é exibida") {
                REQUIRE((require<QTableWidget>(screen, "rejectedTable")->rowCount() == 0));
                REQUIRE_FALSE(require<QLabel>(screen, "emptyLabel")->isHidden());
            }
        }
    }
}

// -------------------------------------------------------------------------------------------
// Acesso não autorizado
// -------------------------------------------------------------------------------------------

SCENARIO("Perfis não alcançam telas de outros perfis", "[acceptance][gui][authorization]") {
    ensureApp();
    GIVEN("uma janela por perfil sobre o serviço real") {
        AcceptanceWorld world;
        MainWindow mechanic(QStringLiteral("Oficina Teste"));
        signIn(mechanic, world, User(7, "Carlos", Role::Mechanic));
        MainWindow stockroom(QStringLiteral("Oficina Teste"));
        signIn(stockroom, world, User(3, "Ana", Role::Stockroom));
        MainWindow customer(QStringLiteral("Oficina Teste"));
        signIn(customer, world, User(10, "Cliente", Role::Customer));

        WHEN("cada perfil tenta exibir uma tela que não é sua") {
            mechanic.showScreen(Screen::PendingOrders);
            mechanic.showScreen(Screen::RejectedOrders);
            stockroom.showScreen(Screen::OrderList);
            stockroom.showScreen(Screen::RejectedOrders);
            customer.showScreen(Screen::OpenOrder);
            customer.showScreen(Screen::PendingOrders);

            THEN("os pedidos são ignorados e cada janela permanece na tela inicial do perfil") {
                REQUIRE((mechanic.currentScreen() == Screen::OpenOrder));
                REQUIRE((stockroom.currentScreen() == Screen::PendingOrders));
                REQUIRE((customer.currentScreen() == Screen::OrderList));
            }
        }
    }
}

SCENARIO("Operações negadas pelo serviço aparecem como mensagem em português",
         "[acceptance][gui][authorization]") {
    ensureApp();
    GIVEN("uma OS aberta pelo mecânico 7 para o cliente 10, já recusada, e outra aberta para o cliente 11") {
        AcceptanceWorld world;
        const int ownRejected = world.seedOrder(10, "AAA1A11", 7);
        const int others = world.seedOrder(11, "BBB2B22", 7);
        world.seedRejection(ownRejected);
        ErrorPresenter errors(nullptr);
        ErrorSpy spy(errors);

        WHEN("um cliente tenta ver o detalhe da OS de outro cliente") {
            OrderDetailScreen screen(world.gateway, errors);
            screen.setUser(User(10, "Cliente", Role::Customer));
            screen.showOrder(others);

            THEN("o acesso é negado e nenhum dado da OS é exibido") {
                REQUIRE((spy.last == deniedMessage()));
                REQUIRE_FALSE(screen.orderId().has_value());
                REQUIRE(require<QLabel>(&screen, "detailText")->text().isEmpty());
            }
        }

        WHEN("um cliente tenta ver o detalhe da própria OS recusada") {
            OrderDetailScreen screen(world.gateway, errors);
            screen.setUser(User(10, "Cliente", Role::Customer));
            screen.showOrder(ownRejected);

            THEN("o acesso é negado") {
                REQUIRE((spy.last == deniedMessage()));
                REQUIRE_FALSE(screen.orderId().has_value());
            }
        }

        WHEN("um mecânico tenta ver o detalhe de uma OS aberta por outro mecânico") {
            OrderDetailScreen screen(world.gateway, errors);
            screen.setUser(User(8, "Outro", Role::Mechanic));
            screen.showOrder(others);

            THEN("o acesso é negado") {
                REQUIRE((spy.last == deniedMessage()));
                REQUIRE_FALSE(screen.orderId().has_value());
            }
        }

        WHEN("o Gerente consulta uma OS que não existe") {
            OrderDetailScreen screen(world.gateway, errors);
            screen.setUser(User(1, "Gerente", Role::Manager));
            screen.showOrder(999);

            THEN("a mensagem informa que nenhuma OS foi encontrada") {
                REQUIRE((spy.last == notFoundMessage()));
                REQUIRE_FALSE(screen.orderId().has_value());
            }
        }

        WHEN("um mecânico tenta listar as OS recusadas") {
            RejectedOrdersScreen screen(world.gateway, errors);
            screen.setUser(User(7, "Carlos", Role::Mechanic));
            screen.refresh();

            THEN("o acesso é negado e a lista fica vazia") {
                REQUIRE((spy.last == deniedMessage()));
                REQUIRE((screen.orderCount() == 0));
            }
        }

        WHEN("o Almoxarife tenta listar as ordens de serviço") {
            OrderListScreen screen(world.gateway, errors);
            screen.setUser(User(3, "Ana", Role::Stockroom));
            screen.refresh();

            THEN("o acesso é negado e a lista fica vazia") {
                REQUIRE((spy.last == deniedMessage()));
                REQUIRE((screen.orderCount() == 0));
            }
        }

        WHEN("um mecânico tenta listar as OS pendentes de orçamento") {
            PendingOrdersScreen screen(world.gateway, errors);
            screen.setUser(User(7, "Carlos", Role::Mechanic));
            screen.refresh();

            THEN("o acesso é negado e a lista fica vazia") {
                REQUIRE((spy.last == deniedMessage()));
                REQUIRE((screen.orderCount() == 0));
            }
        }

        WHEN("o Almoxarife tenta abrir uma OS pelo formulário com todos os campos obrigatórios preenchidos") {
            OpenOrderScreen screen(world.gateway, errors);
            screen.setUser(User(3, "Ana", Role::Stockroom));
            // O formulário é preenchido para passar pela validação de campos da GUI (P3) e
            // exercitar a negativa de permissão que vem do serviço.
            showExposed(screen);
            typeInteger(&screen, "clientIdEdit", 10);
            typeInto(&screen, "plateEdit", QStringLiteral("DDD4D44"));
            typeInto(&screen, "modelEdit", QStringLiteral("Fiat Uno"));
            typeIntoPlain(&screen, "diagnosisEdit", QStringLiteral("Freio com ruído"));
            clickButton(&screen, "submitButton");

            THEN("o acesso é negado e nenhuma OS nova é criada") {
                REQUIRE((spy.last == deniedMessage()));
                REQUIRE((world.repository->listAll().size() == 2U));
            }
        }
    }
}

// -------------------------------------------------------------------------------------------
// Tratamento de erros em dados desatualizados na tela
// -------------------------------------------------------------------------------------------

SCENARIO("Recusar uma OS que deixou de aguardar orçamento mostra erro de transição",
         "[acceptance][gui][errors]") {
    ensureApp();
    GIVEN("a lista de pendentes exibida e a OS orçada por outra sessão depois disso") {
        AcceptanceWorld world;
        const int orderId = world.seedOrder(10, "AAA1A11");
        ErrorPresenter errors(nullptr);
        ErrorSpy spy(errors);
        PendingOrdersScreen screen(world.gateway, errors);
        screen.setUser(User(3, "Ana", Role::Stockroom));
        screen.setConfirmation([](const QString&) { return true; });
        screen.refresh();
        REQUIRE((screen.orderCount() == 1));
        world.seedBudget(orderId);

        WHEN("o Almoxarife tenta recusar a OS que ainda aparece na lista") {
            showExposed(screen);
            clickRow(require<QTableWidget>(&screen, "ordersTable"), 0);
            clickButton(&screen, "rejectButton");

            THEN("a GUI mostra o erro de transição inválida e a OS continua aguardando aceite") {
                REQUIRE((spy.last == invalidTransitionMessage()));
                const auto stored = world.repository->findById(orderId);
                REQUIRE(stored.has_value());
                REQUIRE((stored->state() == OrderStatus::PendingAcceptance));
            }
        }
    }
}

SCENARIO("Enviar orçamento de uma OS recusada nesse meio tempo mostra erro de transição",
         "[acceptance][gui][errors]") {
    ensureApp();
    GIVEN("a tela de orçamento aberta e a OS recusada por outra sessão depois disso") {
        AcceptanceWorld world;
        const int orderId = world.seedOrder(10, "AAA1A11");
        MainWindow window(QStringLiteral("Oficina Teste"));
        signIn(window, world, User(3, "Ana", Role::Stockroom));
        clickRow(require<QTableWidget>(&window, "ordersTable"), 0);
        clickButton(&window, "budgetButton");
        REQUIRE((window.currentScreen() == Screen::SendBudget));
        world.seedRejection(orderId);

        WHEN("o Almoxarife envia o orçamento") {
            auto* budget = window.findChild<SendBudgetScreen*>();
            REQUIRE(budget != nullptr);
            clickButton(budget, "sendButton");

            THEN("a janela mostra o erro, permanece na tela e a OS continua recusada") {
                REQUIRE((window.statusBar()->currentMessage() == invalidTransitionMessage()));
                REQUIRE((window.currentScreen() == Screen::SendBudget));
                const auto stored = world.repository->findById(orderId);
                REQUIRE(stored.has_value());
                REQUIRE((stored->state() == OrderStatus::RejectedLackOfStock));
                REQUIRE_FALSE(stored->budget().has_value());
            }
        }
    }
}

// -------------------------------------------------------------------------------------------
// Ciclo entre perfis
// -------------------------------------------------------------------------------------------

SCENARIO("Cada perfil vê o resultado da ação do Almoxarife", "[acceptance][gui][cycle]") {
    ensureApp();
    GIVEN("uma OS do cliente 10 aguardando orçamento") {
        AcceptanceWorld world;
        const int orderId = world.seedOrder(10, "AAA1A11");

        WHEN("o Almoxarife envia o orçamento pela GUI") {
            MainWindow stockroom(QStringLiteral("Oficina Teste"));
            signIn(stockroom, world, User(3, "Ana", Role::Stockroom));
            clickRow(require<QTableWidget>(&stockroom, "ordersTable"), 0);
            clickButton(&stockroom, "budgetButton");
            auto* budget = stockroom.findChild<SendBudgetScreen*>();
            REQUIRE(budget != nullptr);
            typeDecimal(budget, "partsValueEdit", 250.5);
            clickButton(budget, "sendButton");

            THEN("o cliente e o Gerente passam a ver a OS aguardando o aceite do cliente") {
                MainWindow customer(QStringLiteral("Oficina Teste"));
                signIn(customer, world, User(10, "Cliente", Role::Customer));
                auto* customerTable = require<QTableWidget>(&customer, "ordersTable");
                REQUIRE((customerTable->rowCount() == 1));
                REQUIRE((cellText(customerTable, 0, 0) == QString::number(orderId)));
                REQUIRE((cellText(customerTable, 0, 3) ==
                         QStringLiteral("Aguardando aceite do cliente")));

                MainWindow manager(QStringLiteral("Oficina Teste"));
                signIn(manager, world, User(1, "Gerente", Role::Manager));
                auto* managerTable = require<QTableWidget>(&manager, "ordersTable");
                REQUIRE((managerTable->rowCount() == 1));
                REQUIRE((cellText(managerTable, 0, 3) ==
                         QStringLiteral("Aguardando aceite do cliente")));
            }
        }

        WHEN("o Almoxarife recusa a OS por falta de estoque pela GUI") {
            ErrorPresenter errors(nullptr);
            PendingOrdersScreen pending(world.gateway, errors);
            pending.setUser(User(3, "Ana", Role::Stockroom));
            pending.setConfirmation([](const QString&) { return true; });
            pending.refresh();
            showExposed(pending);
            clickRow(require<QTableWidget>(&pending, "ordersTable"), 0);
            clickButton(&pending, "rejectButton");

            THEN("o cliente deixa de ver a OS e o Gerente a vê entre as recusadas") {
                MainWindow customer(QStringLiteral("Oficina Teste"));
                signIn(customer, world, User(10, "Cliente", Role::Customer));
                REQUIRE((require<QTableWidget>(&customer, "ordersTable")->rowCount() == 0));

                MainWindow manager(QStringLiteral("Oficina Teste"));
                signIn(manager, world, User(1, "Gerente", Role::Manager));
                manager.showScreen(Screen::RejectedOrders);
                auto* rejected = manager.findChild<RejectedOrdersScreen*>();
                REQUIRE(rejected != nullptr);
                auto* table = require<QTableWidget>(rejected, "rejectedTable");
                REQUIRE((table->rowCount() == 1));
                REQUIRE((cellText(table, 0, 0) == QString::number(orderId)));
            }
        }
    }
}
