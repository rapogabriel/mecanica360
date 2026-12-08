/**
 * @file SendBudgetScreen.cpp
 * @brief Implementação de gui::SendBudgetScreen.
 */

#include "gui/SendBudgetScreen.h"

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QStringList>
#include <QVBoxLayout>

#include "gui/ErrorPresenter.h"
#include "gui/NavigationMap.h"
#include "gui/OrderGateway.h"

namespace mecanica360::gui {

SendBudgetScreen::SendBudgetScreen(OrderGateway& gateway, ErrorPresenter& errors, QWidget* parent)
    : QWidget(parent), gateway_(gateway), errors_(errors) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(32, 28, 32, 24);
    root->setSpacing(14);

    auto* title = new QLabel(screenTitle(Screen::SendBudget), this);
    title->setObjectName(QStringLiteral("title"));
    root->addWidget(title);

    summary_ = new QLabel(this);
    summary_->setObjectName(QStringLiteral("orderSummary"));
    summary_->setWordWrap(true);
    root->addWidget(summary_);

    auto* form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignRight);
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);

    partsValue_ = new QDoubleSpinBox(this);
    partsValue_->setObjectName(QStringLiteral("partsValueEdit"));
    partsValue_->setRange(0.0, 10000000.0);
    partsValue_->setDecimals(2);
    partsValue_->setPrefix(QStringLiteral("R$ "));
    form->addRow(QStringLiteral("Valor das peças"), partsValue_);

    laborValue_ = new QDoubleSpinBox(this);
    laborValue_->setObjectName(QStringLiteral("laborValueEdit"));
    laborValue_->setRange(0.0, 10000000.0);
    laborValue_->setDecimals(2);
    laborValue_->setPrefix(QStringLiteral("R$ "));
    form->addRow(QStringLiteral("Valor da mão de obra"), laborValue_);

    deadline_ = new QSpinBox(this);
    deadline_->setObjectName(QStringLiteral("deadlineEdit"));
    deadline_->setRange(0, 3650);
    deadline_->setSuffix(QStringLiteral(" dias"));
    form->addRow(QStringLiteral("Prazo"), deadline_);

    total_ = new QLabel(this);
    total_->setObjectName(QStringLiteral("totalLabel"));
    form->addRow(QStringLiteral("Total"), total_);
    root->addLayout(form);
    root->addStretch(1);

    auto* actions = new QHBoxLayout();
    actions->addStretch(1);
    auto* backButton = new QPushButton(QStringLiteral("Voltar"), this);
    backButton->setObjectName(QStringLiteral("backButton"));
    auto* sendButton = new QPushButton(QStringLiteral("Enviar orçamento"), this);
    sendButton->setObjectName(QStringLiteral("sendButton"));
    sendButton->setProperty("primary", true);
    actions->addWidget(backButton);
    actions->addWidget(sendButton);
    root->addLayout(actions);

    connect(partsValue_, qOverload<double>(&QDoubleSpinBox::valueChanged), this,
            [this](double) { this->updateTotal(); });
    connect(laborValue_, qOverload<double>(&QDoubleSpinBox::valueChanged), this,
            [this](double) { this->updateTotal(); });
    connect(backButton, &QPushButton::clicked, this, [this]() { emit cancelled(); });
    connect(sendButton, &QPushButton::clicked, this, [this]() { this->submit(); });

    updateTotal();
}

void SendBudgetScreen::setUser(const User& user) {
    user_ = user;
}

void SendBudgetScreen::setOrder(const ServiceOrder& order) {
    orderId_ = order.id();

    QStringList partLines;
    for (const NecessaryPart& part : order.parts()) {
        partLines << QString::fromStdString(part.description()) + QStringLiteral(" × ") +
                         QString::number(part.quantity());
    }
    summary_->setText(
        QStringLiteral("OS #%1 · %2 · %3 (%4)\nDiagnóstico: %5\nPeças: %6")
            .arg(order.id())
            .arg(QString::fromStdString(order.vehicle().plate()),
                 QString::fromStdString(order.vehicle().model()))
            .arg(order.vehicle().year())
            .arg(QString::fromStdString(order.diagnosis()),
                 partLines.isEmpty() ? QStringLiteral("nenhuma informada")
                                     : partLines.join(QStringLiteral(", "))));

    partsValue_->setValue(0.0);
    laborValue_->setValue(order.labor());
    deadline_->setValue(order.deadline());
    updateTotal();
}

std::optional<int> SendBudgetScreen::orderId() const {
    return orderId_;
}

void SendBudgetScreen::updateTotal() {
    total_->setText(
        QStringLiteral("R$ %1").arg(partsValue_->value() + laborValue_->value(), 0, 'f', 2));
}

void SendBudgetScreen::submit() {
    if (!user_) {
        errors_.show(OrderError::AcessDenied);
        return;
    }
    if (!orderId_) {
        errors_.show(OrderError::ServiceOrderNotFound);
        return;
    }
    const Budget budget(partsValue_->value(), laborValue_->value(), deadline_->value());
    const auto result = gateway_.sendBudget(*user_, *orderId_, budget);
    if (!result) {
        errors_.show(result.error());
        return;
    }
    const int sentId = *orderId_;
    orderId_.reset();
    emit budgetSent(sentId);
}

}  // namespace mecanica360::gui
