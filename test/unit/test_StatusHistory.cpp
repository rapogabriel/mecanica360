/**
 * @file test_StatusHistory.cpp
 * @brief Verifica instante, autor e estados de cada evento do histórico usado em CU-02, CU-03 e CU-04.
 */
#include <catch2/catch_test_macros.hpp>

#include <fstream>
#include <utility>

#include "ValueClasses.h"
#include "../TemporaryTestDirectory.h"

using namespace mecanica360;

TEST_CASE("StatusHistory::StatusHistory cria histórico padrão ou preenchido", "[unit][StatusHistory]") {
    SECTION("padrão") {
        const StatusHistory history;
        CHECK(history.previousState() == OrderStatus::PendingBudget);
        CHECK(history.newState() == OrderStatus::PendingBudget);
        CHECK(history.responsibleId() == 0);
        CHECK(history.instant() == 0);
    }
    SECTION("com dados") {
        const StatusHistory history(OrderStatus::PendingBudget, OrderStatus::PendingAcceptance,
                                    5, 1234);
        CHECK(history.previousState() == OrderStatus::PendingBudget);
        CHECK(history.newState() == OrderStatus::PendingAcceptance);
        CHECK(history.responsibleId() == 5);
        CHECK(history.instant() == 1234);
    }
}

TEST_CASE("StatusHistory::previousState retorna o estado anterior", "[unit][StatusHistory]") {
    CHECK(StatusHistory(OrderStatus::PendingBudget, OrderStatus::PendingAcceptance, 5, 1234)
              .previousState() == OrderStatus::PendingBudget);
}

TEST_CASE("StatusHistory::newState retorna o novo estado", "[unit][StatusHistory]") {
    CHECK(StatusHistory(OrderStatus::PendingBudget, OrderStatus::PendingAcceptance, 5, 1234)
              .newState() == OrderStatus::PendingAcceptance);
}

TEST_CASE("StatusHistory::responsibleId retorna o responsável", "[unit][StatusHistory]") {
    CHECK(StatusHistory(OrderStatus::PendingBudget, OrderStatus::PendingAcceptance, 5, 1234)
              .responsibleId() == 5);
}

TEST_CASE("StatusHistory::instant retorna o instante", "[unit][StatusHistory]") {
    CHECK(StatusHistory(OrderStatus::PendingBudget, OrderStatus::PendingAcceptance, 5, 1234)
              .instant() == 1234);
}

TEST_CASE("StatusHistory::serialize e deserialize preservam os dados", "[unit][StatusHistory]") {
    unit_test::TemporaryTestDirectory directory;
    const auto path = directory.path / "history.bin";
    const StatusHistory original(OrderStatus::PendingBudget, OrderStatus::PendingAcceptance,
                                 5, 1234);
    {
        std::ofstream output(path, std::ios::binary);
        REQUIRE(output.good());
        original.serialize(output);
    }
    StatusHistory restored;
    {
        std::ifstream input(path, std::ios::binary);
        REQUIRE(input.good());
        restored.deserialize(input);
    }
    CHECK(restored.previousState() == original.previousState());
    CHECK(restored.newState() == original.newState());
    CHECK(restored.responsibleId() == original.responsibleId());
    CHECK(restored.instant() == original.instant());
}

TEST_CASE("StatusHistory preserva valores ao copiar e mover", "[unit][StatusHistory]") {
    const StatusHistory original(OrderStatus::PendingBudget, OrderStatus::PendingAcceptance,
                                 5, 1234);
    SECTION("cópia e atribuição") {
        StatusHistory assigned;
        assigned = StatusHistory(original);
        const StatusHistory& alias = assigned;
        assigned = alias;
        CHECK(assigned.newState() == original.newState());
        CHECK(assigned.responsibleId() == original.responsibleId());
    }
    SECTION("movimentação") {
        StatusHistory source(original);
        StatusHistory moved(std::move(source));
        CHECK(moved.previousState() == original.previousState());
        CHECK(moved.instant() == original.instant());
        StatusHistory moveAssigned;
        moveAssigned = std::move(moved);
        CHECK(moveAssigned.newState() == original.newState());
        CHECK(moveAssigned.responsibleId() == original.responsibleId());
    }
}
