/**
 * @file test_ServiceItems.cpp
 * @brief Exercita agregação recursiva e propriedade dos componentes do orçamento.
 */
#include <catch2/catch_test_macros.hpp>
#include <limits>
#include <stdexcept>
#include "ServiceItems.h"

using namespace mecanica360;

TEST_CASE("Pacote agrega itens em três níveis e remove filhos em ordem", "[composite]") {
    ServicePackage root;
    auto nested = std::make_unique<ServicePackage>();
    nested->add(std::make_unique<ServiceItem>(50.0, 2));
    root.add(std::move(nested));
    root.add(std::make_unique<ServiceItem>(100.0, 3));
    CHECK(root.estimate().labor == 150.0);
    CHECK(root.estimate().days == 5);
    CHECK(root.component(0).estimate().days == 2);
    root.remove(0);
    CHECK(root.estimate().labor == 100.0);
    CHECK_THROWS_AS(root.remove(1), std::out_of_range);
}

TEST_CASE("Itens inválidos e somas fora da faixa são rejeitados", "[composite]") {
    CHECK_THROWS_AS(ServiceItem(-1, 1), std::invalid_argument);
    CHECK_THROWS_AS(ServiceItem(1, 0), std::invalid_argument);
    CHECK_THROWS_AS(ServiceItem(std::numeric_limits<double>::infinity(), 1), std::invalid_argument);
    ServicePackage root;
    CHECK_THROWS_AS(root.add(nullptr), std::invalid_argument);
    root.add(std::make_unique<ServiceItem>(1, std::numeric_limits<int>::max()));
    root.add(std::make_unique<ServiceItem>(1, 1));
    CHECK_THROWS_AS(root.estimate(), std::overflow_error);
}

TEST_CASE("Cópia de pacote é profunda e movimento conserva os filhos", "[composite]") {
    ServicePackage source;
    source.add(std::make_unique<ServiceItem>(42, 3));
    auto copy = source;
    ServicePackage moved(std::move(copy));
    REQUIRE(moved.size() == 1);
    moved.remove(0);
    CHECK(source.size() == 1);
    CHECK(source.estimate().labor == 42);
}

TEST_CASE("Pacote rejeita inclusão de um ancestral e mantém a propriedade", "[composite]") {
    auto root = std::make_unique<ServicePackage>();
    auto nested = std::make_unique<ServicePackage>();
    auto& inside = *nested;
    root->add(std::move(nested));
    CHECK_THROWS_AS(inside = std::move(*root), std::invalid_argument);
    std::unique_ptr<ServiceComponent> owner = std::move(root);
    CHECK_THROWS_AS(inside.add(std::move(owner)), std::invalid_argument);
    REQUIRE(owner);
    CHECK(owner->estimate().days == 0);
}
