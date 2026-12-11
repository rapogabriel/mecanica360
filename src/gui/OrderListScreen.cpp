/**
 * @file OrderListScreen.cpp
 * @brief Implementação de gui::OrderListScreen.
 */

#include "gui/OrderListScreen.h"

#include <utility>
#include <QColor>

#include <QAbstractItemView>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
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

    auto* searchRow = new QHBoxLayout();
    auto* searchLabel = new QLabel(QStringLiteral("Número da OS"), this);
    searchLabel->setObjectName(QStringLiteral("searchLabel"));
    searchEdit_ = new QLineEdit(this);
    searchEdit_->setObjectName(QStringLiteral("searchEdit"));
    searchEdit_->setPlaceholderText(QStringLiteral("Ex.: 12"));
    searchEdit_->setClearButtonEnabled(true);
    searchEdit_->setMaximumWidth(220);
    auto* searchButton = new QPushButton(QStringLiteral("Buscar OS"), this);
    searchButton->setObjectName(QStringLiteral("searchButton"));
    searchRow->addWidget(searchLabel);
    searchRow->addWidget(searchEdit_);
    searchRow->addWidget(searchButton);
    searchRow->addStretch(1);
    root->addLayout(searchRow);

    table_ = new QTableWidget(0, 5, this);
    table_->setObjectName(QStringLiteral("ordersTable"));
    table_->setHorizontalHeaderLabels({QStringLiteral("OS"), QStringLiteral("Placa"),
                                       QStringLiteral("Modelo"), QStringLiteral("Estado"),
                                       QStringLiteral("Prazo (dias)")});
    auto* header = table_->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setSectionResizeMode(2, QHeaderView::Interactive);
    header->resizeSection(2, 145);
    header->setSectionResizeMode(3, QHeaderView::Stretch);
    header->setMinimumSectionSize(55);
    table_->verticalHeader()->setDefaultSectionSize(44);
    table_->setAlternatingRowColors(true);
    table_->setWordWrap(true);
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
    connect(searchButton, &QPushButton::clicked, this, [this]() { this->searchById(); });
    connect(searchEdit_, &QLineEdit::returnPressed, this, [this]() { this->searchById(); });
    connect(table_, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { this->openSelected(); });
}

void OrderListScreen::setUser(const User& user) {
    user_ = user;
}

void OrderListScreen::clearSearch() {
    searchEdit_->clear();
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
        auto* stateItem = new QTableWidgetItem(statusName(order.state()));

        switch (order.state()) {
            case OrderStatus::PendingBudget:
                stateItem->setForeground(QColor("#E9A23B"));
                break;
            case OrderStatus::PendingAcceptance:
                stateItem->setForeground(QColor("#60A5FA"));
                break;
            case OrderStatus::RejectedLackOfStock:
                stateItem->setForeground(QColor("#FF6B6F"));
                break;
        }

        table_->setItem(row, 3, stateItem);
        table_->setItem(row, 4, new QTableWidgetItem(QString::number(order.deadline())));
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

void OrderListScreen::openSelected() {
    const int row = table_->currentRow();
    if (row < 0 || row >= static_cast<int>(orders_.size())) {
        errors_.showInfo(QStringLiteral("Selecione uma ordem de serviço na lista."));
        return;
    }
    emit detailRequested(orders_[static_cast<std::size_t>(row)].id());
}

void OrderListScreen::searchById() {
    const QString text = searchEdit_->text().trimmed();
    bool digitsOnly = !text.isEmpty();
    for (const QChar ch : text) {
        if (ch.unicode() < u'0' || ch.unicode() > u'9') {
            digitsOnly = false;
            break;
        }
    }
    bool converted = false;
    const int orderId = digitsOnly ? text.toInt(&converted) : 0;
    if (!converted || orderId <= 0) {
        // Vazio, não numérico, zero ou fora do intervalo: nem chega ao serviço.
        errors_.show(OrderError::InvalidData);
        searchEdit_->setFocus();
        return;
    }
    if (!user_) {
        errors_.show(OrderError::AcessDenied);
        return;
    }
    const auto found = gateway_.checkSOById(*user_, orderId);
    if (!found) {
        // Permanece na lista, sem linha selecionada, para não sugerir uma OS que não foi achada.
        table_->clearSelection();
        table_->setCurrentCell(-1, -1);
        errors_.show(found.error());
        return;
    }
    emit detailRequested(found->id());
}

}  // namespace mecanica360::gui
