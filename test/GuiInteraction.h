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
#include <QChar>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QString>
#include <QTableWidget>
#include <QTest>
#include <QWidget>

#include <catch2/catch_test_macros.hpp>

#include "GuiLookup.h"

/// @brief Exibe o widget (offscreen) e espera a exposição, para o layout ser ativado.
inline void showExposed(QWidget& widget) {
    widget.show();
    REQUIRE(QTest::qWaitForWindowExposed(&widget));
}

/// @brief Digita `text` no widget, caractere a caractere, como o usuário faria.
///
/// `QTest::keyClicks(QWidget*, QString)` converte cada caractere com `toLatin1()` e aborta
/// (`ASSERT` em `qasciikey.cpp`) diante de caracteres não ASCII, como "í" ou "ç". Por isso o
/// trecho ASCII segue por `QTest::keyClicks` e cada caractere não ASCII é enviado como evento
/// de tecla com o próprio texto (`QTest::sendKeyEvent`).
inline void typeText(QWidget* widget, const QString& text) {
    QString ascii;
    const auto flushAscii = [&]() {
        if (!ascii.isEmpty()) {
            QTest::keyClicks(widget, ascii);
            ascii.clear();
        }
    };
    for (const QChar character : text) {
        if (character.unicode() < 0x80) {
            ascii += character;
        } else {
            flushAscii();
            QTest::sendKeyEvent(QTest::Click, widget, Qt::Key_unknown, QString(character),
                                Qt::NoModifier);
        }
    }
    flushAscii();
}

/// @brief Clica com o botão esquerdo no botão `objectName` de `root`.
inline void clickButton(QObject* root, const char* objectName) {
    QTest::mouseClick(require<QAbstractButton>(root, objectName), Qt::LeftButton);
}

/// @brief Limpa o campo de texto `objectName` e digita `text`.
inline void typeInto(QObject* root, const char* objectName, const QString& text) {
    auto* edit = require<QLineEdit>(root, objectName);
    edit->clear();
    typeText(edit, text);
}

/// @brief Limpa o campo de texto multilinha `objectName` e digita `text`.
inline void typeIntoPlain(QObject* root, const char* objectName, const QString& text) {
    auto* edit = require<QPlainTextEdit>(root, objectName);
    edit->clear();
    typeText(edit, text);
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
    box->interpretText();
    REQUIRE(box->value() == value);
}

/// @brief Clica na primeira célula da linha `row`, selecionando a linha como o usuário faria.
inline void clickRow(QTableWidget* table, int row) {
    REQUIRE(table->item(row, 0) != nullptr);
    QTest::mouseClick(table->viewport(), Qt::LeftButton, Qt::NoModifier,
                      table->visualItemRect(table->item(row, 0)).center());
}
