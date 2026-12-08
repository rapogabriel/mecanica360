/**
 * @file IdentificationScreen.h
 * @brief Tela T0: escolha do usuário e do perfil (sem senha).
 */

#pragma once

#include <QWidget>

#include "ValueClasses.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;

namespace mecanica360::gui {

/**
 * @brief Formulário para escolher o `User` que será passado às chamadas do serviço.
 *
 * O sistema não possui autenticação; esta tela apenas informa quem está usando
 * e com qual perfil. Não contém regra de negócio.
 */
class IdentificationScreen : public QWidget {
    Q_OBJECT
public:
    explicit IdentificationScreen(QWidget* parent = nullptr);

signals:
    /// @brief Emitido quando o usuário confirma uma identificação válida.
    void userChosen(const mecanica360::User& user);

private slots:
    void confirm();

private:
    QSpinBox* idEdit_;
    QLineEdit* nameEdit_;
    QComboBox* roleCombo_;
    QLabel* error_;
    QPushButton* confirmButton_;
};

}  // namespace mecanica360::gui
