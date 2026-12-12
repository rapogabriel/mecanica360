/**
 * @file OrderDetailScreen.cpp
 * @brief Consulta e exibe a ordem, o orçamento disponível e o histórico de transições.
 */

#include "gui/OrderDetailScreen.h"

#include <QAbstractItemView>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QStringList>
#include <QTableWidget>
#include <QVBoxLayout>

#include "gui/ErrorPresenter.h"
#include "gui/NavigationMap.h"
#include "gui/OrderFormat.h"
#include "gui/OrderGateway.h"

namespace mecanica360::gui {

/// @brief Configura os controles e conecta as ações da tela de detalhe.
OrderDetailScreen::OrderDetailScreen(OrderGateway& gateway, ErrorPresenter& errors, QWidget* parent)
    : QWidget(parent), gateway_(gateway), errors_(errors) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 14);
    root->setSpacing(14);

    auto* title = new QLabel(screenTitle(Screen::OrderDetail), this);
    title->setObjectName(QStringLiteral("title"));
    title->setWordWrap(true);
    root->addWidget(title);

    text_ = new QLabel(this);
    text_->setObjectName(QStringLiteral("detailText"));
    text_->setTextFormat(Qt::PlainText);
    text_->setWordWrap(true);
    text_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    root->addWidget(text_);

    auto* historyTitle = new QLabel(QStringLiteral("Histórico de estados"), this);
    historyTitle->setObjectName(QStringLiteral("subtitle"));
    root->addWidget(historyTitle);

    history_ = new QTableWidget(0, 4, this);
    history_->setObjectName(QStringLiteral("historyTable"));
    history_->setHorizontalHeaderLabels({QStringLiteral("Data e hora"), QStringLiteral("De"),
                                         QStringLiteral("Para"),
                                         QStringLiteral("Responsável (código)")});
    history_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    history_->setAccessibleName(historyTitle->text());
    history_->setMinimumHeight(156);
    history_->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    history_->verticalHeader()->setDefaultSectionSize(48);
    history_->setAlternatingRowColors(true);
    history_->setWordWrap(true);
    history_->verticalHeader()->setVisible(false);
    history_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    history_->setSelectionMode(QAbstractItemView::NoSelection);
    root->addWidget(history_, 1);

    auto* actions = new QHBoxLayout();
    actions->addStretch(1);
    auto* backButton = new QPushButton(QStringLiteral("Voltar"), this);
    backButton->setObjectName(QStringLiteral("detailBackButton"));
    actions->addWidget(backButton);
    root->addLayout(actions);

    connect(backButton, &QPushButton::clicked, this, [this]() { emit backRequested(); });
}

/// @brief Associa as próximas operações da tela à identidade da sessão atual.
void OrderDetailScreen::setUser(const User& user) {
    user_ = user;
}

std::optional<int> OrderDetailScreen::orderId() const {
    return orderId_;
}

/// @brief Consulta a ordem pelo identificador com as permissões da sessão.
void OrderDetailScreen::showOrder(int orderId) {
    orderId_.reset();
    if (!user_) {
        errors_.show(OrderError::AcessDenied);
        return;
    }
    const auto result = gateway_.checkSOById(*user_, orderId);
    if (!result) {
        text_->clear();
        history_->setRowCount(0);
        errors_.show(result.error());
        return;
    }
    display(*result);
    orderId_ = result->id();
}

/// @brief Apresenta dados da abertura, orçamento quando presente e sequência de eventos.
void OrderDetailScreen::display(const ServiceOrder& order) {
    QStringList partLines;
    for (const NecessaryPart& part : order.parts()) {
        partLines << QString::fromStdString(part.description()) + QStringLiteral(" × ") +
                         QString::number(part.quantity());
    }

    QStringList lines;
    lines << QStringLiteral("OS #%1").arg(order.id());
    lines << QStringLiteral("Estado: %1").arg(statusName(order.state()));
    lines << QStringLiteral("Cliente (código): %1 · Mecânico (código): %2")
                 .arg(order.clientId())
                 .arg(order.mechanicId());
    lines << QStringLiteral("Veículo: %1 · %2 (%3)")
                 .arg(QString::fromStdString(order.vehicle().plate()),
                      QString::fromStdString(order.vehicle().model()))
                 .arg(order.vehicle().year());
    lines << QStringLiteral("Diagnóstico: %1").arg(QString::fromStdString(order.diagnosis()));
    lines << QStringLiteral("Peças: %1")
                 .arg(partLines.isEmpty() ? QStringLiteral("nenhuma informada")
                                          : partLines.join(QStringLiteral(", ")));
    lines << QStringLiteral("Estimativa do mecânico: mão de obra %1 · prazo %2 dias")
                 .arg(formatMoney(order.labor()))
                 .arg(order.deadline());

    const std::optional<Budget> budget = order.budget();
    if (budget) {
        lines << QStringLiteral("Orçamento: peças %1 · mão de obra %2 · total %3 · prazo %4 dias")
                     .arg(formatMoney(budget->partsValue()), formatMoney(budget->laborValue()))
                     .arg(formatMoney(budget->total()))
                     .arg(budget->deadline());
    } else {
        lines << QStringLiteral("Orçamento: ainda não enviado");
    }
    if (order.history().empty()) {
        lines << QStringLiteral("Nenhuma mudança de estado registrada.");
    }
    text_->setText(lines.join(QStringLiteral("\n\n")));

    history_->setRowCount(0);
    for (const StatusHistory& entry : order.history()) {
        const int row = history_->rowCount();
        history_->insertRow(row);
        history_->setItem(row, 0, new QTableWidgetItem(formatInstant(entry.instant())));
        history_->setItem(row, 1, new QTableWidgetItem(statusName(entry.previousState())));
        history_->setItem(row, 2, new QTableWidgetItem(statusName(entry.newState())));
        history_->setItem(row, 3, new QTableWidgetItem(QString::number(entry.responsibleId())));
    }
}

}  // namespace mecanica360::gui
