/**
 * @file test_OpeningData.cpp
 * @brief Verifica o DTO de entrada de CU-01, inclusive a independência dos vetores copiados.
 */
#include <catch2/catch_test_macros.hpp>

#include <type_traits>

#include "OpeningData.h"

using namespace mecanica360;

TEST_CASE("OpeningData suporta inicialização padrão e completa", "[unit][OpeningData]") {
    SECTION("padrão") {
        const OpeningData empty;
        CHECK(empty.clientId == 0);
        CHECK(empty.vehicle.plate().empty());
        CHECK(empty.diagnosis.empty());
        CHECK(empty.parts.empty());
        CHECK(empty.labor == 0);
        CHECK(empty.deadline == 0);
    }
    SECTION("completa") {
        const OpeningData data{10, Vehicle{"ABC1D23", "Gol", 2015}, "freios",
                               {NecessaryPart{"pastilha", 4}}, 125.5, 3};
        CHECK(data.clientId == 10);
        CHECK(data.vehicle.plate() == "ABC1D23");
        CHECK(data.diagnosis == "freios");
        REQUIRE(data.parts.size() == 1);
        CHECK(data.parts.front().quantity() == 4);
        CHECK(data.labor == 125.5);
        CHECK(data.deadline == 3);
    }
    CHECK_FALSE(std::is_aggregate_v<OpeningData>);
    CHECK_FALSE((std::is_convertible_v<int, OpeningData>));
}

TEST_CASE("OpeningData::OpeningData recebe dados de abertura", "[unit][OpeningData]") {
    const OpeningData data{10, Vehicle{"ABC1D23", "Gol", 2015}, "freios",
                           {NecessaryPart{"pastilha", 4}}, 125.5, 3};
    CHECK(data.clientId == 10);
    CHECK(data.parts.front().description() == "pastilha");
}

TEST_CASE("OpeningData permite atribuição e movimentação independentes", "[unit][OpeningData]") {
    const OpeningData original{10, Vehicle{"ABC", "Gol", 2015}, "freios",
                               {NecessaryPart{"pastilha", 4}}, 125.5, 3};
    SECTION("cópia") {
        OpeningData copy(original);
        const OpeningData& alias = copy;
        copy = alias;
        CHECK(copy.parts.data() != original.parts.data());
        copy.parts.clear();
        CHECK(original.parts.size() == 1);
    }
    SECTION("atribuição e movimentação") {
        OpeningData assigned;
        assigned = original;
        const OpeningData& alias = assigned;
        assigned = alias;
        OpeningData moved(std::move(assigned));
        CHECK(moved.clientId == original.clientId);
        CHECK(moved.parts.front().quantity() == 4);
        OpeningData moveAssigned;
        moveAssigned = std::move(moved);
        CHECK(moveAssigned.clientId == original.clientId);
        CHECK(moveAssigned.parts.front().quantity() == 4);
    }
}
