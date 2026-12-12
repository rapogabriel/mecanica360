/**
 * @file test_acceptance_identification.cpp
 * @brief Testes de aceitação da identificação do usuário (issue #66): da tela de identificação
 *        até a chamada do serviço.
 *
 * Cada cenário (Catch2 `SCENARIO`/`GIVEN`/`WHEN`/`THEN`) usa a GUI real sobre o
 * `ServiceOrderService` real e o repositório SQLite temporário, ligados por
 * `ServiceOrderGatewayAdapter`. Diferente dos demais fluxos de aceitação, o usuário nunca é
 * definido por `setCurrentUser`: ele é escolhido digitando nos campos da `IdentificationScreen`
 * e clicando em "Entrar", com `QTest::keyClicks`, `QTest::keyClick` e `QTest::mouseClick`
 * (decisão híbrida da issue #76), na plataforma Qt offscreen. Não há `main` próprio.
 *
 * Critérios da #66 cobertos de ponta a ponta:
 * - sem usuário escolhido não há navegação;
 * - cada perfil vê só as telas do seu mapa;
 * - o `User` escolhido é o passado às chamadas do serviço (`openSO` e `sendBudget`), inclusive
 *   depois de trocar de usuário.
 *
 * Os textos digitados são ASCII: `QTest::keyClicks` aborta com caracteres não ASCII.
 */

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStatusBar>
#include <QString>
#include <QStringList>
#include <QTableWidget>
#include <QTest>
#include <QAbstractButton>

#include "../../AcceptanceSupport.h"
#include "../../GuiTestApp.h"
#include "Types.h"
#include "ValueClasses.h"
#include "gui/MainWindow.h"
#include "gui/OpenOrderScreen.h"

using namespace mecanica360;
using mecanica360::gui::MainWindow;
using mecanica360::gui::OpenOrderScreen;
using mecanica360::gui::Screen;

namespace {

/// Exibe a janela (offscreen) e exige a exposição, para o layout ser ativado.
void showExposed(QWidget& widget) {
    widget.show();
    REQUIRE(QTest::qWaitForWindowExposed(&widget));
}

/// Liga a janela ao serviço real e a exibe na tela de identificação.
void startSession(MainWindow& window, AcceptanceWorld& world) {
    window.setOrderGateway(&world.gateway);
    showExposed(window);
}

/// Processa os eventos pendentes (criação e layout da tela aberta depois do clique).
void settle() {
    QApplication::processEvents();
}

/// Seleciona todo o conteúdo do campo numérico `objectName` e digita `value`.
void typeInteger(QObject* root, const char* objectName, int value) {
    auto* box = require<QAbstractSpinBox>(root, objectName);
    box->selectAll();
    QTest::keyClicks(box, QString::number(value));
}

/// Seleciona todo o conteúdo do campo decimal `objectName` e digita `value` na localidade dele.
void typeDecimal(QObject* root, const char* objectName, double value) {
    auto* box = require<QDoubleSpinBox>(root, objectName);
    box->selectAll();
    QTest::keyClicks(box, box->locale().toString(value, 'f', box->decimals()));
}

/// Limpa o campo de texto `objectName` e digita `text` (somente ASCII).
void typeInto(QObject* root, const char* objectName, const QString& text) {
    auto* edit = require<QLineEdit>(root, objectName);
    edit->clear();
    QTest::keyClicks(edit, text);
}

/// Clica com o botão esquerdo no botão `objectName`.
void clickButton(QObject* root, const char* objectName) {
    QTest::mouseClick(require<QAbstractButton>(root, objectName), Qt::LeftButton);
}

/// Clica na primeira célula da linha `row`, selecionando a linha como o usuário faria.
void clickRow(QTableWidget* table, int row) {
    auto* item = table->item(row, 0);
    REQUIRE(item != nullptr);
    table->scrollToItem(item);
    QTest::mouseClick(table->viewport(), Qt::LeftButton, Qt::NoModifier,
                      table->visualItemRect(item).center());
    settle();
}

/// Escolhe o usuário na tela de identificação: id, nome e perfil digitados, e clique em Entrar.
void identify(MainWindow& window, int id, const QString& name, Role role) {
    typeInteger(&window, "idEdit", id);
    typeInto(&window, "nameEdit", name);
    auto* combo = require<QComboBox>(&window, "roleCombo");
    const int target = combo->findData(static_cast<int>(role));
    REQUIRE(target >= 0);
    for (int step = 0; step < combo->count() && combo->currentIndex() != target; ++step) {
        QTest::keyClick(combo, combo->currentIndex() < target ? Qt::Key_Down : Qt::Key_Up);
    }
    REQUIRE((combo->currentData().toInt() == static_cast<int>(role)));
    clickButton(&window, "confirmButton");
    settle();
}

/// Preenche o formulário de abertura de OS do Mecânico identificado e confirma.
void openOrderThroughForm(MainWindow& window, int clientId, const QString& plate) {
    auto* form = window.findChild<OpenOrderScreen*>();
    REQUIRE(form != nullptr);
    typeInteger(form, "clientIdEdit", clientId);
    typeInto(form, "plateEdit", plate);
    typeInto(form, "modelEdit", QStringLiteral("Fiat Uno"));
    auto* diagnosis = require<QPlainTextEdit>(form, "diagnosisEdit");
    diagnosis->clear();
    QTest::keyClicks(diagnosis, QStringLiteral("Freio com ruido"));
    typeDecimal(form, "laborEdit", 100.0);
    typeInteger(form, "deadlineEdit", 3);
    form->addPartRow(QStringLiteral("Pastilha de freio"), 2);
    clickButton(form, "submitButton");
    settle();
}

}  // namespace

SCENARIO("Sem identificação não há navegação e o nome em branco não entra",
         "[acceptance][gui][identification]") {
    ensureApp();
    GIVEN("a janela recém-aberta, na tela de identificação") {
        AcceptanceWorld world;
        MainWindow window(QStringLiteral("Oficina Teste"));
        startSession(window, world);

        THEN("não há usuário, menu lateral nem tela de perfil") {
            REQUIRE((window.currentScreen() == Screen::Identification));
            REQUIRE_FALSE(window.hasNavigation());
            REQUIRE_FALSE(window.currentUser().has_value());
            REQUIRE(window.navigationTitles().isEmpty());
        }

        WHEN("alguém tenta exibir uma tela de perfil sem se identificar") {
            window.showScreen(Screen::OrderList);
            window.showScreen(Screen::PendingOrders);

            THEN("os pedidos são ignorados") {
                REQUIRE((window.currentScreen() == Screen::Identification));
                REQUIRE_FALSE(window.hasNavigation());
            }
        }

        WHEN("ele clica em Entrar sem informar o nome") {
            clickButton(&window, "confirmButton");

            THEN("a mensagem do formulário aparece e nada é liberado") {
                auto* error = require<QLabel>(&window, "formError");
                REQUIRE_FALSE(error->isHidden());
                REQUIRE((error->text() == QStringLiteral("Informe o nome do usuário.")));
                REQUIRE_FALSE(window.hasNavigation());
                REQUIRE_FALSE(window.currentUser().has_value());
                REQUIRE((window.currentScreen() == Screen::Identification));
            }
        }

        WHEN("ele informa apenas espaços como nome e clica em Entrar") {
            typeInto(&window, "nameEdit", QStringLiteral("   "));
            clickButton(&window, "confirmButton");

            THEN("o nome em branco é recusado") {
                REQUIRE_FALSE(require<QLabel>(&window, "formError")->isHidden());
                REQUIRE_FALSE(window.hasNavigation());
                REQUIRE_FALSE(window.currentUser().has_value());
            }
        }
    }
}

SCENARIO("Mecânico identificado pela tela abre a OS com o próprio id",
         "[acceptance][gui][identification][mechanic]") {
    ensureApp();
    GIVEN("a janela na tela de identificação") {
        AcceptanceWorld world;
        MainWindow window(QStringLiteral("Oficina Teste"));
        startSession(window, world);

        WHEN("ele se identifica como o Mecânico 7") {
            identify(window, 7, QStringLiteral("Carlos"), Role::Mechanic);

            THEN("o usuário escolhido é o Mecânico 7 e o menu é o do perfil") {
                REQUIRE(window.currentUser().has_value());
                REQUIRE((window.currentUser()->id() == 7));
                REQUIRE((window.currentUser()->name() == "Carlos"));
                REQUIRE((window.currentUser()->role() == Role::Mechanic));
                REQUIRE(window.hasNavigation());
                REQUIRE((window.navigationTitles() ==
                         QStringList{QStringLiteral("Abrir ordem de serviço"),
                                     QStringLiteral("Ordens de serviço")}));
                REQUIRE((window.currentScreen() == Screen::OpenOrder));
            }

            AND_WHEN("ele preenche o formulário e abre a OS") {
                openOrderThroughForm(window, 42, QStringLiteral("ABC1D23"));

                THEN("a OS gravada pelo serviço pertence ao Mecânico 7") {
                    const auto orders = world.repository->listAll();
                    REQUIRE((orders.size() == 1U));
                    REQUIRE((orders.front().mechanicId() == 7));
                    REQUIRE((orders.front().clientId() == 42));
                    REQUIRE((orders.front().state() == OrderStatus::PendingBudget));
                    REQUIRE((window.statusBar()->currentMessage() ==
                             QStringLiteral("Ordem de serviço #%1 aberta com sucesso.")
                                 .arg(orders.front().id())));
                }
            }
        }
    }
}

SCENARIO("Almoxarife identificado pela tela envia o orçamento com o próprio id",
         "[acceptance][gui][identification][stockroom]") {
    ensureApp();
    GIVEN("uma OS aguardando orçamento e a janela na tela de identificação") {
        AcceptanceWorld world;
        const int orderId = world.seedOrder(10, "AAA1A11");
        MainWindow window(QStringLiteral("Oficina Teste"));
        startSession(window, world);

        WHEN("ele se identifica como a Almoxarife 3") {
            identify(window, 3, QStringLiteral("Ana"), Role::Stockroom);

            THEN("o menu é o do Almoxarife e a OS pendente é listada") {
                REQUIRE((window.currentUser()->id() == 3));
                REQUIRE((window.navigationTitles() ==
                         QStringList{QStringLiteral("OS pendentes de orçamento")}));
                REQUIRE((window.currentScreen() == Screen::PendingOrders));
                REQUIRE((require<QTableWidget>(&window, "ordersTable")->rowCount() == 1));
            }

            AND_WHEN("ela seleciona a OS, informa o valor das peças e envia o orçamento") {
                clickRow(require<QTableWidget>(&window, "ordersTable"), 0);
                clickButton(&window, "budgetButton");
                REQUIRE((window.currentScreen() == Screen::SendBudget));
                typeDecimal(&window, "partsValueEdit", 250.5);
                clickButton(&window, "sendButton");

                THEN("o histórico gravado pelo serviço traz o id da Almoxarife 3") {
                    const auto stored = world.repository->findById(orderId);
                    REQUIRE(stored.has_value());
                    REQUIRE((stored->state() == OrderStatus::PendingAcceptance));
                    REQUIRE((stored->budget()->partsValue() == Catch::Approx(250.5)));
                    REQUIRE((stored->history().size() == 1U));
                    REQUIRE((stored->history()[0].responsibleId() == 3));
                }
            }
        }
    }
}

SCENARIO("Trocar de usuário passa a usar o novo usuário nas chamadas do serviço",
         "[acceptance][gui][identification][switch]") {
    ensureApp();
    GIVEN("o Mecânico 7 identificado pela tela") {
        AcceptanceWorld world;
        MainWindow window(QStringLiteral("Oficina Teste"));
        startSession(window, world);
        identify(window, 7, QStringLiteral("Carlos"), Role::Mechanic);
        REQUIRE((window.currentUser()->id() == 7));

        WHEN("ele clica em Trocar usuário") {
            clickButton(&window, "logoutButton");
            settle();

            THEN("volta à identificação, sem usuário e sem navegação") {
                REQUIRE((window.currentScreen() == Screen::Identification));
                REQUIRE_FALSE(window.hasNavigation());
                REQUIRE_FALSE(window.currentUser().has_value());
            }

            AND_WHEN("o Mecânico 8 se identifica e abre uma OS") {
                identify(window, 8, QStringLiteral("Marcos"), Role::Mechanic);
                REQUIRE((window.currentUser()->id() == 8));
                openOrderThroughForm(window, 42, QStringLiteral("ABC1D23"));

                THEN("a OS gravada pertence ao Mecânico 8, e não ao anterior") {
                    const auto orders = world.repository->listAll();
                    REQUIRE((orders.size() == 1U));
                    REQUIRE((orders.front().mechanicId() == 8));
                }
            }

            AND_WHEN("o Cliente 10 se identifica") {
                identify(window, 10, QStringLiteral("Cliente"), Role::Customer);

                THEN("ele vê só o menu do Cliente e as telas de outros perfis são ignoradas") {
                    REQUIRE((window.navigationTitles() ==
                             QStringList{QStringLiteral("Ordens de serviço")}));
                    REQUIRE((window.currentScreen() == Screen::OrderList));
                    window.showScreen(Screen::OpenOrder);
                    window.showScreen(Screen::PendingOrders);
                    REQUIRE((window.currentScreen() == Screen::OrderList));
                }
            }
        }
    }
}
