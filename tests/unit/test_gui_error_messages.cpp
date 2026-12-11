/**
 * @file test_gui_error_messages.cpp
 * @brief Testes unitários do mapeamento @ref mecanica360::OrderError para mensagens em português.
 * @details Valida completude, unicidade, texto exato do contrato da interface e fallback genérico
 * de @ref mecanica360::gui::errorMessage sem depender de inicialização de janelas Qt.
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

/// Lista exaustiva de todos os enumeradores válidos de @ref OrderError cobertos pelos testes.
constexpr OrderError kAll[] = {OrderError::AcessDenied, OrderError::InvalidData,
                               OrderError::ServiceOrderNotFound, OrderError::InvalidTransition};

// Um novo valor em OrderError que não conste neste switch (sem default) quebra a compilação
// do teste, mesmo que o projeto não use -Werror, e obriga a revisar kAll e as mensagens.
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic error "-Wswitch"
#endif

/**
 * @brief Verifica se um valor de @ref OrderError é um enumerador conhecido.
 * @details Utiliza um @c switch exaustivo com @c -Wswitch promovido a erro de compilação
 * para forçar a atualização de @ref kAll sempre que novos valores forem adicionados ao enum.
 * @param error Valor de erro a ser verificado.
 * @return @c true se @p error corresponder a um enumerador declarado; @c false caso contrário.
 */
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

}  // namespace

/**
 * @test Garante que todo valor válido de @ref OrderError possui uma mensagem não vazia.
 */
TEST_CASE("Cada OrderError tem mensagem definida", "[unit][gui][errors]") {
    for (OrderError e : kAll) {
        INFO("OrderError = " << static_cast<int>(e));
        REQUIRE_FALSE(errorMessage(e).isEmpty());
    }
}

/**
 * @test Garante que cada valor de @ref OrderError produz uma mensagem única.
 * @details Compara todos os pares distintos em @ref kAll para evitar mensagens duplicadas na GUI.
 */
TEST_CASE("As mensagens de erro sao distintas entre si", "[unit][gui][errors]") {
    for (std::size_t i = 0; i < std::size(kAll); ++i) {
        for (std::size_t j = i + 1; j < std::size(kAll); ++j) {
            REQUIRE((errorMessage(kAll[i]) != errorMessage(kAll[j])));
        }
    }
}

/**
 * @test Valida o texto exato em português de cada mensagem conforme o contrato da GUI.
 */
TEST_CASE("As mensagens estao em portugues conforme o contrato da GUI", "[unit][gui][errors]") {
    REQUIRE((errorMessage(OrderError::AcessDenied) ==
             QStringLiteral("Você não tem permissão para executar esta operação.")));
    REQUIRE((errorMessage(OrderError::InvalidData) ==
             QStringLiteral("Os dados informados são inválidos ou estão incompletos.")));
    REQUIRE((errorMessage(OrderError::ServiceOrderNotFound) ==
             QStringLiteral("Nenhuma ordem de serviço encontrada com esse número.")));
    REQUIRE((errorMessage(OrderError::InvalidTransition) ==
             QStringLiteral("Esta ordem não pode mudar para o estado solicitado.")));
}

/**
 * @test Verifica a sincronização entre @ref kAll, @ref isListed e @ref errorMessage.
 * @details Percorre valores inteiros brutos de 0 a 63, assegura que todos os enumeradores
 * reconhecidos por @ref isListed constam em @ref kAll e confirma que nenhum deles cai na
 * mensagem genérica de fallback.
 */
TEST_CASE("kAll lista todos os valores de OrderError e nenhum cai na mensagem generica",
          "[unit][gui][errors]") {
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

/**
 * @test Verifica que valores fora do domínio de @ref OrderError retornam uma mensagem genérica não vazia.
 */
TEST_CASE("Valor fora do enum resulta em mensagem generica", "[unit][gui][errors]") {
    REQUIRE_FALSE(errorMessage(static_cast<OrderError>(99)).isEmpty());
}