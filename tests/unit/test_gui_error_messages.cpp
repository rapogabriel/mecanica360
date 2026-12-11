/**
 * @file test_gui_error_messages.cpp
 * @brief Testes do mapeamento OrderError -> mensagem em português (sem abrir janela).
 */

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstddef>
#include <iterator>

#include <QString>

#include "Types.h"
#include "gui/ErrorMessages.h"

using mecanica360::OrderError;
using mecanica360::gui::errorMessage;

namespace {
constexpr OrderError kAll[] = {OrderError::AcessDenied, OrderError::InvalidData,
                               OrderError::ServiceOrderNotFound, OrderError::InvalidTransition};

// Um novo valor em OrderError que não conste neste switch (sem default) quebra a compilação
// do teste, mesmo que o projeto não use -Werror, e obriga a revisar kAll e as mensagens.
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic error "-Wswitch"
#endif
constexpr bool isListed(OrderError error) {
    switch (error) {
        case OrderError::AcessDenied:
        case OrderError::InvalidData:
        case OrderError::ServiceOrderNotFound:
        case OrderError::InvalidTransition:
            return true;
    }
    return false;
}
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif
}

TEST_CASE("Cada OrderError tem mensagem definida", "[gui][errors]") {
    for (OrderError e : kAll) {
        INFO("OrderError = " << static_cast<int>(e));
        REQUIRE_FALSE(errorMessage(e).isEmpty());
    }
}

TEST_CASE("As mensagens de erro sao distintas entre si", "[gui][errors]") {
    for (std::size_t i = 0; i < std::size(kAll); ++i) {
        for (std::size_t j = i + 1; j < std::size(kAll); ++j) {
            REQUIRE((errorMessage(kAll[i]) != errorMessage(kAll[j])));
        }
    }
}

TEST_CASE("As mensagens estao em portugues conforme o contrato da GUI", "[gui][errors]") {
    REQUIRE((errorMessage(OrderError::AcessDenied) ==
             QStringLiteral("Você não tem permissão para executar esta operação.")));
    REQUIRE((errorMessage(OrderError::InvalidData) ==
             QStringLiteral("Os dados informados são inválidos ou estão incompletos.")));
    REQUIRE((errorMessage(OrderError::ServiceOrderNotFound) ==
             QStringLiteral("Nenhuma ordem de serviço encontrada com esse número.")));
    REQUIRE((errorMessage(OrderError::InvalidTransition) ==
             QStringLiteral("Esta ordem não pode mudar para o estado solicitado.")));
}

TEST_CASE("kAll lista todos os valores de OrderError e nenhum cai na mensagem generica",
          "[gui][errors]") {
    const QString generic = errorMessage(static_cast<OrderError>(99));
    std::size_t listed = 0;
    for (int raw = 0; raw < 64; ++raw) {
        const auto error = static_cast<OrderError>(raw);
        if (!isListed(error)) {
            continue;
        }
        ++listed;
        CAPTURE(raw);
        REQUIRE((std::find(std::begin(kAll), std::end(kAll), error) != std::end(kAll)));
        REQUIRE((errorMessage(error) != generic));
    }
    REQUIRE((listed == std::size(kAll)));
}

TEST_CASE("Valor fora do enum resulta em mensagem generica", "[gui][errors]") {
    REQUIRE_FALSE(errorMessage(static_cast<OrderError>(99)).isEmpty());
}
