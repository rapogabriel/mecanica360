/**
 * @file test_ServiceOrder.cpp
 * @brief Verifica identidade, orçamento, histórico, serialização e estado da ordem sob cópia, movimento e transições.
 */
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <ctime>
#include <fstream>
#include <stdexcept>
#include <utility>

#include "ServiceOrder.h"
#include "../Fixtures.h"
#include "../TemporaryTestDirectory.h"

using namespace fx;

TEST_CASE("ServiceOrder::ServiceOrder inicia uma ordem válida", "[unit][ServiceOrder]") {
    SECTION("padrão") {
        const ServiceOrder empty;
        CHECK(empty.id() == 0);
        CHECK(empty.state() == OrderStatus::PendingBudget);
        CHECK_FALSE(empty.budget());
        CHECK(empty.history().empty());
    }
    SECTION("a partir dos dados de abertura") {
        const ServiceOrder order(validOpening(), 7);
        CHECK(order.id() == 0);
        CHECK(order.clientId() == 10);
        CHECK(order.mechanicId() == 7);
        CHECK(order.vehicle().plate() == "ABC1D23");
        CHECK(order.diagnosis() == "freios desgastados");
        REQUIRE(order.parts().size() == 1);
        CHECK(order.parts().front().description() == "pastilha de freio");
        CHECK(order.parts().front().quantity() == 4);
        CHECK(order.labor() == Catch::Approx(300.0));
        CHECK(order.deadline() == 3);
        CHECK(order.state() == OrderStatus::PendingBudget);
        CHECK_FALSE(order.budget());
        CHECK(order.history().empty());
    }
}

TEST_CASE("ServiceOrder::id retorna o identificador", "[unit][ServiceOrder]") {
    CHECK(ServiceOrder(validOpening(), 7).id() == 0);
}

TEST_CASE("ServiceOrder::clientId retorna o cliente", "[unit][ServiceOrder]") {
    CHECK(ServiceOrder(validOpening(10), 7).clientId() == 10);
}

TEST_CASE("ServiceOrder::mechanicId retorna o mecânico", "[unit][ServiceOrder]") {
    CHECK(ServiceOrder(validOpening(), 7).mechanicId() == 7);
}

TEST_CASE("ServiceOrder::vehicle retorna o veículo", "[unit][ServiceOrder]") {
    CHECK(ServiceOrder(validOpening(), 7).vehicle().model() == "Gol");
}

TEST_CASE("ServiceOrder::diagnosis retorna o diagnóstico", "[unit][ServiceOrder]") {
    CHECK(ServiceOrder(validOpening(), 7).diagnosis() == "freios desgastados");
}

TEST_CASE("ServiceOrder::parts retorna as peças", "[unit][ServiceOrder]") {
    const auto order = ServiceOrder(validOpening(), 7);
    REQUIRE(order.parts().size() == 1);
    CHECK(order.parts().front().description() == "pastilha de freio");
}

TEST_CASE("ServiceOrder::labor retorna a mão de obra", "[unit][ServiceOrder]") {
    CHECK(ServiceOrder(validOpening(), 7).labor() == Catch::Approx(300.0));
}

TEST_CASE("ServiceOrder::deadline retorna o prazo", "[unit][ServiceOrder]") {
    CHECK(ServiceOrder(validOpening(), 7).deadline() == 3);
}

TEST_CASE("ServiceOrder::state retorna o estado atual", "[unit][ServiceOrder]") {
    CHECK(ServiceOrder(validOpening(), 7).state() == OrderStatus::PendingBudget);
}

TEST_CASE("ServiceOrder::budget retorna orçamento vazio ou anexado", "[unit][ServiceOrder]") {
    ServiceOrder order(validOpening(), 7);
    SECTION("antes do orçamento") { CHECK_FALSE(order.budget()); }
    SECTION("após anexar") {
        order.attachBudget(Budget(800.0, 300.0, 3));
        REQUIRE(order.budget());
        CHECK(order.budget()->total() == Catch::Approx(1100.0));
    }
}

TEST_CASE("ServiceOrder::history retorna transições cronológicas", "[unit][ServiceOrder]") {
    ServiceOrder order(validOpening(), 7);
    CHECK(order.history().empty());
    order.transition(OrderStatus::PendingAcceptance, 5);
    REQUIRE(order.history().size() == 1);
    CHECK(order.history().front().newState() == OrderStatus::PendingAcceptance);
}

TEST_CASE("ServiceOrder::assignId define o identificador", "[unit][ServiceOrder]") {
    ServiceOrder order(validOpening(), 7);
    order.assignId(42);
    CHECK(order.id() == 42);
}

TEST_CASE("ServiceOrder::canTransition aceita apenas saídas de PendingBudget",
          "[unit][ServiceOrder]") {
    const OrderStatus states[] = {OrderStatus::PendingBudget, OrderStatus::PendingAcceptance,
                                  OrderStatus::RejectedLackOfStock};
    for (const auto from : states) {
        ServiceOrder order(validOpening(), 7);
        if (from != OrderStatus::PendingBudget) order.transition(from, 5);
        for (const auto to : states) {
            const bool allowed = from == OrderStatus::PendingBudget && to != from;
            CHECK(order.canTransition(to) == allowed);
        }
    }
}

TEST_CASE("ServiceOrder::transition registra estado, responsável e instante",
          "[unit][ServiceOrder]") {
    ServiceOrder order(validOpening(), 7);
    const auto before = std::time(nullptr);
    order.transition(OrderStatus::PendingAcceptance, 5);
    const auto after = std::time(nullptr);
    CHECK(order.state() == OrderStatus::PendingAcceptance);
    REQUIRE(order.history().size() == 1);
    CHECK(order.history().front().previousState() == OrderStatus::PendingBudget);
    CHECK(order.history().front().responsibleId() == 5);
    CHECK(order.history().front().instant() >= before);
    CHECK(order.history().front().instant() <= after);
    SECTION("transição inválida não altera a ordem") {
        const auto snapshot = snap(order);
        CHECK_THROWS_AS(order.transition(OrderStatus::PendingBudget, 5), std::logic_error);
        CHECK_THROWS_AS(order.transition(OrderStatus::PendingAcceptance, 5), std::logic_error);
        CHECK_THROWS_AS(order.transition(OrderStatus::RejectedLackOfStock, 5), std::logic_error);
        CHECK(snap(order) == snapshot);
    }
}

TEST_CASE("ServiceOrder::attachBudget respeita o estado da ordem", "[unit][ServiceOrder]") {
    ServiceOrder order(validOpening(), 7);
    SECTION("PendingBudget aceita orçamento") {
        order.attachBudget(Budget(800.0, 300.0, 3));
        REQUIRE(order.budget());
        CHECK(order.budget()->total() == Catch::Approx(1100.0));
    }
    SECTION("outro estado rejeita orçamento") {
        order.transition(OrderStatus::RejectedLackOfStock, 5);
        CHECK_THROWS_AS(order.attachBudget(Budget(1.0, 1.0, 1)), std::logic_error);
        CHECK_FALSE(order.budget());
    }
}

TEST_CASE("ServiceOrder::serialize e deserialize preservam o estado completo",
          "[unit][ServiceOrder]") {
    unit_test::TemporaryTestDirectory directory;
    const auto path = directory.path / "service-order.bin";
    ServiceOrder original(validOpening(), 7);
    original.assignId(42);
    original.attachBudget(Budget(800.0, 300.0, 3));
    original.transition(OrderStatus::PendingAcceptance, 5);
    {
        std::ofstream output(path, std::ios::binary);
        REQUIRE(output.good());
        original.serialize(output);
    }
    ServiceOrder restored;
    {
        std::ifstream input(path, std::ios::binary);
        REQUIRE(input.good());
        restored.deserialize(input);
    }
    CHECK(restored.id() == original.id());
    CHECK(restored.clientId() == original.clientId());
    CHECK(restored.mechanicId() == original.mechanicId());
    CHECK(restored.vehicle().plate() == original.vehicle().plate());
    CHECK(restored.diagnosis() == original.diagnosis());
    CHECK(restored.parts().size() == original.parts().size());
    CHECK(restored.labor() == Catch::Approx(original.labor()));
    CHECK(restored.deadline() == original.deadline());
    CHECK(restored.state() == original.state());
    REQUIRE(restored.budget());
    CHECK(restored.budget()->total() == Catch::Approx(original.budget()->total()));
    REQUIRE(restored.history().size() == 1);
    CHECK(restored.history().front().responsibleId() == 5);
}

TEST_CASE("ServiceOrder mantém cópias independentes", "[unit][ServiceOrder]") {
    ServiceOrder original(validOpening(), 7);
    original.assignId(42);
    original.attachBudget(Budget(2.5, 3.25, 4));
    original.transition(OrderStatus::PendingAcceptance, 5);
    SECTION("construtor de cópia") {
        const ServiceOrder copy(original);
        CHECK(copy.id() == original.id());
        CHECK(copy.budget()->total() == Catch::Approx(5.75));
        CHECK(copy.history().size() == original.history().size());
        CHECK(copy.parts().data() != original.parts().data());
    }
    SECTION("atribuição e movimentação") {
        ServiceOrder assigned;
        assigned = original;
        const ServiceOrder& alias = assigned;
        assigned = alias;
        ServiceOrder moved(std::move(assigned));
        CHECK(moved.id() == original.id());
        CHECK(moved.history().front().responsibleId() == 5);
        CHECK(moved.parts().data() != original.parts().data());
        ServiceOrder moveAssigned;
        moveAssigned = std::move(moved);
        CHECK(moveAssigned.id() == original.id());
        CHECK(moveAssigned.budget()->total() == Catch::Approx(5.75));
    }
}

/** @brief Uma ordem movida pode ser consultada, copiada e reutilizada. */
TEST_CASE("ServiceOrder movida reinicia como ordem vazia", "[unit][handle-body]") {
    ServiceOrder source(validOpening(), 7);
    source.assignId(15);
    source.attachBudget(Budget(1, 2, 3));
    source.transition(OrderStatus::PendingAcceptance, 3);
    ServiceOrder destination(std::move(source));
    CHECK(destination.id() == 15);
    REQUIRE(destination.history().size() == 1);
    CHECK(source.id() == 0);
    CHECK(source.state() == OrderStatus::PendingBudget);
    CHECK(source.history().empty());
    CHECK_FALSE(source.budget());
    ServiceOrder copy(source);
    CHECK(copy.id() == 0);
    source = destination;
    CHECK(source.state() == OrderStatus::PendingAcceptance);
    CHECK(source.history().size() == 1);
}

/** @brief Reconstrói uma OS persistida sem gerar outro evento nem mudar o timestamp. */
TEST_CASE("ServiceOrder::fromSnapshot preserva dados históricos e orçamento", "[unit][snapshot]") {
    const auto data = validOpening(42);
    const auto instant = std::time_t{12345};
    const auto order = ServiceOrder::fromSnapshot(
        21, data, 7, OrderStatus::PendingAcceptance, Budget(100, 200, 3),
        {StatusHistory(OrderStatus::PendingBudget, OrderStatus::PendingAcceptance, 5, instant)});

    CHECK(order.id() == 21);
    CHECK(order.clientId() == 42);
    CHECK(order.mechanicId() == 7);
    CHECK(order.vehicle().plate() == data.vehicle.plate());
    REQUIRE(order.parts().size() == data.parts.size());
    CHECK(order.state() == OrderStatus::PendingAcceptance);
    REQUIRE(order.budget());
    CHECK(order.budget()->total() == 300);
    REQUIRE(order.history().size() == 1);
    CHECK(order.history().front().instant() == instant);
    CHECK(order.history().front().responsibleId() == 5);
}

TEST_CASE("ServiceOrder::fromSnapshot rejeita identificação ou estado desconhecido", "[unit][snapshot]") {
    CHECK_THROWS_AS(ServiceOrder::fromSnapshot(0, validOpening(), 7, OrderStatus::PendingBudget,
                                              std::nullopt, {}), std::invalid_argument);
    CHECK_THROWS_AS(ServiceOrder::fromSnapshot(1, validOpening(), 7, static_cast<OrderStatus>(99),
                                              std::nullopt, {}), std::invalid_argument);
}
