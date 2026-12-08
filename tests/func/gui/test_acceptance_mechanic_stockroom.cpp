/**
 * @file test_acceptance_mechanic_stockroom.cpp
 * @brief Testes de aceitação da GUI (issue #76): fluxos do Mecânico e do Almoxarife.
 *
 * Cada cenário (Catch2 `SCENARIO`/`GIVEN`/`WHEN`/`THEN`) usa a GUI real sobre o
 * `ServiceOrderService` real e o `FakeRepository`, ligados por `ServiceOrderGatewayAdapter`.
 * A interação é simulada por `QAbstractButton::click()` e pelos setters dos campos, na
 * plataforma Qt offscreen. Não há `main` próprio.
 *
 * Operações cobertas:
 * - Mecânico: abertura de OS (`openSO`), com sucesso e com dados inválidos.
 * - Almoxarife: listagem de pendentes (`searchNewSO`), envio de orçamento (`sendBudget`) e
 *   recusa por falta de estoque (`rejectDueLackOfStock`).
 */

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QString>
#include <QTableWidget>

#include "../../AcceptanceSupport.h"
#include "../../GuiTestApp.h"
#include "Types.h"
#include "ValueClasses.h"
#include "gui/ErrorPresenter.h"
#include "gui/MainWindow.h"
#include "gui/OpenOrderScreen.h"
#include "gui/PendingOrdersScreen.h"
#include "gui/SendBudgetScreen.h"

using namespace mecanica360;
using mecanica360::gui::ErrorPresenter;
using mecanica360::gui::MainWindow;
using mecanica360::gui::OpenOrderScreen;
using mecanica360::gui::PendingOrdersScreen;
using mecanica360::gui::Screen;
using mecanica360::gui::SendBudgetScreen;

namespace {

/// Preenche o formulário de abertura; `withPart` controla se há uma peça na tabela.
void fillOpenOrderForm(OpenOrderScreen& form, int clientId, const QString& plate, bool withPart) {
    require<QSpinBox>(&form, "clientIdEdit")->setValue(clientId);
    require<QLineEdit>(&form, "plateEdit")->setText(plate);
    require<QLineEdit>(&form, "modelEdit")->setText(QStringLiteral("Fiat Uno"));
    require<QSpinBox>(&form, "yearEdit")->setValue(2015);
    require<QPlainTextEdit>(&form, "diagnosisEdit")
        ->setPlainText(QStringLiteral("Freio com ruído"));
    require<QDoubleSpinBox>(&form, "laborEdit")->setValue(150.5);
    require<QSpinBox>(&form, "deadlineEdit")->setValue(3);
    if (withPart) {
        form.addPartRow(QStringLiteral("Pastilha de freio"), 2);
    }
}

/// Seleciona a linha da tabela de pendentes e clica em "Enviar orçamento".
void openBudgetFor(MainWindow& window, int row) {
    require<QTableWidget>(&window, "ordersTable")->setCurrentCell(row, 0);
    require<QPushButton>(&window, "budgetButton")->click();
}

}  // namespace

// -------------------------------------------------------------------------------------------
// Mecânico — abertura de OS
// -------------------------------------------------------------------------------------------

SCENARIO("Mecânico abre uma ordem de serviço pela GUI", "[acceptance][gui][mechanic]") {
    ensureApp();
    GIVEN("um Mecânico identificado e o formulário de abertura exibido") {
        AcceptanceWorld world;
        MainWindow window(QStringLiteral("Oficina Teste"));
        window.setOrderGateway(&world.gateway);
        window.setCurrentUser(User(7, "Carlos", Role::Mechanic));
        REQUIRE((window.currentScreen() == Screen::OpenOrder));
        auto* form = window.findChild<OpenOrderScreen*>();
        REQUIRE(form != nullptr);

        WHEN("ele preenche os dados completos e confirma") {
            fillOpenOrderForm(*form, 42, QStringLiteral(" ABC1D23 "), true);
            require<QPushButton>(form, "submitButton")->click();

            THEN("a OS é criada aguardando orçamento e vinculada ao mecânico") {
                const auto orders = world.repository->listAll();
                REQUIRE((orders.size() == 1U));
                const ServiceOrder& order = orders.front();
                REQUIRE((order.state() == OrderStatus::PendingBudget));
                REQUIRE((order.mechanicId() == 7));
                REQUIRE((order.clientId() == 42));
                REQUIRE((order.vehicle().plate() == "ABC1D23"));
                REQUIRE((order.diagnosis() == "Freio com ruído"));
                REQUIRE((order.parts().size() == 1U));
                REQUIRE((order.parts()[0].quantity() == 2));
                REQUIRE((order.labor() == Catch::Approx(150.5)));
                REQUIRE((order.deadline() == 3));

                AND_THEN("a janela confirma a abertura e o formulário é limpo") {
                    REQUIRE((window.statusBar()->currentMessage() ==
                             QStringLiteral("Ordem de serviço #%1 aberta com sucesso.")
                                 .arg(order.id())));
                    REQUIRE(require<QLineEdit>(form, "plateEdit")->text().isEmpty());
                    REQUIRE((require<QTableWidget>(form, "partsTable")->rowCount() == 0));
                }
            }
        }

        WHEN("ele confirma sem informar nenhuma peça") {
            fillOpenOrderForm(*form, 42, QStringLiteral("ABC1D23"), false);
            require<QPushButton>(form, "submitButton")->click();

            THEN("o serviço recusa os dados, nada é gravado e o formulário é mantido") {
                REQUIRE(world.repository->listAll().empty());
                REQUIRE((window.statusBar()->currentMessage() ==
                         QStringLiteral("Os dados informados são inválidos ou estão incompletos.")));
                REQUIRE((window.currentScreen() == Screen::OpenOrder));
                REQUIRE((require<QLineEdit>(form, "plateEdit")->text() ==
                         QStringLiteral("ABC1D23")));
            }
        }
    }
}

// -------------------------------------------------------------------------------------------
// Almoxarife — listagem de pendentes
// -------------------------------------------------------------------------------------------

SCENARIO("Almoxarife lista as OS pendentes de orçamento", "[acceptance][gui][stockroom]") {
    ensureApp();
    GIVEN("duas OS aguardando orçamento e uma OS já orçada") {
        AcceptanceWorld world;
        const int first = world.seedOrder(10, "AAA1A11");
        const int second = world.seedOrder(11, "BBB2B22", 8);
        const int budgeted = world.seedOrder(12, "CCC3C33");
        world.seedBudget(budgeted);

        WHEN("o Almoxarife se identifica") {
            MainWindow window(QStringLiteral("Oficina Teste"));
            window.setOrderGateway(&world.gateway);
            window.setCurrentUser(User(3, "Ana", Role::Stockroom));

            THEN("a tela de pendentes mostra somente as duas OS aguardando orçamento") {
                REQUIRE((window.currentScreen() == Screen::PendingOrders));
                auto* table = require<QTableWidget>(&window, "ordersTable");
                REQUIRE((table->rowCount() == 2));
                REQUIRE((cellText(table, 0, 0) == QString::number(first)));
                REQUIRE((cellText(table, 0, 1) == QStringLiteral("AAA1A11")));
                REQUIRE((cellText(table, 1, 0) == QString::number(second)));
                REQUIRE((cellText(table, 1, 1) == QStringLiteral("BBB2B22")));
                REQUIRE((cellText(table, 1, 4) == QStringLiteral("8")));
                REQUIRE(require<QLabel>(&window, "emptyLabel")->isHidden());
            }
        }
    }

    GIVEN("nenhuma OS aguardando orçamento") {
        AcceptanceWorld world;

        WHEN("o Almoxarife se identifica") {
            MainWindow window(QStringLiteral("Oficina Teste"));
            window.setOrderGateway(&world.gateway);
            window.setCurrentUser(User(3, "Ana", Role::Stockroom));

            THEN("a tabela fica vazia e a mensagem de lista vazia é exibida") {
                REQUIRE((require<QTableWidget>(&window, "ordersTable")->rowCount() == 0));
                REQUIRE_FALSE(require<QLabel>(&window, "emptyLabel")->isHidden());
            }
        }
    }
}

// -------------------------------------------------------------------------------------------
// Almoxarife — envio de orçamento
// -------------------------------------------------------------------------------------------

SCENARIO("Almoxarife envia o orçamento de uma OS", "[acceptance][gui][stockroom]") {
    ensureApp();
    GIVEN("uma OS aguardando orçamento e o Almoxarife na lista de pendentes") {
        AcceptanceWorld world;
        const int orderId = world.seedOrder(10, "AAA1A11");
        MainWindow window(QStringLiteral("Oficina Teste"));
        window.setOrderGateway(&world.gateway);
        window.setCurrentUser(User(3, "Ana", Role::Stockroom));
        REQUIRE((window.currentScreen() == Screen::PendingOrders));

        WHEN("ele seleciona a OS e abre a tela de orçamento") {
            openBudgetFor(window, 0);

            THEN("a tela de orçamento traz a estimativa do mecânico e o total calculado") {
                REQUIRE((window.currentScreen() == Screen::SendBudget));
                auto* budget = window.findChild<SendBudgetScreen*>();
                REQUIRE(budget != nullptr);
                REQUIRE((budget->orderId() == orderId));
                REQUIRE((require<QDoubleSpinBox>(budget, "laborValueEdit")->value() ==
                         Catch::Approx(100.0)));
                REQUIRE((require<QSpinBox>(budget, "deadlineEdit")->value() == 3));
            }
        }

        WHEN("ele informa peças, prazo válidos e envia") {
            openBudgetFor(window, 0);
            auto* budget = window.findChild<SendBudgetScreen*>();
            REQUIRE(budget != nullptr);
            require<QDoubleSpinBox>(budget, "partsValueEdit")->setValue(250.5);
            require<QSpinBox>(budget, "deadlineEdit")->setValue(5);
            REQUIRE((require<QLabel>(budget, "totalLabel")->text() == QStringLiteral("R$ 350.50")));
            require<QPushButton>(budget, "sendButton")->click();

            THEN("a OS passa a aguardar o aceite do cliente com o orçamento e o histórico") {
                const auto stored = world.repository->findById(orderId);
                REQUIRE(stored.has_value());
                REQUIRE((stored->state() == OrderStatus::PendingAcceptance));
                REQUIRE(stored->budget().has_value());
                REQUIRE((stored->budget()->partsValue() == Catch::Approx(250.5)));
                REQUIRE((stored->budget()->total() == Catch::Approx(350.5)));
                REQUIRE((stored->budget()->deadline() == 5));
                REQUIRE((stored->history().size() == 1U));
                REQUIRE((stored->history()[0].newState() == OrderStatus::PendingAcceptance));
                REQUIRE((stored->history()[0].responsibleId() == 3));

                AND_THEN("a janela volta à lista de pendentes, agora sem a OS, e confirma o envio") {
                    REQUIRE((window.currentScreen() == Screen::PendingOrders));
                    REQUIRE((require<QTableWidget>(&window, "ordersTable")->rowCount() == 0));
                    REQUIRE((window.statusBar()->currentMessage() ==
                             QStringLiteral("Orçamento da OS #%1 enviado com sucesso.")
                                 .arg(orderId)));
                }
            }
        }

        WHEN("ele envia o orçamento com prazo zero") {
            openBudgetFor(window, 0);
            auto* budget = window.findChild<SendBudgetScreen*>();
            REQUIRE(budget != nullptr);
            require<QDoubleSpinBox>(budget, "partsValueEdit")->setValue(250.5);
            require<QSpinBox>(budget, "deadlineEdit")->setValue(0);
            require<QPushButton>(budget, "sendButton")->click();

            THEN("o serviço recusa os dados, a OS segue aguardando orçamento e a tela é mantida") {
                const auto stored = world.repository->findById(orderId);
                REQUIRE(stored.has_value());
                REQUIRE((stored->state() == OrderStatus::PendingBudget));
                REQUIRE_FALSE(stored->budget().has_value());
                REQUIRE((window.currentScreen() == Screen::SendBudget));
                REQUIRE((window.statusBar()->currentMessage() ==
                         QStringLiteral("Os dados informados são inválidos ou estão incompletos.")));
            }
        }

        WHEN("ele abre a tela de orçamento e volta sem enviar") {
            openBudgetFor(window, 0);
            require<QPushButton>(&window, "backButton")->click();

            THEN("nada é alterado e a lista de pendentes é exibida de novo") {
                REQUIRE((window.currentScreen() == Screen::PendingOrders));
                const auto stored = world.repository->findById(orderId);
                REQUIRE(stored.has_value());
                REQUIRE((stored->state() == OrderStatus::PendingBudget));
            }
        }
    }
}

// -------------------------------------------------------------------------------------------
// Almoxarife — recusa por falta de estoque
// -------------------------------------------------------------------------------------------

SCENARIO("Almoxarife recusa uma OS por falta de estoque", "[acceptance][gui][stockroom]") {
    ensureApp();
    GIVEN("duas OS aguardando orçamento na tela de pendentes") {
        AcceptanceWorld world;
        const int first = world.seedOrder(10, "AAA1A11");
        const int second = world.seedOrder(11, "BBB2B22");
        ErrorPresenter errors(nullptr);
        PendingOrdersScreen screen(world.gateway, errors);
        screen.setUser(User(3, "Ana", Role::Stockroom));
        screen.refresh();
        REQUIRE((screen.orderCount() == 2));

        QString question;
        int rejectedId = 0;
        QObject::connect(&screen, &PendingOrdersScreen::orderRejected, &screen,
                         [&rejectedId](int id) { rejectedId = id; });
        auto* table = require<QTableWidget>(&screen, "ordersTable");

        WHEN("ele seleciona a segunda OS, clica em recusar e confirma") {
            screen.setConfirmation([&question](const QString& text) {
                question = text;
                return true;
            });
            table->setCurrentCell(1, 0);
            require<QPushButton>(&screen, "rejectButton")->click();

            THEN("a confirmação cita a OS e somente ela passa a recusada por falta de estoque") {
                REQUIRE(question.contains(QString::number(second)));
                REQUIRE((rejectedId == second));

                const auto rejected = world.repository->findById(second);
                REQUIRE(rejected.has_value());
                REQUIRE((rejected->state() == OrderStatus::RejectedLackOfStock));
                REQUIRE((rejected->history().size() == 1U));
                REQUIRE((rejected->history()[0].newState() == OrderStatus::RejectedLackOfStock));
                REQUIRE((rejected->history()[0].responsibleId() == 3));

                const auto untouched = world.repository->findById(first);
                REQUIRE(untouched.has_value());
                REQUIRE((untouched->state() == OrderStatus::PendingBudget));

                AND_THEN("a lista é atualizada e mostra apenas a OS restante") {
                    REQUIRE((screen.orderCount() == 1));
                    REQUIRE((table->rowCount() == 1));
                    REQUIRE((cellText(table, 0, 0) == QString::number(first)));
                }
            }
        }

        WHEN("ele clica em recusar mas não confirma") {
            screen.setConfirmation([](const QString&) { return false; });
            table->setCurrentCell(0, 0);
            require<QPushButton>(&screen, "rejectButton")->click();

            THEN("nenhuma OS é alterada") {
                REQUIRE((rejectedId == 0));
                for (const int id : {first, second}) {
                    const auto stored = world.repository->findById(id);
                    REQUIRE(stored.has_value());
                    REQUIRE((stored->state() == OrderStatus::PendingBudget));
                }
                REQUIRE((screen.orderCount() == 2));
            }
        }

        WHEN("ele clica em recusar sem selecionar nenhuma OS") {
            bool asked = false;
            screen.setConfirmation([&asked](const QString&) {
                asked = true;
                return true;
            });
            table->setCurrentCell(-1, -1);
            require<QPushButton>(&screen, "rejectButton")->click();

            THEN("a confirmação não é pedida e nada é alterado") {
                REQUIRE_FALSE(asked);
                REQUIRE((rejectedId == 0));
                REQUIRE((world.repository->listByState(OrderStatus::RejectedLackOfStock).empty()));
            }
        }
    }
}
