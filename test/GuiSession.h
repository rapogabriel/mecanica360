/**
 * @file GuiSession.h
 * @brief Conduz sessões Qt pela IoC e auxilia na identificação, abertura e leitura de ordens.
 */

#pragma once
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
#include "TemporaryDirectory.h"
#include "GuiTestApp.h"
#include "GuiInteraction.h"



namespace gui_session {
using namespace mecanica360;

/// Roda a GUI oficial pela IoC. Quando o loop de eventos inicia, localiza a janela com a tela de
/// identificação, executa `drive` sobre ela e encerra o loop com o código 17.
inline void runGui(const ApplicationSettings& settings, const std::function<void(QWidget&)>& drive) {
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
inline void identify(QWidget& window, int id, const QString& name, Role role) {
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
inline void openOrderAsMechanic(QWidget& window) {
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
inline void checkOrderAsManager(QWidget& window) {
    identify(window, 1, QStringLiteral("Gerente"), Role::Manager);
    const auto* table = require<QTableWidget>(&window, "ordersTable");
    REQUIRE(table->rowCount() == 1);
    CHECK(cellText(table, 0, 1) == QStringLiteral("ABC1D23"));
}

inline ApplicationSettings sqliteSettings(const fx::TemporaryDirectory& dir) {
    ApplicationSettings settings;
    settings.repository = RepositoryKind::Sqlite;
    settings.sqlitePath = (dir.path / "orders.db").string();
    settings.companyName = "Oficina de teste";
    settings.brand = "Marca de teste";
    return settings;
}

}  // namespace
