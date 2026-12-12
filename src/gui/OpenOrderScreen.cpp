/**
 * @file OpenOrderScreen.cpp
 * @brief Reúne veículo, diagnóstico, peças e prazo para abrir uma ordem pelo gateway.
 */

#include "gui/OpenOrderScreen.h"
#include "DeadlineInput.h"
#include "ScrollablePage.h"

#include <QDoubleSpinBox>
#include <QLocale>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>
#include <optional>

#include "gui/ErrorPresenter.h"
#include "gui/NavigationMap.h"
#include "gui/OrderGateway.h"

namespace mecanica360::gui {

/// @brief Configura os controles e conecta as ações da tela de abertura.
OpenOrderScreen::OpenOrderScreen(OrderGateway& gateway, ErrorPresenter& errors, QWidget* parent)
    : QWidget(parent), gateway_(gateway), errors_(errors) {
    auto* page = new QVBoxLayout(this);
    page->setContentsMargins(12, 8, 12, 10);
    auto* content = new QWidget;
    auto* root = new QVBoxLayout(content);
    root->setSizeConstraint(QLayout::SetMinimumSize);
    page->addWidget(scrollablePage(content, screenTitle(Screen::OpenOrder)), 1);
    root->setSpacing(14);

    auto* title = new QLabel(screenTitle(Screen::OpenOrder), this);
    title->setObjectName(QStringLiteral("title"));
    title->setWordWrap(true);
    auto* subtitle = new QLabel(
        QStringLiteral("Preencha os campos e inclua ao menos uma peça. "
                       "A ordem ficará aguardando orçamento."),
        this);
    subtitle->setObjectName(QStringLiteral("subtitle"));
    subtitle->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(subtitle);

    auto* form = new QFormLayout();
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->setLabelAlignment(Qt::AlignRight);
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);

    clientId_ = new QSpinBox(this);
    clientId_->setObjectName(QStringLiteral("clientIdEdit"));
    clientId_->setAccessibleDescription(QStringLiteral("Obrigatório. Informe um código positivo."));
    clientId_->setRange(0, 999999);
    form->addRow(QStringLiteral("Código do cliente"), clientId_);

    plate_ = new QLineEdit(this);
    plate_->setObjectName(QStringLiteral("plateEdit"));
    plate_->setPlaceholderText(QStringLiteral("ABC1D23"));
    form->addRow(QStringLiteral("Placa"), plate_);

    model_ = new QLineEdit(this);
    model_->setObjectName(QStringLiteral("modelEdit"));
    model_->setPlaceholderText(QStringLiteral("Ex.: Fiat Uno"));
    form->addRow(QStringLiteral("Modelo"), model_);

    year_ = new QSpinBox(this);
    year_->setObjectName(QStringLiteral("yearEdit"));
    year_->setRange(1900, 2100);
    year_->setValue(2020);
    form->addRow(QStringLiteral("Ano"), year_);

    diagnosis_ = new QPlainTextEdit(this);
    diagnosis_->setObjectName(QStringLiteral("diagnosisEdit"));
    diagnosis_->setPlaceholderText(QStringLiteral("Descreva o problema encontrado"));
    diagnosis_->setMinimumHeight(85);
    diagnosis_->setMaximumHeight(6 * diagnosis_->fontMetrics().lineSpacing() + 24);
    diagnosis_->setTabChangesFocus(true);
    form->addRow(QStringLiteral("Diagnóstico"), diagnosis_);

    labor_ = new QDoubleSpinBox(this);
    labor_->setObjectName(QStringLiteral("laborEdit"));
    labor_->setRange(0.0, 10000000.0);
    labor_->setDecimals(2);
    labor_->setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
    labor_->setGroupSeparatorShown(true);
    labor_->setKeyboardTracking(false);
    labor_->setSingleStep(10.0);
    labor_->setPrefix(QStringLiteral("R$ "));
    form->addRow(QStringLiteral("Mão de obra estimada"), labor_);

    deadline_ = new QSpinBox(this);
    deadline_->setObjectName(QStringLiteral("deadlineEdit"));
    deadline_->setRange(0, 3650);
    deadline_->setSuffix(QStringLiteral(" dias"));
    deadline_->setKeyboardTracking(false);
    auto* deadlineRow = new QHBoxLayout();
    auto* deadlineUnit = configureDeadline(deadline_, deadlineRow, this);
    form->addRow(QStringLiteral("Prazo estimado"), deadlineRow);
    root->addLayout(form);

    auto* partsTitle = new QLabel(QStringLiteral("Peças necessárias"), this);
    partsTitle->setObjectName(QStringLiteral("subtitle"));
    root->addWidget(partsTitle);

    parts_ = new QTableWidget(0, 2, this);
    parts_->setObjectName(QStringLiteral("partsTable"));
    parts_->setHorizontalHeaderLabels({QStringLiteral("Peça"), QStringLiteral("Quantidade")});
    parts_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    parts_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    parts_->verticalHeader()->setVisible(false);
    parts_->setSelectionBehavior(QAbstractItemView::SelectRows);
    parts_->setSelectionMode(QAbstractItemView::SingleSelection);
    parts_->setAccessibleName(partsTitle->text());
    partsTitle->setBuddy(parts_);
    parts_->setMinimumHeight(145);
    parts_->verticalHeader()->setDefaultSectionSize(44);
    parts_->setAlternatingRowColors(true);
    parts_->setEditTriggers(QAbstractItemView::DoubleClicked |
                            QAbstractItemView::EditKeyPressed |
                            QAbstractItemView::AnyKeyPressed);
    root->addWidget(parts_, 1);

    auto* partButtons = new QHBoxLayout();
    auto* addPart = new QPushButton(QStringLiteral("Adicionar peça"), this);
    addPart->setObjectName(QStringLiteral("addPartButton"));
    auto* removePart = new QPushButton(QStringLiteral("Remover peça"), this);
    removePart->setObjectName(QStringLiteral("removePartButton"));
    partButtons->addWidget(addPart);
    partButtons->addWidget(removePart);
    partButtons->addStretch(1);
    root->addLayout(partButtons);

    auto* actions = new QHBoxLayout();
    actions->addStretch(1);
    auto* clear = new QPushButton(QStringLiteral("Limpar"), this);
    clear->setObjectName(QStringLiteral("clearButton"));
    auto* submit = new QPushButton(QStringLiteral("Abrir ordem de serviço"), this);
    submit->setObjectName(QStringLiteral("submitButton"));
    submit->setProperty("primary", true);
    actions->addWidget(clear);
    actions->addWidget(submit);
    page->addLayout(actions);

    setTabOrder(clientId_, plate_);
    setTabOrder(plate_, model_);
    setTabOrder(model_, year_);
    setTabOrder(year_, diagnosis_);
    setTabOrder(diagnosis_, labor_);
    setTabOrder(labor_, deadline_);
    setTabOrder(deadline_, deadlineUnit);
    setTabOrder(deadlineUnit, addPart);
    setTabOrder(addPart, parts_);
    setTabOrder(parts_, removePart);
    setTabOrder(removePart, clear);
    setTabOrder(clear, submit);

    connect(addPart, &QPushButton::clicked, this, [this]() { addPartRow(); });
    connect(removePart, &QPushButton::clicked, this, [this]() { removeSelectedPart(); });
    connect(clear, &QPushButton::clicked, this, [this]() { clearForm(); });
    connect(submit, &QPushButton::clicked, this, [this]() { this->submit(); });
}

/// @brief Associa as próximas operações da tela à identidade da sessão atual.
void OpenOrderScreen::setUser(const User& user) {
    user_ = user;
}

/// @brief Acrescenta controles editáveis para descrição e quantidade da peça.
void OpenOrderScreen::addPartRow(const QString& description, int quantity) {
    const int row = parts_->rowCount();
    parts_->insertRow(row);
    parts_->setItem(row, 0, new QTableWidgetItem(description));
    auto* quantityEdit = new QSpinBox(parts_);
    quantityEdit->setAccessibleName(QStringLiteral("Quantidade da peça"));
    quantityEdit->setRange(0, 100000);
    quantityEdit->setValue(quantity);
    quantityEdit->setKeyboardTracking(false);
    parts_->setCellWidget(row, 1, quantityEdit);
    if (description.isEmpty()) {
        parts_->setCurrentCell(row, 0);
        parts_->editItem(parts_->item(row, 0));
    }
}

/// @brief Restringe a remoção à linha escolhida no formulário.
void OpenOrderScreen::removeSelectedPart() {
    const int row = parts_->currentRow();
    if (row >= 0) {
        parts_->removeRow(row);
    } else {
        errors_.showInfo(QStringLiteral("Selecione uma peça na tabela para remover."));
    }
}

/// @brief Restaura os campos de abertura para a próxima ordem ou sessão.
void OpenOrderScreen::clearForm() {
    clientId_->setValue(0);
    plate_->clear();
    model_->clear();
    year_->setValue(2020);
    diagnosis_->clear();
    parts_->setRowCount(0);
    labor_->setValue(0.0);
    deadline_->setValue(0);
    resetDeadlineUnit(this);
    clientId_->setFocus();
}

/// @brief Converte os controles e a tabela de peças em OpeningData com prazo em dias.
OpeningData OpenOrderScreen::collect() const {
    OpeningData data;
    data.clientId = clientId_->value();
    data.vehicle = Vehicle(plate_->text().trimmed().toStdString(),
                           model_->text().trimmed().toStdString(), year_->value());
    data.diagnosis = diagnosis_->toPlainText().trimmed().toStdString();
    for (int row = 0; row < parts_->rowCount(); ++row) {
        const QTableWidgetItem* item = parts_->item(row, 0);
        const QString description = item != nullptr ? item->text().trimmed() : QString();
        if (description.isEmpty()) {
            continue;
        }
        const auto* quantityEdit = qobject_cast<QSpinBox*>(parts_->cellWidget(row, 1));
        const int quantity = quantityEdit != nullptr ? quantityEdit->value() : 0;
        data.parts.emplace_back(description.toStdString(), quantity);
    }
    data.labor = labor_->value();
    data.deadline = deadlineInDays(deadline_, this);
    return data;
}

/// @brief Encaminha a abertura com o usuário atual e comunica o identificador apenas em caso de sucesso.
void OpenOrderScreen::submit() {
    if (!user_) {
        errors_.show(OrderError::AcessDenied);
        return;
    }
    const OpeningData data = collect();
    QWidget* missing = nullptr;
    if (data.clientId <= 0) {
        missing = clientId_;
    } else if (data.vehicle.plate().empty()) {
        missing = plate_;
    } else if (data.vehicle.model().empty()) {
        missing = model_;
    } else if (data.diagnosis.empty()) {
        missing = diagnosis_;
    }
    if (missing) {
        missing->setFocus();
        errors_.show(OrderError::InvalidData);
        return;
    }
    const auto result = gateway_.openSO(*user_, data);
    if (!result) {
        errors_.show(result.error());
        return;
    }
    clearForm();
    emit orderOpened(*result);
}

}  // namespace mecanica360::gui
