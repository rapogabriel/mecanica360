/**
 * @file MainWindow.cpp
 * @brief Implementação de gui::MainWindow.
 */

#include "gui/MainWindow.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

#include "PlaceholderScreen.h"
#include "gui/ErrorPresenter.h"
#include "gui/IdentificationScreen.h"
#include "gui/OpenOrderScreen.h"
#include "gui/OrderDetailScreen.h"
#include "gui/OrderGateway.h"
#include "gui/OrderListScreen.h"
#include "gui/PendingOrdersScreen.h"
#include "gui/RejectedOrdersScreen.h"
#include "gui/SendBudgetScreen.h"
#include "gui/Theme.h"

namespace mecanica360::gui {

MainWindow::MainWindow(const QString& companyName, QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(companyName);
    setStyleSheet(theme::styleSheet());
    resize(1180, 800);

    auto* central = new QWidget(this);
    auto* layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    sidebar_ = new QWidget(central);
    sidebar_->setObjectName(QStringLiteral("sidebar"));
    sidebar_->setFixedWidth(280);
    auto* sideLayout = new QVBoxLayout(sidebar_);
    sideLayout->setContentsMargins(0, 16, 0, 16);
    sideLayout->setSpacing(0);

    auto* brand = new QLabel(companyName, sidebar_);
    brand->setObjectName(QStringLiteral("brand"));
    brand->setWordWrap(true);
    userLabel_ = new QLabel(sidebar_);
    userLabel_->setObjectName(QStringLiteral("userInfo"));
    userLabel_->setWordWrap(true);

    nav_ = new QListWidget(sidebar_);
    nav_->setObjectName(QStringLiteral("navigation"));
    nav_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    nav_->setWordWrap(true);

    auto* buttonBox = new QWidget(sidebar_);
    auto* buttonLayout = new QHBoxLayout(buttonBox);
    buttonLayout->setContentsMargins(14, 8, 14, 0);
    auto* logoutButton = new QPushButton(QStringLiteral("Trocar usuário"), buttonBox);
    logoutButton->setObjectName(QStringLiteral("logoutButton"));
    buttonLayout->addWidget(logoutButton);

    auto* logo = new QLabel(sidebar_);
    logo->setObjectName(QStringLiteral("logo"));
    logo->setAlignment(Qt::AlignCenter);
    logo->setPixmap(QPixmap(QStringLiteral(":/mecanica360/logo.png"))
        .scaled(200, 72, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    sideLayout->addWidget(logo, 0, Qt::AlignHCenter);
    sideLayout->addSpacing(16);
    sideLayout->addWidget(brand);
    brand->setVisible(
        companyName.compare(QStringLiteral("Mecânica360"),
                            Qt::CaseInsensitive) != 0 &&
        companyName.compare(QStringLiteral("Mecânica360 — Mecânica360"),
                            Qt::CaseInsensitive) != 0);
    sideLayout->addWidget(userLabel_);
    sideLayout->addWidget(nav_, 1);
    sideLayout->addWidget(buttonBox);
    sidebar_->hide();

    stack_ = new QStackedWidget(central);
    layout->addWidget(sidebar_);
    layout->addWidget(stack_, 1);
    setCentralWidget(central);

    errors_ = new ErrorPresenter(statusBar(), this);

    auto* identification = new IdentificationScreen(stack_);
    stack_->addWidget(identification);
    pages_[Screen::Identification] = identification;

    connect(identification, &IdentificationScreen::userChosen, this,
            [this](const User& user) { setCurrentUser(user); });
    connect(nav_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0) {
            return;
        }
        showScreen(static_cast<Screen>(nav_->item(row)->data(Qt::UserRole).toInt()));
    });
    connect(logoutButton, &QPushButton::clicked, this, [this]() { logout(); });

    showScreen(Screen::Identification);
}

void MainWindow::setCurrentUser(const User& user) {
    user_ = user;
    userLabel_->setText(QString::fromStdString(user.name()) + QStringLiteral(" · ") +
                        roleName(user.role()));
    {
        const QSignalBlocker blocker(nav_);
        nav_->clear();
        for (Screen screen : menuFor(user.role())) {
            auto* item = new QListWidgetItem(screenTitle(screen));
            item->setToolTip(screenTitle(screen));
            item->setSizeHint(QSize(250, 56));
            item->setData(Qt::UserRole, static_cast<int>(screen));
            nav_->addItem(item);
        }
    }
    sidebar_->show();
    nav_->setCurrentRow(0);
}

void MainWindow::logout() {
    user_.reset();
    if (openOrder_ != nullptr) {
        openOrder_->clearForm();  // não deixa dados do usuário anterior no formulário
    }
    if (orderList_ != nullptr) {
        orderList_->clearSearch();  // idem para o campo "Número da OS"
    }
    {
        const QSignalBlocker blocker(nav_);
        nav_->clear();
    }
    sidebar_->hide();
    statusBar()->clearMessage();
    showScreen(Screen::Identification);
}

void MainWindow::showScreen(Screen screen) {
    if (screen != Screen::Identification && (!user_ || !isAllowed(user_->role(), screen))) {
        return;
    }
    auto it = pages_.find(screen);
    if (it == pages_.end()) {
        QWidget* page = createBusinessScreen(screen);
        if (page == nullptr) {
            page = makePlaceholderScreen(screenTitle(screen), stack_);
        }
        stack_->addWidget(page);
        it = pages_.emplace(screen, page).first;
    }
    if (user_) {
        if (screen == Screen::OpenOrder && openOrder_ != nullptr) {
            openOrder_->setUser(*user_);
        } else if (screen == Screen::PendingOrders && pending_ != nullptr) {
            pending_->setUser(*user_);
            pending_->refresh();
        } else if (screen == Screen::SendBudget && sendBudget_ != nullptr) {
            sendBudget_->setUser(*user_);
        } else if (screen == Screen::OrderList && orderList_ != nullptr) {
            orderList_->setUser(*user_);
            orderList_->refresh();
        } else if (screen == Screen::RejectedOrders && rejected_ != nullptr) {
            rejected_->setUser(*user_);
            rejected_->refresh();
        } else if (screen == Screen::OrderDetail && detail_ != nullptr) {
            detail_->setUser(*user_);
        }
    }
    stack_->setCurrentWidget(it->second);
    current_ = screen;
}

void MainWindow::setOrderGateway(OrderGateway* gateway) {
    gateway_ = gateway;
}

QWidget* MainWindow::createBusinessScreen(Screen screen) {
    if (gateway_ == nullptr) {
        return nullptr;
    }
    switch (screen) {
        case Screen::OpenOrder: {
            auto* page = new OpenOrderScreen(*gateway_, *errors_, stack_);
            connect(page, &OpenOrderScreen::orderOpened, this, [this](int orderId) {
                errors_->showInfo(
                    QStringLiteral("Ordem de serviço #%1 aberta com sucesso.").arg(orderId));
            });
            openOrder_ = page;
            return page;
        }
        case Screen::PendingOrders: {
            auto* page = new PendingOrdersScreen(*gateway_, *errors_, stack_);
            connect(page, &PendingOrdersScreen::budgetRequested, this,
                    [this](const ServiceOrder& order) {
                        showScreen(Screen::SendBudget);
                        if (sendBudget_ != nullptr) {
                            sendBudget_->setOrder(order);
                        }
                    });
            connect(page, &PendingOrdersScreen::orderRejected, this, [this](int orderId) {
                errors_->showInfo(
                    QStringLiteral("Ordem de serviço #%1 recusada por falta de estoque.")
                        .arg(orderId));
            });
            pending_ = page;
            return page;
        }
        case Screen::SendBudget: {
            auto* page = new SendBudgetScreen(*gateway_, *errors_, stack_);
            connect(page, &SendBudgetScreen::budgetSent, this, [this](int orderId) {
                showScreen(Screen::PendingOrders);
                errors_->showInfo(
                    QStringLiteral("Orçamento da OS #%1 enviado com sucesso.").arg(orderId));
            });
            connect(page, &SendBudgetScreen::cancelled, this,
                    [this]() { showScreen(Screen::PendingOrders); });
            sendBudget_ = page;
            return page;
        }
        case Screen::OrderList: {
            auto* page = new OrderListScreen(*gateway_, *errors_, stack_);
            connect(page, &OrderListScreen::detailRequested, this,
                    [this](int orderId) { openDetail(orderId, Screen::OrderList); });
            orderList_ = page;
            return page;
        }
        case Screen::RejectedOrders: {
            auto* page = new RejectedOrdersScreen(*gateway_, *errors_, stack_);
            connect(page, &RejectedOrdersScreen::detailRequested, this,
                    [this](int orderId) { openDetail(orderId, Screen::RejectedOrders); });
            rejected_ = page;
            return page;
        }
        case Screen::OrderDetail: {
            auto* page = new OrderDetailScreen(*gateway_, *errors_, stack_);
            connect(page, &OrderDetailScreen::backRequested, this,
                    [this]() { showScreen(detailOrigin_); });
            detail_ = page;
            return page;
        }
        default:
            return nullptr;
    }
}

void MainWindow::openDetail(int orderId, Screen origin) {
    detailOrigin_ = origin;
    showScreen(Screen::OrderDetail);
    if (detail_ != nullptr && current_ == Screen::OrderDetail) {
        detail_->showOrder(orderId);
    }
}

bool MainWindow::hasNavigation() const {
    return !sidebar_->isHidden();
}

std::optional<User> MainWindow::currentUser() const {
    return user_;
}

QStringList MainWindow::navigationTitles() const {
    QStringList titles;
    for (int i = 0; i < nav_->count(); ++i) {
        titles.append(nav_->item(i)->text());
    }
    return titles;
}

std::optional<Screen> MainWindow::currentScreen() const {
    return current_;
}

ErrorPresenter& MainWindow::errors() {
    return *errors_;
}

}  // namespace mecanica360::gui
