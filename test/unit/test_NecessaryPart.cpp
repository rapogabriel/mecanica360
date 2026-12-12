/**
 * @file test_NecessaryPart.cpp
 * @brief Verifica descrição, quantidade e semântica de valor das peças recebidas em CU-01.
 */
#include <catch2/catch_test_macros.hpp>

#include <fstream>

#include "ValueClasses.h"
#include "../TemporaryTestDirectory.h"

using namespace mecanica360;

TEST_CASE("NecessaryPart::NecessaryPart cria peças vazias ou preenchidas", "[unit][NecessaryPart]") {
    SECTION("padrão") {
        const NecessaryPart part;
        CHECK(part.description().empty());
        CHECK(part.quantity() == 0);
    }
    SECTION("com dados") {
        const NecessaryPart part("Pastilha", 4);
        CHECK(part.description() == "Pastilha");
        CHECK(part.quantity() == 4);
    }
}

TEST_CASE("NecessaryPart::description retorna a descrição", "[unit][NecessaryPart]") {
    CHECK(NecessaryPart("Pastilha", 4).description() == "Pastilha");
}

TEST_CASE("NecessaryPart::quantity retorna a quantidade", "[unit][NecessaryPart]") {
    CHECK(NecessaryPart("Pastilha", 4).quantity() == 4);
}

TEST_CASE("NecessaryPart::serialize e deserialize preservam os dados", "[unit][NecessaryPart]") {
    unit_test::TemporaryTestDirectory directory;
    const auto path = directory.path / "part.bin";
    const NecessaryPart original("Pastilha", 4);
    {
        std::ofstream output(path, std::ios::binary);
        REQUIRE(output.good());
        original.serialize(output);
    }
    NecessaryPart restored;
    {
        std::ifstream input(path, std::ios::binary);
        REQUIRE(input.good());
        restored.deserialize(input);
    }
    CHECK(restored.description() == original.description());
    CHECK(restored.quantity() == original.quantity());
}

TEST_CASE("NecessaryPart preserva os dados ao copiar e mover", "[unit][NecessaryPart]") {
    const NecessaryPart original("Filtro", 3);
    SECTION("cópia") {
        const NecessaryPart copy(original);
        CHECK(copy.description() == original.description());
        CHECK(copy.quantity() == original.quantity());
    }
    SECTION("atribuição e movimentação") {
        NecessaryPart assigned;
        assigned = original;
        const NecessaryPart& alias = assigned;
        assigned = alias;
        NecessaryPart moved(std::move(assigned));
        CHECK(moved.description() == original.description());
        CHECK(moved.quantity() == original.quantity());
        NecessaryPart moveAssigned;
        moveAssigned = std::move(moved);
        CHECK(moveAssigned.description() == original.description());
        CHECK(moveAssigned.quantity() == original.quantity());
    }
}
