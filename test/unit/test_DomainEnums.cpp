/**
 * @file test_DomainEnums.cpp
 * @brief Verifica a distinção entre estados, papéis e códigos de erro usados nos quatro casos de uso.
 */
#include <catch2/catch_test_macros.hpp>

#include "Types.h"

using namespace mecanica360;

TEST_CASE("OrderStatus enum mantém estados distintos", "[unit][DomainEnums]") {
    CHECK(OrderStatus::PendingBudget != OrderStatus::PendingAcceptance);
    CHECK(OrderStatus::PendingAcceptance != OrderStatus::RejectedLackOfStock);
}

TEST_CASE("OrderError enum mantém erros distintos", "[unit][DomainEnums]") {
    CHECK(OrderError::AcessDenied != OrderError::InvalidData);
    CHECK(OrderError::ServiceOrderNotFound != OrderError::InvalidTransition);
}
