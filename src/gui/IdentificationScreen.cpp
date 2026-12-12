/**
 * @file IdentificationScreen.cpp
 * @brief Valida o nome e entrega o usuário identificado com seu perfil à navegação.
 */

#include "gui/IdentificationScreen.h"

#include <QComboBox>
#include <QLabel>
#include <QPixmap>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "Types.h"
#include "gui/NavigationMap.h"

namespace mecanica360::gui {

/// @brief Configura os controles e conecta as ações da tela de identificação.
IdentificationScreen::IdentificationScreen(QWidget* parent) : QWidget(parent) {
    auto* outer = new QVBoxLayout(this);
    outer->addStretch(1);

    auto* box = new QWidget(this);
    box->setObjectName(QStringLiteral("loginCard"));
    box->setMaximumWidth(440);
    auto* form = new QVBoxLayout(box);
    form->setContentsMargins(30, 26, 30, 30);
    form->setSpacing(10);

    auto* title = new QLabel(QStringLiteral("Identificação do usuário"), box);
    title->setObjectName(QStringLiteral("title"));
    auto* subtitle = new QLabel(QStringLiteral("Escolha o usuário e o perfil para continuar."), box);
    subtitle->setObjectName(QStringLiteral("subtitle"));

    idEdit_ = new QSpinBox(box);
    idEdit_->setObjectName(QStringLiteral("idEdit"));
    idEdit_->setRange(1, 999999);

    nameEdit_ = new QLineEdit(box);
    nameEdit_->setObjectName(QStringLiteral("nameEdit"));
    nameEdit_->setPlaceholderText(QStringLiteral("Nome do usuário"));

    roleCombo_ = new QComboBox(box);
    roleCombo_->setObjectName(QStringLiteral("roleCombo"));
    for (Role role : {Role::Mechanic, Role::Stockroom, Role::Customer, Role::Manager}) {
        roleCombo_->addItem(roleName(role), static_cast<int>(role));
    }

    error_ = new QLabel(box);
    error_->setObjectName(QStringLiteral("formError"));
    error_->hide();

    confirmButton_ = new QPushButton(QStringLiteral("Entrar"), box);
    confirmButton_->setObjectName(QStringLiteral("confirmButton"));
    confirmButton_->setProperty("primary", true);
    confirmButton_->setDefault(true);

    auto addHint = [&](const QString& text, QWidget* field) {
        field->setAccessibleName(text);
        auto* hint = new QLabel(text, box);
        hint->setObjectName(QStringLiteral("hint"));
        hint->setBuddy(field);
        form->addWidget(hint);
    };

    auto* logo = new QLabel(box);
    logo->setObjectName(QStringLiteral("logo"));
    logo->setAlignment(Qt::AlignCenter);
    logo->setPixmap(QPixmap(QStringLiteral(":/mecanica360/logo.png"))
        .scaled(248, 90, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    title->setAlignment(Qt::AlignCenter);
    title->setWordWrap(true);
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setWordWrap(true);

    form->addWidget(logo);
    form->addSpacing(12);
    form->addWidget(title);
    form->addWidget(subtitle);
    form->addSpacing(8);
    addHint(QStringLiteral("Identificador"), idEdit_);
    form->addWidget(idEdit_);
    addHint(QStringLiteral("Nome"), nameEdit_);
    form->addWidget(nameEdit_);
    addHint(QStringLiteral("Perfil"), roleCombo_);
    form->addWidget(roleCombo_);
    form->addWidget(error_);
    form->addSpacing(8);
    form->addWidget(confirmButton_);

    outer->addWidget(box, 0, Qt::AlignHCenter);
    outer->addStretch(2);

    setTabOrder(idEdit_, nameEdit_);
    setTabOrder(nameEdit_, roleCombo_);
    setTabOrder(roleCombo_, confirmButton_);

    /// @brief Valida a identificação antes de comunicar à janela qual usuário assumiu a sessão.
    connect(confirmButton_, &QPushButton::clicked, this, &IdentificationScreen::confirm);
    connect(nameEdit_, &QLineEdit::returnPressed, this, &IdentificationScreen::confirm);
}

void IdentificationScreen::confirm() {
    const QString name = nameEdit_->text().trimmed();
    if (name.isEmpty()) {
        error_->setText(QStringLiteral("Informe o nome do usuário."));
        error_->show();
        nameEdit_->setFocus();
        return;
    }
    error_->clear();
    error_->hide();

    const auto role = static_cast<Role>(roleCombo_->currentData().toInt());
    emit userChosen(User(idEdit_->value(), name.toStdString(), role));
}

}  // namespace mecanica360::gui
