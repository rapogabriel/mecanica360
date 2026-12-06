/**
 * @file MainWindow.h
 * @brief Janela principal da aplicação gráfica e navegação entre telas por perfil.
 */

#pragma once

#include <map>
#include <optional>

#include <QMainWindow>
#include <QString>
#include <QStringList>

#include "Types.h"
#include "ValueClasses.h"
#include "gui/NavigationMap.h"

class QLabel;
class QListWidget;
class QStackedWidget;
class QWidget;

namespace mecanica360::gui {

class ErrorPresenter;
class OpenOrderScreen;
class OrderDetailScreen;
class OrderGateway;
class OrderListScreen;
class PendingOrdersScreen;
class RejectedOrdersScreen;
class SendBudgetScreen;

/**
 * @brief Janela principal: identificação do usuário e menu lateral do perfil escolhido.
 *
 * Não conhece negócio nem persistência concretos: as telas de negócio falam apenas com a
 * porta abstrata `OrderGateway`. O nome da empresa é recebido por parâmetro (será fornecido
 * pelo `AppConfig` quando ele existir). Telas ainda não implementadas (ou sem gateway
 * configurado) aparecem como provisórias.
 */
class MainWindow : public QMainWindow {
public:
    /**
     * @param companyName Nome exibido no título da janela e no menu lateral.
     * @param parent Widget pai.
     */
    explicit MainWindow(const QString& companyName, QWidget* parent = nullptr);

    /**
     * @brief Define a porta de negócio usada pelas telas (não assume a posse).
     *
     * Deve ser chamada antes de o usuário navegar: cada tela é criada na primeira exibição.
     * O objeto precisa viver mais que a janela.
     */
    void setOrderGateway(OrderGateway* gateway);

    /// @brief Define o usuário atual e monta o menu do perfil dele.
    void setCurrentUser(const mecanica360::User& user);

    /// @brief Encerra a sessão e volta à tela de identificação (sem navegação).
    void logout();

    /**
     * @brief Exibe a tela, se houver usuário e o perfil puder acessá-la.
     *
     * Pedidos de telas não permitidas são ignorados.
     */
    void showScreen(Screen screen);

    /// @brief Verdadeiro quando o menu lateral está disponível (há usuário escolhido).
    bool hasNavigation() const;

    /// @brief Usuário escolhido, se houver.
    std::optional<mecanica360::User> currentUser() const;

    /// @brief Títulos dos itens do menu lateral, na ordem exibida.
    QStringList navigationTitles() const;

    /// @brief Tela atualmente exibida.
    std::optional<Screen> currentScreen() const;

    /// @brief Componente de exibição de erros, a ser usado por todas as telas.
    ErrorPresenter& errors();

private:
    /// @brief Cria a tela de negócio, ou devolve nulo se ainda for provisória.
    QWidget* createBusinessScreen(Screen screen);

    /// @brief Abre o detalhe (T5) de uma OS; o botão Voltar retorna à tela de origem.
    void openDetail(int orderId, Screen origin);

    QStackedWidget* stack_ = nullptr;
    QWidget* sidebar_ = nullptr;
    QLabel* userLabel_ = nullptr;
    QListWidget* nav_ = nullptr;
    ErrorPresenter* errors_ = nullptr;
    OrderGateway* gateway_ = nullptr;
    OpenOrderScreen* openOrder_ = nullptr;
    PendingOrdersScreen* pending_ = nullptr;
    SendBudgetScreen* sendBudget_ = nullptr;
    OrderListScreen* orderList_ = nullptr;
    OrderDetailScreen* detail_ = nullptr;
    RejectedOrdersScreen* rejected_ = nullptr;
    Screen detailOrigin_ = Screen::OrderList;
    std::map<Screen, QWidget*> pages_;
    std::optional<mecanica360::User> user_;
    std::optional<Screen> current_;
};

}  // namespace mecanica360::gui
