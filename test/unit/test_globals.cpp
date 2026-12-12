/**
 * @file test_globals.cpp
 * @brief Cobre funções de validação da configuração e política padrão com entradas válidas e inválidas.
 */
#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

#include "AppConfig.h"
#include "ServiceRules.h"
#include "../Fixtures.h"

using namespace mecanica360;

TEST_CASE("validateSettings aceita configuração válida e rejeita valores inválidos", "[unit][globals]") {
    CHECK_NOTHROW(validateSettings(ApplicationSettings{}));
    CHECK_NOTHROW(validateSettings(ApplicationSettings{.repository = RepositoryKind::Memory}));
    auto settings = ApplicationSettings{};
    settings.sqlitePath.clear();
    CHECK_THROWS_AS(validateSettings(settings), std::invalid_argument);
    settings = ApplicationSettings{};
    settings.brand = " \t";
    CHECK_THROWS_AS(validateSettings(settings), std::invalid_argument);
    settings = ApplicationSettings{};
    settings.repository = static_cast<RepositoryKind>(999);
    CHECK_THROWS_AS(validateSettings(settings), std::invalid_argument);
}

TEST_CASE("DefaultServicePolicy valida acesso e dados", "[unit][globals]") {
    const DefaultServicePolicy policy;
    CHECK(policy.allows(fx::mechanic(), Operation::Open));
    CHECK_FALSE(policy.allows(fx::customer(), Operation::Open));
    CHECK(policy.validateOpening(fx::validOpening()));
    auto invalid = fx::validOpening();
    invalid.parts.clear();
    CHECK(policy.validateOpening(invalid).error() == OrderError::InvalidData);
    CHECK(policy.validateBudget(Budget(1.0, 2.0, 1)));
    CHECK(policy.validateBudget(Budget(-1.0, 2.0, 1)).error() == OrderError::InvalidData);
}
