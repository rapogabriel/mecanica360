/**
 * @file GuiInteraction.h
 * @brief Helpers de interação com a GUI baseados em QTest (issue #76).
 *
 * Os testes de aceitação continuam estruturados em Catch2 (`SCENARIO`/`GIVEN`/`WHEN`/`THEN`);
 * estes helpers só simulam o usuário: clique do mouse, digitação e seleção de linha.
 * O widget precisa estar exibido (plataforma offscreen) para que o QTest acerte os filhos;
 * use `showExposed` antes da interação.
 */

#pragma once

#include <QAbstractButton>
#include <QAbstractSpinBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QString>
#include <QTableWidget>
#include <QTest>
#include <QWidget>

#include "AcceptanceSupport.h"

/// @brief Exibe o widget (offscreen) e espera a exposição, para o layout ser ativado.
inline void showExposed(QWidget& widget) {
    widget.show();
    QTest::qWaitForWindowExposed(&widget);
}

/// @brief Clica com o botão esquerdo no botão `objectName` de `root`.
inline void clickButton(QObject* root, const char* objectName) {
    QTest::mouseClick(require<QAbstractButton>(root, objectName), Qt::LeftButton);
}

/// @brief Limpa o campo de texto `objectName` e digita `text`.
inline void typeInto(QObject* root, const char* objectName, const QString& text) {
    auto* edit = require<QLineEdit>(root, objectName);
    edit->clear();
    QTest::keyClicks(edit, text);
}

/// @brief Limpa o campo de texto multilinha `objectName` e digita `text`.
inline void typeIntoPlain(QObject* root, const char* objectName, const QString& text) {
    auto* edit = require<QPlainTextEdit>(root, objectName);
    edit->clear();
    QTest::keyClicks(edit, text);
}

/// @brief Seleciona todo o conteúdo do campo numérico inteiro `objectName` e digita `value`.
inline void typeInteger(QObject* root, const char* objectName, int value) {
    auto* box = require<QAbstractSpinBox>(root, objectName);
    box->selectAll();
    QTest::keyClicks(box, QString::number(value));
}

/// @brief Seleciona todo o conteúdo do campo decimal `objectName` e digita `value`
///        no formato da localidade do próprio campo.
inline void typeDecimal(QObject* root, const char* objectName, double value) {
    auto* box = require<QDoubleSpinBox>(root, objectName);
    box->selectAll();
    QTest::keyClicks(box, box->locale().toString(value, 'f', box->decimals()));
}

/// @brief Clica na primeira célula da linha `row`, selecionando a linha como o usuário faria.
inline void clickRow(QTableWidget* table, int row) {
    REQUIRE(table->item(row, 0) != nullptr);
    QTest::mouseClick(table->viewport(), Qt::LeftButton, Qt::NoModifier,
                      table->visualItemRect(table->item(row, 0)).center());
}
