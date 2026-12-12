/**
 * @file test_policy.cpp
 * @brief Compara as decisões das políticas padrão e alternativa e verifica o conceito estático.
 */

#include <catch2/catch_test_macros.hpp>
#include <limits>

#include "../Fixtures.h"
#include "ServiceOrderApi.h"

using namespace fx;

static_assert(ServicePolicy<DefaultServicePolicy>);
static_assert(ServicePolicy<ExampleOpenAccessPolicy>);

TEST_CASE("As politicas padrao e alternativa satisfazem o contrato estatico",
          "[permissions][policy]") {
    DefaultServicePolicy standard;
    ExampleOpenAccessPolicy example;
    const auto invalid = Budget(-1, -1, 0);
    CHECK(standard.validateBudget(invalid).error() == OrderError::InvalidData);
    CHECK(example.validateBudget(invalid).has_value());
    CHECK(example.allows(customer(), Operation::Open));
}
