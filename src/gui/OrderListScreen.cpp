/**
 * @file OrderListScreen.cpp
 * @brief Implementação de gui::OrderListScreen.
 */

#include "gui/OrderListScreen.h"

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

OrderListScreen::OrderListScreen(OrderGateway& gateway, ErrorPresenter& errors, QWidget* parent)
    : QWidget(parent), gateway_(gateway), errors_(errors) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(32, 28, 32, 24);
    root->setSpacing(14);

    auto* title = new QLabel(screenTitle(Screen::OrderList), this);
    title->setObjectName(QStringLiteral("title"));
    root->addWidget(title);

    table_ = new QTableWidget(0, 5, this);
    table_->setObjectName(QStringLiteral("ordersTable"));
    table_->setHorizontalHeaderLabels({QStringLiteral("OS"), QStringLiteral("Placa"),
                                       QStringLiteral("Modelo"), QStringLiteral("Estado"),
                                       QStringLiteral("Prazo (dias)")});
    table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    table_->verticalHeader()->setVisible(false);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    root->addWidget(table_, 1);

    emptyLabel_ = new QLabel(QStringLiteral("Nenhuma ordem de serviço encontrada."), this);
    emptyLabel_->setObjectName(QStringLiteral("emptyLabel"));
    root->addWidget(emptyLabel_);

    auto* actions = new QHBoxLayout();
    auto* refreshButton = new QPushButton(QStringLiteral("Atualizar lista"), this);
    refreshButton->setObjectName(QStringLiteral("refreshButton"));
    auto* detailButton = new QPushButton(QStringLiteral("Ver detalhes"), this);
    detailButton->setObjectName(QStringLiteral("detailButton"));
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

void OrderListScreen::setUser(const User& user) {
    user_ = user;
}

int OrderListScreen::orderCount() const {
    return static_cast<int>(orders_.size());
}

void OrderListScreen::refresh() {
    orders_.clear();
    table_->setRowCount(0);
    emptyLabel_->setVisible(true);
    if (!user_) {
        return;
    }
    auto result = gateway_.checkSO(*user_);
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
        table_->setItem(row, 3, new QTableWidgetItem(statusName(order.state())));
        table_->setItem(row, 4, new QTableWidgetItem(QString::number(order.deadline())));
    }
    emptyLabel_->setVisible(orders_.empty());
}

void OrderListScreen::openSelected() {
    const int row = table_->currentRow();
    if (row < 0 || row >= static_cast<int>(orders_.size())) {
        errors_.showInfo(QStringLiteral("Selecione uma ordem de serviço na lista."));
        return;
    }
    emit detailRequested(orders_[static_cast<std::size_t>(row)].id());
}

}  // namespace mecanica360::gui
