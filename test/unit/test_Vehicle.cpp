/**
 * @file test_Vehicle.cpp
 * @brief Verifica placa, modelo e ano sob construção, cópia e serialização dos dados de CU-01.
 */
#include <catch2/catch_test_macros.hpp>

#include <fstream>

#include "ValueClasses.h"
#include "../TemporaryTestDirectory.h"

using namespace mecanica360;

TEST_CASE("Vehicle::Vehicle cria veículo vazio ou preenchido", "[unit][Vehicle]") {
    SECTION("padrão") {
        const Vehicle vehicle;
        CHECK(vehicle.plate().empty());
        CHECK(vehicle.model().empty());
        CHECK(vehicle.year() == 0);
    }
    SECTION("com dados") {
        const Vehicle vehicle("ABC1D23", "Gol", 2015);
        CHECK(vehicle.plate() == "ABC1D23");
        CHECK(vehicle.model() == "Gol");
        CHECK(vehicle.year() == 2015);
    }
}

TEST_CASE("Vehicle::plate retorna a placa", "[unit][Vehicle]") {
    CHECK(Vehicle("ABC1D23", "Gol", 2015).plate() == "ABC1D23");
}

TEST_CASE("Vehicle::model retorna o modelo", "[unit][Vehicle]") {
    CHECK(Vehicle("ABC1D23", "Gol", 2015).model() == "Gol");
}

TEST_CASE("Vehicle::year retorna o ano", "[unit][Vehicle]") {
    CHECK(Vehicle("ABC1D23", "Gol", 2015).year() == 2015);
}

TEST_CASE("Vehicle::serialize e Vehicle::deserialize preservam os dados", "[unit][Vehicle]") {
    unit_test::TemporaryTestDirectory directory;
    const auto path = directory.path / "vehicle.bin";
    const Vehicle original("ABC1D23", "Gol", 2015);
    {
        std::ofstream output(path, std::ios::binary);
        REQUIRE(output.good());
        original.serialize(output);
    }
    Vehicle restored;
    {
        std::ifstream input(path, std::ios::binary);
        REQUIRE(input.good());
        restored.deserialize(input);
    }
    CHECK(restored.plate() == original.plate());
    CHECK(restored.model() == original.model());
    CHECK(restored.year() == original.year());
}

TEST_CASE("Vehicle preserva os dados ao copiar e mover", "[unit][Vehicle]") {
    const Vehicle original("ABC1D23", "Gol", 2015);
    SECTION("cópia e atribuição") {
        Vehicle assigned;
        assigned = Vehicle(original);
        const Vehicle& alias = assigned;
        assigned = alias;
        CHECK(assigned.plate() == original.plate());
        CHECK(assigned.model() == original.model());
        CHECK(assigned.year() == original.year());
    }
    SECTION("movimentação") {
        Vehicle source(original);
        Vehicle moved(std::move(source));
        CHECK(moved.plate() == original.plate());
        CHECK(moved.model() == original.model());
        CHECK(moved.year() == original.year());
        Vehicle assigned;
        assigned = std::move(moved);
        CHECK(assigned.plate() == original.plate());
        CHECK(assigned.model() == original.model());
        CHECK(assigned.year() == original.year());
    }
}
