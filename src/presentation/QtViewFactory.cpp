/**
 * @file QtViewFactory.cpp
 * @brief Adapta o serviço à janela principal e administra a execução do ciclo de eventos Qt.
 */

#include "GuiViewFactory.h"

#include <QApplication>
#include <QThread>
#include <stdexcept>

#include "ServiceOrderApi.h"
#include "gui/MainWindow.h"
#include "gui/OrderGateway.h"

namespace mecanica360 {
namespace {

/// @brief Encaminha chamadas da GUI ao serviço emprestado, preservando os resultados e erros de domínio.
class OrderGatewayAdapter final : public gui::OrderGateway {
public:
    /// @brief Mantém o vínculo com o serviço durante a execução da janela.
    explicit OrderGatewayAdapter(IServiceOrderService& service) : service_(service) {}

    std::expected<int, OrderError> openSO(const User& user, const OpeningData& data) override {
        return service_.openSO(user, data);
    }

    std::expected<std::vector<ServiceOrder>, OrderError> searchNewSO(const User& user) override {
        return service_.searchNewSO(user);
    }

    std::expected<void, OrderError> sendBudget(const User& user, int id, const Budget& budget) override {
        return service_.sendBudget(user, id, budget);
    }

    std::expected<void, OrderError> rejectDueLackOfStock(const User& user, int id) override {
        return service_.rejectDueLackOfStock(user, id);
    }

    std::expected<std::vector<ServiceOrder>, OrderError> checkSO(const User& user) override {
        return service_.checkSO(user);
    }

    std::expected<ServiceOrder, OrderError> checkSOById(const User& user, int id) override {
        return service_.checkSOById(user, id);
    }

    std::expected<std::vector<ServiceOrder>, OrderError> listRejectedDueLackOfStock(
        const User& user) override {
        return service_.listRejectedDueLackOfStock(user);
    }

private:
    IServiceOrderService& service_;
};

/// @brief Delimita a vida do adaptador e da janela ao ciclo de eventos da aplicação.
class QtOrderView final : public IServiceOrderView {
public:
    /// @brief Exibe a identidade visual configurada e conecta a janela ao serviço.
    /// @pre Há uma QApplication na thread atual sem ciclo de eventos ativo.
    /// @throws std::logic_error Se a precondição de execução do Qt falhar.
    /// @return Código de saída do ciclo de eventos.
    int run(IServiceOrderService& service, const ApplicationSettings& settings) override {
        auto* application = qobject_cast<QApplication*>(QCoreApplication::instance());
        auto* thread = QThread::currentThread();
        if (!application || application->thread() != thread || thread->loopLevel() != 0) {
            throw std::logic_error("A GUI requer QApplication na thread atual sem loop ativo");
        }

        OrderGatewayAdapter gateway(service);
        const auto company = QString::fromStdString(settings.companyName);
        gui::MainWindow window(company);
        const auto brand = QString::fromStdString(settings.brand);
        window.setWindowTitle(
            company.compare(brand, Qt::CaseInsensitive) == 0
                ? company
                : company + QStringLiteral(" — ") + brand);
        window.setOrderGateway(&gateway);
        window.show();
        return QApplication::exec();
    }
};

/// @brief Oculta a criação da visão concreta atrás de IViewFactory.
class QtViewFactory final : public IViewFactory {
    /// @brief Entrega uma visão independente que só montará a janela durante run.
    std::unique_ptr<IServiceOrderView> create(const ApplicationSettings&) const override {
        return std::make_unique<QtOrderView>();
    }
};

}  // namespace

/// @brief Compartilha a fábrica Qt sem manter janelas entre execuções.
const IViewFactory& qtViewFactory() {
    static const QtViewFactory factory;
    return factory;
}

}  // namespace mecanica360
