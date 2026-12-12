/**
 * @file test_Budget.cpp
 * @brief Compara custos, prazo, cópia e serialização de um orçamento. Valores destinados ao serviço são validados em CU-02.
 */
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <fstream>

#include "ValueClasses.h"
#include "../TemporaryTestDirectory.h"

using namespace mecanica360;

TEST_CASE("Budget::Budget cria orçamento vazio ou preenchido", "[unit][Budget]") {
    SECTION("padrão") {
        const Budget budget;
        CHECK(budget.partsValue() == 0.0);
        CHECK(budget.laborValue() == 0.0);
        CHECK(budget.deadline() == 0);
    }
    SECTION("com valores") {
        const Budget budget(800.0, 300.0, 3);
        CHECK(budget.partsValue() == Catch::Approx(800.0));
        CHECK(budget.laborValue() == Catch::Approx(300.0));
        CHECK(budget.deadline() == 3);
    }
}

TEST_CASE("Budget::partsValue retorna o valor das peças", "[unit][Budget]") {
    CHECK(Budget(800.0, 300.0, 3).partsValue() == Catch::Approx(800.0));
}

TEST_CASE("Budget::laborValue retorna o valor da mão de obra", "[unit][Budget]") {
    CHECK(Budget(800.0, 300.0, 3).laborValue() == Catch::Approx(300.0));
}

TEST_CASE("Budget::deadline retorna o prazo", "[unit][Budget]") {
    CHECK(Budget(800.0, 300.0, 3).deadline() == 3);
}

TEST_CASE("Budget::total soma peças e mão de obra", "[unit][Budget]") {
    SECTION("valores normais") { CHECK(Budget(800.0, 300.0, 3).total() == Catch::Approx(1100.0)); }
    SECTION("valores zero e decimais") {
        CHECK(Budget(0.0, 0.0, 1).total() == Catch::Approx(0.0));
        CHECK(Budget(1e6, 0.5, 2).total() == Catch::Approx(1000000.5));
        CHECK(Budget(10.5, 0.25, 1).total() == Catch::Approx(10.75));
    }
}

TEST_CASE("Budget::serialize e deserialize preservam os valores", "[unit][Budget]") {
    unit_test::TemporaryTestDirectory directory;
    const auto path = directory.path / "budget.bin";
    const Budget original(800.5, 300.25, 3);
    {
        std::ofstream output(path, std::ios::binary);
        REQUIRE(output.good());
        original.serialize(output);
    }
    Budget restored;
    {
        std::ifstream input(path, std::ios::binary);
        REQUIRE(input.good());
        restored.deserialize(input);
    }
    CHECK(restored.partsValue() == Catch::Approx(original.partsValue()));
    CHECK(restored.laborValue() == Catch::Approx(original.laborValue()));
    CHECK(restored.deadline() == original.deadline());
}

TEST_CASE("Budget preserva valores ao copiar e mover", "[unit][Budget]") {
    const Budget original(4.25, 6.5, 3);
    SECTION("cópia e atribuição") {
        Budget assigned;
        assigned = Budget(original);
        const Budget& alias = assigned;
        assigned = alias;
        CHECK(assigned.total() == Catch::Approx(original.total()));
    }
    SECTION("movimentação") {
        Budget source(original);
        Budget moved(std::move(source));
        CHECK(moved.total() == Catch::Approx(original.total()));
        Budget assigned;
        assigned = std::move(moved);
        CHECK(assigned.total() == Catch::Approx(original.total()));
    }
}
