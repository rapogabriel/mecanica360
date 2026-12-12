/**
 * @file Console.cpp
 * @brief Interpreta argumentos e traduz resultados do serviço em texto e códigos de saída.
 */

#include "Console.h"

#include <charconv>
#include <iostream>
#include <stdexcept>
#include <string_view>

#include "IServiceOrderService.h"
#include "OpeningData.h"
#include "ServiceOrder.h"

namespace mecanica360 {
namespace {

/// @brief Converte o argumento completo sem aceitar sufixos residuais.
/// @tparam T Tipo numérico aceito por std::from_chars.
/// @param text Argumento da linha de comando.
/// @throws std::invalid_argument Se a conversão falhar ou restarem caracteres.
template<class T>
T number(std::string_view text) {
    T value{};
    const auto* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end) {
        throw std::invalid_argument("Número inválido: " + std::string(text));
    }
    return value;
}

/// @brief Mapeia o identificador textual do perfil e rejeita nomes desconhecidos.
Role role(std::string_view name) {
    if (name == "mechanic") return Role::Mechanic;
    if (name == "customer") return Role::Customer;
    if (name == "stockroom") return Role::Stockroom;
    if (name == "manager") return Role::Manager;
    throw std::invalid_argument("Perfil inválido");
}

/// @brief Produz o identificador estável do estado para a saída textual.
std::string_view stateName(OrderStatus state) {
    switch (state) {
        case OrderStatus::PendingBudget: return "PendingBudget";
        case OrderStatus::PendingAcceptance: return "PendingAcceptance";
        case OrderStatus::RejectedLackOfStock: return "RejectedLackOfStock";
    }
    throw std::logic_error("Estado desconhecido");
}

/// @brief Escreve o erro de domínio em stderr e devolve o código de falha 1.
int report(OrderError error) {
    switch (error) {
        case OrderError::AcessDenied: std::cerr << "AcessDenied"; break;
        case OrderError::InvalidData: std::cerr << "InvalidData"; break;
        case OrderError::ServiceOrderNotFound: std::cerr << "ServiceOrderNotFound"; break;
        case OrderError::InvalidTransition: std::cerr << "InvalidTransition"; break;
    }
    std::cerr << '\n';
    return 1;
}

/// @brief Resume chave, estado e diagnóstico, incluindo o total apenas quando há orçamento.
void show(const ServiceOrder& order) {
    std::cout << order.id() << ' ' << stateName(order.state()) << ' ' << order.diagnosis();
    if (auto budget = order.budget()) std::cout << " | Orçamento: " << budget->total();
    std::cout << '\n';
}

}  // namespace

/// @brief Apresenta a sintaxe das operações e opções de persistência.
void printUsage() {
    std::cout << "app [--sqlite BANCO] COMANDO PERFIL USUARIO [ARGUMENTOS]\n"
                 "  open      CLIENTE PLACA MODELO ANO DIAGNOSTICO MAO_DE_OBRA PRAZO PECA QUANTIDADE [...]\n"
                 "  pending\n"
                 "  budget    OS VALOR_PECAS MAO_DE_OBRA PRAZO\n"
                 "  reject    OS\n"
                 "  show      OS\n"
                 "  list\n"
                 "  rejected\n"
                 "Perfis: mechanic, stockroom, customer, manager\n";
}

/// @brief Converte os argumentos de cada comando em chamadas ao serviço público.
/// @param service Serviço vinculado à persistência escolhida.
/// @param args Comando e operandos após consumir as opções globais.
int runConsole(IServiceOrderService& service, std::span<char* const> args) {
    if (args.size() < 3) throw std::invalid_argument("Informe comando, perfil e usuário");
    const std::string_view command = args[0];
    const User user(number<int>(args[2]), args[1], role(args[1]));
    args = args.subspan(3);

    if (command == "open" && args.size() >= 9 && (args.size() - 7) % 2 == 0) {
        OpeningData data(number<int>(args[0]), Vehicle(args[1], args[2], number<int>(args[3])),
                         args[4], {}, number<double>(args[5]), number<int>(args[6]));
        for (std::size_t index = 7; index < args.size(); index += 2) {
            data.parts.emplace_back(args[index], number<int>(args[index + 1]));
        }
        auto result = service.openSO(user, data);
        if (!result) return report(result.error());
        if (*result <= 0) throw std::runtime_error("Falha ao gravar a ordem");
        std::cout << *result << '\n';
        return 0;
    }
    if (command == "budget" && args.size() == 4) {
        auto result = service.sendBudget(user, number<int>(args[0]),
            Budget(number<double>(args[1]), number<double>(args[2]), number<int>(args[3])));
        return result ? 0 : report(result.error());
    }
    if (command == "reject" && args.size() == 1) {
        auto result = service.rejectDueLackOfStock(user, number<int>(args[0]));
        return result ? 0 : report(result.error());
    }
    if (command == "show" && args.size() == 1) {
        auto result = service.checkSOById(user, number<int>(args[0]));
        if (!result) return report(result.error());
        show(*result);
        return 0;
    }
    if (args.empty() && (command == "pending" || command == "list" || command == "rejected")) {
        auto result = command == "pending" ? service.searchNewSO(user) :
                      command == "list" ? service.checkSO(user) : service.listRejectedDueLackOfStock(user);
        if (!result) return report(result.error());
        for (const auto& order : *result) show(order);
        return 0;
    }
    throw std::invalid_argument("Comando ou argumentos inválidos. Consulte --help");
}

}  // namespace mecanica360
