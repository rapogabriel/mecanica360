/**
 * @file test_acceptance_search_by_id.cpp
 * @brief Testes de aceitação da busca direta por número da OS na tela T4 (issues #71 e #64).
 *
 * Cada cenário usa a GUI real sobre o `ServiceOrderService` real e o SQLite temporário, ligados
 * por `ServiceOrderGatewayAdapter`. A digitação e o clique usam `QTest::keyClicks`,
 * `QTest::keyClick` e `QTest::mouseClick` (decisão híbrida da issue #76: Catch2 estrutura os
 * testes e o QTest simula a interação), na plataforma Qt offscreen. Não há `main` próprio.
 *
 * Operação coberta: `checkSOById`, acionada pelo campo e pelo botão de busca da T4.
 */

#include <catch2/catch_test_macros.hpp>

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QTableWidget>
#include <QTest>

#include "../../AcceptanceSupport.h"
#include "../../GuiTestApp.h"
#include "Types.h"
#include "ValueClasses.h"
#include "gui/ErrorPresenter.h"
#include "gui/MainWindow.h"
#include "gui/OrderDetailScreen.h"
#include "gui/OrderListScreen.h"

using namespace mecanica360;
using mecanica360::gui::ErrorPresenter;
using mecanica360::gui::MainWindow;
using mecanica360::gui::OrderDetailScreen;
using mecanica360::gui::Screen;

namespace {

QString deniedMessage() {
    return QStringLiteral("Você não tem permissão para executar esta operação.");
}

QString notFoundMessage() {
    return QStringLiteral("Nenhuma ordem de serviço encontrada com esse número.");
}

/// Mensagem que o `ErrorPresenter` mostra para `InvalidData` (evita repetir o texto no teste).
QString invalidDataMessage() {
    ErrorPresenter presenter(nullptr);
    QString message;
    QObject::connect(&presenter, &ErrorPresenter::errorShown, &presenter,
                     [&message](const QString& shown) { message = shown; });
    presenter.show(OrderError::InvalidData);
    return message;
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
    void reset() {
        last.clear();
        count = 0;
    }
    QString last;
    int count = 0;
};

/// Abre a janela de um perfil sobre o cenário real.
void signIn(MainWindow& window, AcceptanceWorld& world, const User& user) {
    window.setOrderGateway(&world.gateway);
    window.setCurrentUser(user);
    // Janela exibida (offscreen) para que o layout seja ativado e o QTest acerte os widgets.
    window.show();
    REQUIRE(QTest::qWaitForWindowExposed(&window));
}

/// Digita o número no campo de busca da T4 e clica em "Buscar OS".
void searchByClick(MainWindow& window, const QString& text) {
    auto* edit = require<QLineEdit>(&window, "searchEdit");
    edit->clear();
    QTest::keyClicks(edit, text);
    QTest::mouseClick(require<QPushButton>(&window, "searchButton"), Qt::LeftButton);
}

}  // namespace

SCENARIO("Busca direta por número da OS abre o detalhe com estado e histórico",
         "[acceptance][gui][search]") {
    ensureApp();
    GIVEN("uma OS orçada, uma OS recusada e o Gerente na lista de ordens") {
        AcceptanceWorld world;
        const int budgeted = world.seedOrder(10, "AAA1A11");
        world.seedBudget(budgeted, 250.5, 5);
        const int rejected = world.seedOrder(11, "BBB2B22");
        world.seedRejection(rejected);
        MainWindow window(QStringLiteral("Oficina Teste"));
        signIn(window, world, User(1, "Gerente", Role::Manager));
        ErrorSpy spy(window.errors());
        REQUIRE((window.currentScreen() == Screen::OrderList));

        WHEN("ele digita o número da OS orçada e clica em Buscar") {
            searchByClick(window, QString::number(budgeted));

            THEN("o detalhe da OS é aberto com o estado e o histórico, sem erros") {
                REQUIRE((window.currentScreen() == Screen::OrderDetail));
                auto* detail = window.findChild<OrderDetailScreen*>();
                REQUIRE(detail != nullptr);
                REQUIRE((detail->orderId() == budgeted));
                const QString text = require<QLabel>(detail, "detailText")->text();
                REQUIRE(text.contains(QStringLiteral("OS #%1").arg(budgeted)));
                REQUIRE(text.contains(QStringLiteral("Estado: Aguardando aceite do cliente")));
                auto* history = require<QTableWidget>(detail, "historyTable");
                REQUIRE((history->rowCount() == 1));
                REQUIRE((cellText(history, 0, 1) == QStringLiteral("Aguardando orçamento")));
                REQUIRE((cellText(history, 0, 2) ==
                         QStringLiteral("Aguardando aceite do cliente")));
                REQUIRE((spy.count == 0));
            }

            AND_WHEN("ele clica em voltar") {
                QTest::mouseClick(require<QPushButton>(&window, "detailBackButton"),
                                  Qt::LeftButton);

                THEN("retorna à lista de ordens") {
                    REQUIRE((window.currentScreen() == Screen::OrderList));
                }
            }
        }

        WHEN("ele digita o número da OS recusada e confirma com a tecla Enter") {
            auto* edit = require<QLineEdit>(&window, "searchEdit");
            edit->clear();
            QTest::keyClicks(edit, QString::number(rejected));
            QTest::keyClick(edit, Qt::Key_Return);

            THEN("o detalhe mostra o estado de recusa e a transição no histórico") {
                REQUIRE((window.currentScreen() == Screen::OrderDetail));
                auto* detail = window.findChild<OrderDetailScreen*>();
                REQUIRE(detail != nullptr);
                REQUIRE((detail->orderId() == rejected));
                REQUIRE(require<QLabel>(detail, "detailText")
                            ->text()
                            .contains(QStringLiteral("Estado: Recusada por falta de estoque")));
                auto* history = require<QTableWidget>(detail, "historyTable");
                REQUIRE((history->rowCount() == 1));
                REQUIRE((cellText(history, 0, 2) ==
                         QStringLiteral("Recusada por falta de estoque")));
            }
        }

        WHEN("ele busca um número com espaços ao redor") {
            searchByClick(window, QStringLiteral("  %1  ").arg(budgeted));

            THEN("os espaços são ignorados e a OS é encontrada") {
                REQUIRE((window.currentScreen() == Screen::OrderDetail));
                REQUIRE((window.findChild<OrderDetailScreen*>()->orderId() == budgeted));
            }
        }
    }
}

SCENARIO("Busca por número inexistente informa o erro e mantém a lista",
         "[acceptance][gui][search][errors]") {
    ensureApp();
    GIVEN("duas OS cadastradas e o Gerente na lista de ordens") {
        AcceptanceWorld world;
        const int first = world.seedOrder(10, "AAA1A11");
        world.seedOrder(11, "BBB2B22");
        MainWindow window(QStringLiteral("Oficina Teste"));
        signIn(window, world, User(1, "Gerente", Role::Manager));
        ErrorSpy spy(window.errors());
        auto* table = require<QTableWidget>(&window, "ordersTable");
        REQUIRE((table->rowCount() == 2));
        table->setCurrentCell(0, 0);

        WHEN("ele busca o número 999") {
            searchByClick(window, QStringLiteral("999"));

            THEN("a mensagem de OS não encontrada aparece e a tela continua na lista") {
                REQUIRE((spy.count == 1));
                REQUIRE((spy.last == notFoundMessage()));
                REQUIRE((window.currentScreen() == Screen::OrderList));
            }

            AND_THEN("a lista original segue completa e nenhuma linha fica selecionada") {
                REQUIRE((table->rowCount() == 2));
                REQUIRE(table->selectedItems().isEmpty());
            }
        }

        WHEN("uma busca com erro é seguida de uma busca válida") {
            searchByClick(window, QStringLiteral("999"));
            REQUIRE((window.currentScreen() == Screen::OrderList));
            searchByClick(window, QString::number(first));

            THEN("o detalhe da OS válida é aberto e só o primeiro erro foi apresentado") {
                REQUIRE((spy.count == 1));
                REQUIRE((window.currentScreen() == Screen::OrderDetail));
                REQUIRE((window.findChild<OrderDetailScreen*>()->orderId() == first));
            }
        }

        WHEN("o Gerente atualiza a lista depois de uma busca com erro") {
            searchByClick(window, QStringLiteral("999"));
            QTest::mouseClick(require<QPushButton>(&window, "refreshButton"), Qt::LeftButton);

            THEN("a listagem original continua funcional") {
                REQUIRE((table->rowCount() == 2));
                REQUIRE((window.currentScreen() == Screen::OrderList));
            }
        }
    }
}

SCENARIO("Busca por número de OS que o perfil não pode ver é negada",
         "[acceptance][gui][search][authorization]") {
    ensureApp();
    GIVEN("uma OS do cliente 11 aberta pelo mecânico 7 e outra do cliente 10") {
        AcceptanceWorld world;
        const int own = world.seedOrder(10, "AAA1A11", 7);
        const int others = world.seedOrder(11, "BBB2B22", 7);

        WHEN("o cliente 10 busca o número da OS do cliente 11") {
            MainWindow window(QStringLiteral("Oficina Teste"));
            signIn(window, world, User(10, "Cliente", Role::Customer));
            ErrorSpy spy(window.errors());
            searchByClick(window, QString::number(others));

            THEN("o acesso é negado e o detalhe não é aberto") {
                REQUIRE((spy.count == 1));
                REQUIRE((spy.last == deniedMessage()));
                REQUIRE((window.currentScreen() == Screen::OrderList));
            }

            AND_WHEN("em seguida ele busca o número da própria OS") {
                searchByClick(window, QString::number(own));

                THEN("a própria OS é encontrada") {
                    REQUIRE((window.currentScreen() == Screen::OrderDetail));
                    REQUIRE((window.findChild<OrderDetailScreen*>()->orderId() == own));
                }
            }
        }

        WHEN("o mecânico 8 busca o número de uma OS aberta pelo mecânico 7") {
            MainWindow window(QStringLiteral("Oficina Teste"));
            signIn(window, world, User(8, "Outro", Role::Mechanic));
            window.showScreen(Screen::OrderList);
            ErrorSpy spy(window.errors());
            searchByClick(window, QString::number(others));

            THEN("o acesso é negado e a tela continua na lista") {
                REQUIRE((spy.last == deniedMessage()));
                REQUIRE((window.currentScreen() == Screen::OrderList));
            }
        }
    }
}

SCENARIO("Busca com campo vazio ou entrada inválida não chega ao serviço",
         "[acceptance][gui][search][validation]") {
    ensureApp();
    GIVEN("uma OS cadastrada e o Gerente na lista de ordens") {
        AcceptanceWorld world;
        world.seedOrder(10, "AAA1A11");
        MainWindow window(QStringLiteral("Oficina Teste"));
        signIn(window, world, User(1, "Gerente", Role::Manager));
        ErrorSpy spy(window.errors());
        const QString expected = invalidDataMessage();
        REQUIRE_FALSE(expected.isEmpty());

        WHEN("ele clica em Buscar com o campo vazio") {
            searchByClick(window, QString());

            THEN("a entrada é rejeitada e a tela continua na lista") {
                REQUIRE((spy.count == 1));
                REQUIRE((spy.last == expected));
                REQUIRE((window.currentScreen() == Screen::OrderList));
            }
        }

        WHEN("ele busca apenas espaços em branco") {
            searchByClick(window, QStringLiteral("   "));

            THEN("a entrada é rejeitada") {
                REQUIRE((spy.last == expected));
                REQUIRE((window.currentScreen() == Screen::OrderList));
            }
        }

        WHEN("ele busca valores que não são um número de OS válido") {
            const QStringList invalid{QStringLiteral("abc"),   QStringLiteral("-5"),
                                      QStringLiteral("0"),     QStringLiteral("12x"),
                                      QStringLiteral("1.5"),   QStringLiteral("99999999999")};

            THEN("cada um é rejeitado com a mensagem de dados inválidos, sem abrir o detalhe") {
                for (const QString& text : invalid) {
                    CAPTURE(text);
                    spy.reset();
                    searchByClick(window, text);
                    REQUIRE((spy.count == 1));
                    REQUIRE((spy.last == expected));
                    REQUIRE((window.currentScreen() == Screen::OrderList));
                }
            }
        }
    }
}
