/**
 * @file PendingOrdersScreen.cpp
 * @brief Encaminha uma pendência para orçamento ou solicita confirmação de recusa.
 */

#include "gui/PendingOrdersScreen.h"

#include <utility>

#include <QAbstractItemView>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QAbstractButton>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "gui/ErrorPresenter.h"
#include "gui/NavigationMap.h"
#include "gui/OrderGateway.h"

namespace mecanica360::gui {

/// @brief Configura os controles e conecta as ações da tela de pendências.
PendingOrdersScreen::PendingOrdersScreen(OrderGateway& gateway, ErrorPresenter& errors,
                                         QWidget* parent)
    : QWidget(parent), gateway_(gateway), errors_(errors) {
    confirm_ = [this](const QString& question) {
        QMessageBox dialog(QMessageBox::Warning,
                           QStringLiteral("Confirmar recusa"),
                           question,
                           QMessageBox::Yes | QMessageBox::No,
                           this);
        dialog.button(QMessageBox::Yes)->setText(QStringLiteral("Confirmar recusa"));
        dialog.button(QMessageBox::No)->setText(QStringLiteral("Cancelar"));
        dialog.button(QMessageBox::Yes)->setObjectName(QStringLiteral("dangerButton"));
        dialog.setDefaultButton(QMessageBox::No);
        dialog.setEscapeButton(QMessageBox::No);
        return dialog.exec() ==
               QMessageBox::Yes;
    };

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 14);
    root->setSpacing(14);

    auto* title = new QLabel(screenTitle(Screen::PendingOrders), this);
    title->setObjectName(QStringLiteral("title"));
    auto* subtitle = new QLabel(
        QStringLiteral("Selecione uma ordem para enviar o orçamento ou recusá-la por falta de estoque."),
        this);
    subtitle->setObjectName(QStringLiteral("subtitle"));
    subtitle->setWordWrap(true);
    title->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(subtitle);

    table_ = new QTableWidget(0, 5, this);
    table_->setObjectName(QStringLiteral("ordersTable"));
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

    emptyLabel_ = new QLabel(QStringLiteral("Nenhuma ordem pendente de orçamento."), this);
    emptyLabel_->setObjectName(QStringLiteral("emptyLabel"));
    emptyLabel_->setWordWrap(true);
    root->addWidget(emptyLabel_);

    auto* actions = new QHBoxLayout();
    auto* refreshButton = new QPushButton(QStringLiteral("Atualizar lista"), this);
    refreshButton->setObjectName(QStringLiteral("refreshButton"));
    auto* rejectButton = new QPushButton(QStringLiteral("Recusar por falta de estoque"), this);
    rejectButton->setObjectName(QStringLiteral("rejectButton"));
    rejectButton->setProperty("danger", true);
    auto* budgetButton = new QPushButton(QStringLiteral("Enviar orçamento"), this);
    budgetButton->setObjectName(QStringLiteral("budgetButton"));
    budgetButton->setProperty("primary", true);
    root->insertWidget(2, refreshButton, 0, Qt::AlignLeft);
    actions->addStretch(1);
    actions->addWidget(rejectButton);
    actions->addWidget(budgetButton);
    root->addLayout(actions);

    connect(refreshButton, &QPushButton::clicked, this, [this]() { this->refresh(); });
    connect(rejectButton, &QPushButton::clicked, this, [this]() { this->rejectSelected(); });
    connect(budgetButton, &QPushButton::clicked, this, [this]() { this->requestBudget(); });
}

/// @brief Associa as próximas operações da tela à identidade da sessão atual.
void PendingOrdersScreen::setUser(const User& user) {
    user_ = user;
}

/// @brief Permite fornecer a decisão de confirmação da recusa.
void PendingOrdersScreen::setConfirmation(std::function<bool(const QString&)> confirm) {
    confirm_ = std::move(confirm);
}

int PendingOrdersScreen::orderCount() const {
    return static_cast<int>(orders_.size());
}

/// @brief Consulta novamente a fila de ordens que ainda aguardam orçamento.
void PendingOrdersScreen::refresh() {
    orders_.clear();
    table_->setRowCount(0);
    emptyLabel_->setVisible(true);
    if (!user_) {
        return;
    }
    auto result = gateway_.searchNewSO(*user_);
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

/// @brief Verifica se a linha atual corresponde a uma ordem carregada.
std::optional<int> PendingOrdersScreen::selectedIndex() const {
    const int row = table_->currentRow();
    if (row < 0 || row >= static_cast<int>(orders_.size())) {
        return std::nullopt;
    }
    return row;
}

/// @brief Encaminha a ordem selecionada ao formulário de orçamento.
void PendingOrdersScreen::requestBudget() {
    const auto index = selectedIndex();
    if (!index) {
        errors_.showInfo(QStringLiteral("Selecione uma ordem de serviço na lista."));
        return;
    }
    emit budgetRequested(orders_[static_cast<std::size_t>(*index)]);
}

/// @brief Condiciona a recusa à seleção de uma ordem e à confirmação do usuário.
void PendingOrdersScreen::rejectSelected() {
    const auto index = selectedIndex();
    if (!index) {
        errors_.showInfo(QStringLiteral("Selecione uma ordem de serviço na lista."));
        return;
    }
    if (!user_) {
        errors_.show(OrderError::AcessDenied);
        return;
    }
    const int orderId = orders_[static_cast<std::size_t>(*index)].id();
    const QString question =
        QStringLiteral("Recusar a OS #%1 por falta de estoque? A ação não pode ser desfeita.")
            .arg(orderId);
    if (!confirm_(question)) {
        return;
    }
    const auto result = gateway_.rejectDueLackOfStock(*user_, orderId);
    if (!result) {
        errors_.show(result.error());
        refresh();  // a OS pode ter mudado de estado: evita manter uma linha obsoleta
        return;
    }
    emit orderRejected(orderId);
    refresh();
}

}  // namespace mecanica360::gui
