/**
 * @file RejectedOrdersScreen.cpp
 * @brief Exibe as recusas por falta de estoque e encaminha a seleção ao detalhe.
 */

#include "gui/RejectedOrdersScreen.h"

#include <utility>

#include <QAbstractItemView>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "gui/ErrorPresenter.h"
#include "gui/NavigationMap.h"
#include "gui/OrderFormat.h"
#include "gui/OrderGateway.h"

namespace mecanica360::gui {

/// @brief Configura os controles e conecta as ações da tela de recusas.
RejectedOrdersScreen::RejectedOrdersScreen(OrderGateway& gateway, ErrorPresenter& errors,
                                           QWidget* parent)
    : QWidget(parent), gateway_(gateway), errors_(errors) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 14);
    root->setSpacing(14);

    auto* title = new QLabel(screenTitle(Screen::RejectedOrders), this);
    title->setObjectName(QStringLiteral("title"));
    title->setWordWrap(true);
    root->addWidget(title);

    table_ = new QTableWidget(0, 5, this);
    table_->setObjectName(QStringLiteral("rejectedTable"));
    table_->setHorizontalHeaderLabels({QStringLiteral("OS"), QStringLiteral("Placa"),
                                       QStringLiteral("Modelo"), QStringLiteral("Diagnóstico"),
                                       QStringLiteral("Mecânico (código)")});
    auto* header = table_->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setSectionResizeMode(2, QHeaderView::Interactive);
    header->resizeSection(2, 145);
    header->setSectionResizeMode(3, QHeaderView::Interactive);
    header->resizeSection(3, 260);
    header->setMinimumSectionSize(55);
    table_->verticalHeader()->setDefaultSectionSize(44);
    table_->setAccessibleName(title->text());
    table_->setMinimumHeight(144);
    table_->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    table_->setAlternatingRowColors(true);
    table_->setWordWrap(true);
    table_->verticalHeader()->setVisible(false);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    root->addWidget(table_, 1);

    emptyLabel_ = new QLabel(QStringLiteral("Nenhuma ordem recusada por falta de estoque."), this);
    emptyLabel_->setObjectName(QStringLiteral("emptyLabel"));
    emptyLabel_->setWordWrap(true);
    root->addWidget(emptyLabel_);

    auto* actions = new QHBoxLayout();
    auto* refreshButton = new QPushButton(QStringLiteral("Atualizar lista"), this);
    refreshButton->setObjectName(QStringLiteral("rejectedRefreshButton"));
    auto* detailButton = new QPushButton(QStringLiteral("Ver detalhes"), this);
    detailButton->setObjectName(QStringLiteral("rejectedDetailButton"));
    detailButton->setProperty("primary", true);
    actions->addWidget(refreshButton);
    actions->addStretch(1);
    actions->addWidget(detailButton);
    root->addLayout(actions);

    connect(refreshButton, &QPushButton::clicked, this, [this]() { this->refresh(); });
    connect(detailButton, &QPushButton::clicked, this, [this]() { this->openSelected(); });
    connect(table_, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { this->openSelected(); });
}

/// @brief Associa as próximas operações da tela à identidade da sessão atual.
void RejectedOrdersScreen::setUser(const User& user) {
    user_ = user;
}

int RejectedOrdersScreen::orderCount() const {
    return static_cast<int>(orders_.size());
}

/// @brief Solicita ao serviço a relação de recusas acessível na sessão.
void RejectedOrdersScreen::refresh() {
    orders_.clear();
    table_->setRowCount(0);
    emptyLabel_->setVisible(true);
    if (!user_) {
        return;
    }
    auto result = gateway_.listRejectedDueLackOfStock(*user_);
    if (!result) {
        errors_.show(result.error());
        return;
    }
    orders_ = std::move(*result);
    for (const ServiceOrder& order : orders_) {
        const int row = table_->rowCount();
        table_->insertRow(row);
        table_->setItem(row, 0, new QTableWidgetItem(QString::number(order.id())));
        table_->setItem(row, 1,
                        new QTableWidgetItem(QString::fromStdString(order.vehicle().plate())));
        table_->setItem(row, 2,
                        new QTableWidgetItem(QString::fromStdString(order.vehicle().model())));
        table_->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(order.diagnosis())));
        table_->setItem(row, 4, new QTableWidgetItem(QString::number(order.mechanicId())));
    }
    for (int row = 0; row < table_->rowCount(); ++row) {
        for (int col = 0; col < table_->columnCount(); ++col) {
            auto* item = table_->item(row, col);
            if (item != nullptr) {
                item->setToolTip(item->text());
                if (col == 0 || col == 4) {
                    item->setTextAlignment(Qt::AlignCenter);
                }
            }
        }
    }
    emptyLabel_->setVisible(orders_.empty());
}

/// @brief Encaminha a chave selecionada ao detalhe mantendo a origem nas recusas.
void RejectedOrdersScreen::openSelected() {
    const int row = table_->currentRow();
    if (row < 0 || row >= static_cast<int>(orders_.size())) {
        errors_.showInfo(QStringLiteral("Selecione uma ordem de serviço na lista."));
        return;
    }
    emit detailRequested(orders_[static_cast<std::size_t>(row)].id());
}

}  // namespace mecanica360::gui
