/**
 * @file SendBudgetScreen.cpp
 * @brief Calcula a prévia do total e envia custos e prazo da ordem selecionada.
 */

#include "gui/SendBudgetScreen.h"
#include "DeadlineInput.h"

#include <QDoubleSpinBox>
#include <QLocale>
#include "gui/OrderFormat.h"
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

/// @brief Configura os controles e conecta as ações da tela de orçamento.
SendBudgetScreen::SendBudgetScreen(OrderGateway& gateway, ErrorPresenter& errors, QWidget* parent)
    : QWidget(parent), gateway_(gateway), errors_(errors) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 14);
    root->setSpacing(14);

    auto* title = new QLabel(screenTitle(Screen::SendBudget), this);
    title->setObjectName(QStringLiteral("title"));
    title->setWordWrap(true);
    root->addWidget(title);

    summary_ = new QLabel(this);
    summary_->setObjectName(QStringLiteral("orderSummary"));
    summary_->setTextFormat(Qt::PlainText);
    summary_->setWordWrap(true);
    root->addWidget(summary_);

    auto* form = new QFormLayout();
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->setLabelAlignment(Qt::AlignRight);
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);

    partsValue_ = new QDoubleSpinBox(this);
    partsValue_->setObjectName(QStringLiteral("partsValueEdit"));
    partsValue_->setRange(0.0, 10000000.0);
    partsValue_->setDecimals(2);
    partsValue_->setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
    partsValue_->setGroupSeparatorShown(true);
    partsValue_->setSingleStep(10.0);
    partsValue_->setPrefix(QStringLiteral("R$ "));
    form->addRow(QStringLiteral("Valor das peças"), partsValue_);

    laborValue_ = new QDoubleSpinBox(this);
    laborValue_->setObjectName(QStringLiteral("laborValueEdit"));
    laborValue_->setRange(0.0, 10000000.0);
    laborValue_->setDecimals(2);
    laborValue_->setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
    laborValue_->setGroupSeparatorShown(true);
    laborValue_->setSingleStep(10.0);
    laborValue_->setPrefix(QStringLiteral("R$ "));
    form->addRow(QStringLiteral("Valor da mão de obra"), laborValue_);

    deadline_ = new QSpinBox(this);
    deadline_->setObjectName(QStringLiteral("deadlineEdit"));
    deadline_->setRange(0, 3650);
    deadline_->setSuffix(QStringLiteral(" dias"));
    deadline_->setKeyboardTracking(false);
    auto* deadlineRow = new QHBoxLayout();
    auto* deadlineUnit = configureDeadline(deadline_, deadlineRow, this);
    form->addRow(QStringLiteral("Prazo"), deadlineRow);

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

    setTabOrder(partsValue_, laborValue_);
    setTabOrder(laborValue_, deadline_);
    setTabOrder(deadline_, deadlineUnit);
    setTabOrder(deadlineUnit, backButton);
    setTabOrder(backButton, sendButton);

    connect(partsValue_, qOverload<double>(&QDoubleSpinBox::valueChanged), this,
            [this](double) { this->updateTotal(); });
    connect(laborValue_, qOverload<double>(&QDoubleSpinBox::valueChanged), this,
            [this](double) { this->updateTotal(); });
    connect(backButton, &QPushButton::clicked, this, [this]() { emit cancelled(); });
    connect(sendButton, &QPushButton::clicked, this, [this]() { this->submit(); });

    updateTotal();
}

/// @brief Associa as próximas operações da tela à identidade da sessão atual.
void SendBudgetScreen::setUser(const User& user) {
    user_ = user;
}

/// @brief Preenche o resumo e recupera mão de obra e prazo da ordem selecionada.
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
    resetDeadlineUnit(this);
    deadline_->setValue(order.deadline());
    updateTotal();
}

std::optional<int> SendBudgetScreen::orderId() const {
    return orderId_;
}

/// @brief Atualiza a prévia monetária sem enviar o orçamento.
void SendBudgetScreen::updateTotal() {
    total_->setText(
        formatMoney(partsValue_->value() + laborValue_->value()));
}

/// @brief Exige sessão e ordem antes de enviar e só libera a seleção após sucesso.
void SendBudgetScreen::submit() {
    if (!user_) {
        errors_.show(OrderError::AcessDenied);
        return;
    }
    if (!orderId_) {
        errors_.show(OrderError::ServiceOrderNotFound);
        return;
    }
    const Budget budget(partsValue_->value(), laborValue_->value(),
                        deadlineInDays(deadline_, this));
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
