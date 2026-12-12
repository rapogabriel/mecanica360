/**
 * @file ScrollablePage.h
 * @brief Configura a rolagem e acompanha o foco nas páginas da interface.
 */
#pragma once

#include <QApplication>
#include <QScrollArea>

namespace mecanica360::gui {

/// @brief Transfere o conteúdo à área e revela o controle inteiro quando ele recebe foco.
inline QScrollArea* scrollablePage(QWidget* content, const QString& title) {
    auto* scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setAccessibleName(title);
    scroll->setWidget(content);
    QObject::connect(qApp, &QApplication::focusChanged, scroll, [scroll, content](QWidget*, QWidget* next) {
        if (next && content->isAncestorOf(next) && next->height() <= scroll->viewport()->height()) {
            const QPoint center = next->mapTo(content, next->rect().center());
            scroll->ensureVisible(center.x(), center.y(), next->width() / 2, next->height() / 2 + 6);
        }
    });
    return scroll;
}

}  // namespace mecanica360::gui
