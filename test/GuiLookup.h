/**
 * @file GuiLookup.h
 * @brief Localiza controles Qt e verifica células antes da leitura pelas suítes gráficas.
 */

#pragma once

#include <catch2/catch_test_macros.hpp>
#include <QTableWidget>

/**
 * @brief Localiza um filho pelo nome do objeto e falha o teste (sem travar) se não existir.
 *
 * É chamada em quase todos os cenários; o grafo de chamadores (acima de `DOT_GRAPH_MAX_NODES`)
 * não agrega informação e por isso é omitido.
 *
 * @hidecallergraph
 */
template <typename T>
T* require(QObject* root, const char* objectName) {
    T* child = root->findChild<T*>(QString::fromLatin1(objectName));
    REQUIRE(child != nullptr);
    return child;
}

/// @brief Texto da célula (linha, coluna) da tabela; falha o teste se a célula não existir.
inline QString cellText(const QTableWidget* table, int row, int column) {
    const QTableWidgetItem* item = table->item(row, column);
    REQUIRE(item != nullptr);
    return item->text();
}
