/**
 * @file test_HandleBody.cpp
 * @brief Verifica posse, cópia independente e garantia forte do Handle-Body.
 */
#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
#include "HandleBody.h"

namespace {
struct Body {
    int value;
    Body(int initial) : value(initial) {}
    Body(const Body& other) : value(other.value) {
        if (value == -1) throw std::runtime_error("copy");
    }
};
}

TEST_CASE("HandleBody copia com posse independente e protege a autoatribuição", "[handle-body]") {
    mecanica360::HandleBody<Body> first(std::in_place, 42);
    auto copy = first;
    copy->value = 10;
    CHECK(first->value == 42);
    const auto& alias = first;
    first = alias;
    CHECK(first->value == 42);
    auto moved = std::move(copy);
    CHECK_FALSE(copy);
    CHECK(moved->value == 10);
    auto& self = moved;
    moved = std::move(self);
    REQUIRE(moved);
    CHECK(moved->value == 10);
    copy = first;
    CHECK(copy->value == 42);
}

TEST_CASE("HandleBody preserva destino quando a cópia do corpo falha", "[handle-body]") {
    mecanica360::HandleBody<Body> destination(std::in_place, 7);
    mecanica360::HandleBody<Body> source(std::in_place, -1);
    CHECK_THROWS_AS(destination = source, std::runtime_error);
    CHECK(destination->value == 7);
}
