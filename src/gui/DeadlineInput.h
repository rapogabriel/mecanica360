/**
 * @file DeadlineInput.h
 * @brief Converte unidades de prazo da interface em dias para o registro da ordem.
 */

#pragma once

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QSpinBox>
#include <QWidget>

namespace mecanica360::gui {

/// @brief Liga quantidade e unidade à prévia em dias e ajusta os limites quando a unidade muda.
/// @param amount Campo numérico do prazo.
/// @param layout Linha que recebe os controles.
/// @param parent Proprietário Qt dos controles auxiliares.
/// @return Seletor inicializado em dias.
inline QComboBox* configureDeadline(
    QSpinBox* amount, QHBoxLayout* layout, QWidget* parent) {

    amount->setAccessibleName(QStringLiteral("Prazo"));
    amount->setSuffix(QString());
    amount->setKeyboardTracking(true);

    auto* unit = new QComboBox(parent);
    unit->setObjectName(QStringLiteral("deadlineUnit"));
    unit->setAccessibleName(QStringLiteral("Unidade do prazo"));
    unit->addItem(QStringLiteral("Horas"), 0);
    unit->addItem(QStringLiteral("Dias"), 1);
    unit->addItem(QStringLiteral("Semanas"), 7);
    unit->addItem(QStringLiteral("Meses"), 30);
    unit->addItem(QStringLiteral("Anos"), 365);
    unit->setCurrentIndex(1);

    auto* preview = new QLabel(parent);
    preview->setObjectName(QStringLiteral("hint"));
    preview->setWordWrap(true);

    const auto update = [amount, unit, preview]() {
        const int factor = unit->currentData().toInt();
        const int maximum = factor == 0
            ? 3650 * 24 : 3650 / factor;

        amount->setMaximum(maximum);

        const int days = factor == 0
            ? (amount->value() + 23) / 24
            : amount->value() * factor;

        preview->setText(
            QStringLiteral("%1 dias no registro").arg(days));
    };

    QObject::connect(unit, &QComboBox::currentIndexChanged,
                     parent, [update](int) { update(); });

    QObject::connect(amount, &QSpinBox::valueChanged,
                     parent, [update](int) { update(); });

    layout->setSpacing(8);
    layout->addWidget(amount, 1);
    layout->addWidget(unit, 1);
    layout->addWidget(preview, 1);

    update();
    return unit;
}

/// @brief Converte o prazo, arredondando horas para cima e assumindo dias sem seletor.
inline int deadlineInDays(QSpinBox* amount, const QWidget* parent) {
    const auto* unit =
        parent->findChild<QComboBox*>(QStringLiteral("deadlineUnit"));

    const int factor = unit ? unit->currentData().toInt() : 1;

    return factor == 0
        ? (amount->value() + 23) / 24
        : amount->value() * factor;
}

/// @brief Restaura a unidade dos prazos armazenados ao reutilizar o formulário.
inline void resetDeadlineUnit(QWidget* parent) {
    auto* unit =
        parent->findChild<QComboBox*>(QStringLiteral("deadlineUnit"));

    if (unit) {
        unit->setCurrentIndex(1);
    }
}

}  // namespace mecanica360::gui
