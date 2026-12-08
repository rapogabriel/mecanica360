// Tarefa #6: ServiceOrder (criacao, transicoes, historico e orcamento).
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <ctime>
#include <stdexcept>

#include "../Fixtures.h"

using namespace fx;

TEST_CASE("ServiceOrder::create inicia em PendingBudget, sem orcamento, sem historico e sem id",
          "[unit][service_order]") {
    ServiceOrder so = ServiceOrder{validOpening(), 7};
    CHECK(so.id() == 0);
    CHECK(so.clientId() == 10);
    CHECK(so.mechanicId() == 7);
    CHECK(so.vehicle().plate() == "ABC1D23");
    CHECK(so.vehicle().model() == "Gol");
    CHECK(so.diagnosis() == "freios desgastados");
    REQUIRE(so.parts().size() == 1);
    CHECK(so.parts()[0].description() == "pastilha de freio");
    CHECK(so.parts()[0].quantity() == 4);
    CHECK(so.labor() == Catch::Approx(300.0));
    CHECK(so.deadline() == 3);
    CHECK(so.state() == OrderStatus::PendingBudget);
    CHECK(!so.budget().has_value());
    CHECK(so.history().empty());
}

TEST_CASE("ServiceOrder::assignId define o identificador", "[unit][service_order]") {
    ServiceOrder so = ServiceOrder{validOpening(), 7};
    so.assignId(42);
    CHECK(so.id() == 42);
}

TEST_CASE("ServiceOrder::canTransition so admite PendingBudget -> PendingAcceptance/Rejected",
          "[unit][service_order]") {
    const OrderStatus all[] = {OrderStatus::PendingBudget, OrderStatus::PendingAcceptance,
                               OrderStatus::RejectedLackOfStock};
    for (OrderStatus from : all) {
        ServiceOrder so = ServiceOrder{validOpening(), 7};
        if (from != OrderStatus::PendingBudget) so.transition(from, 5);
        for (OrderStatus to : all) {
            const bool expected =
                from == OrderStatus::PendingBudget && to != OrderStatus::PendingBudget;
            CHECK(so.canTransition(to) == expected);
        }
    }
}

TEST_CASE("ServiceOrder::transition registra historico com responsavel e instante",
          "[unit][service_order]") {
    ServiceOrder so = ServiceOrder{validOpening(), 7};
    const std::time_t before = std::time(nullptr);
    so.transition(OrderStatus::PendingAcceptance, 5);
    const std::time_t after = std::time(nullptr);
    CHECK(so.state() == OrderStatus::PendingAcceptance);
    REQUIRE(so.history().size() == 1);
    const auto& h = so.history()[0];
    CHECK(h.previousState() == OrderStatus::PendingBudget);
    CHECK(h.newState() == OrderStatus::PendingAcceptance);
    CHECK(h.responsibleId() == 5);
    CHECK(h.instant() >= before);
    CHECK(h.instant() <= after);
}

TEST_CASE("ServiceOrder::transition para RejectedLackOfStock mantem OS sem orcamento",
          "[unit][service_order]") {
    ServiceOrder so = ServiceOrder{validOpening(), 7};
    so.transition(OrderStatus::RejectedLackOfStock, 5);
    CHECK(so.state() == OrderStatus::RejectedLackOfStock);
    CHECK(so.history().size() == 1);
    CHECK(!so.budget().has_value());
}

TEST_CASE("ServiceOrder::transition invalida lanca logic_error e nao altera a OS",
          "[unit][service_order]") {
    ServiceOrder so = ServiceOrder{validOpening(), 7};
    so.attachBudget(Budget(800.0, 300.0, 3));
    so.transition(OrderStatus::PendingAcceptance, 5);
    const auto before = snap(so);

    CHECK_THROWS_AS(so.transition(OrderStatus::RejectedLackOfStock, 5), std::logic_error);
    CHECK_THROWS_AS(so.transition(OrderStatus::PendingBudget, 5), std::logic_error);
    CHECK_THROWS_AS(so.transition(OrderStatus::PendingAcceptance, 5), std::logic_error);
    CHECK(snap(so) == before);
}

TEST_CASE("ServiceOrder::attachBudget anexa o orcamento e budget() o devolve",
          "[unit][service_order]") {
    ServiceOrder so = ServiceOrder{validOpening(), 7};
    CHECK(!so.budget().has_value());
    so.attachBudget(Budget(800.0, 300.0, 3));
    REQUIRE(so.budget().has_value());
    CHECK(so.budget()->total() == Catch::Approx(1100.0));
    CHECK(so.budget()->deadline() == 3);
}

TEST_CASE("ServiceOrder::attachBudget fora de PendingBudget lanca logic_error e nao anexa",
          "[unit][service_order]") {
    ServiceOrder so = ServiceOrder{validOpening(), 7};
    so.transition(OrderStatus::RejectedLackOfStock, 5);
    CHECK_THROWS_AS(so.attachBudget(Budget(1.0, 1.0, 1)), std::logic_error);
    CHECK(!so.budget().has_value());
}

TEST_CASE("ServiceOrder: copia e independente da original", "[unit][service_order]") {
    ServiceOrder a = ServiceOrder{validOpening(), 7};
    ServiceOrder b = a;
    b.transition(OrderStatus::PendingAcceptance, 5);
    CHECK(a.state() == OrderStatus::PendingBudget);
    CHECK(a.history().empty());
}
TEST_CASE("ServiceOrder preserva valores compostos ao copiar, atribuir e mover", "[canonical]") {
    ServiceOrder original(validOpening(), 7);
    original.assignId(42);
    original.attachBudget(Budget(2.5, 3.25, 4));
    original.transition(OrderStatus::PendingAcceptance, 5);
    ServiceOrder copied(original);
    ServiceOrder assigned;
    assigned = copied;
    const auto& alias = assigned;
    assigned = alias;
    ServiceOrder moved(std::move(assigned));
    assigned = std::move(moved);
    REQUIRE(assigned.budget());
    CHECK(assigned.budget()->total() == 5.75);
    REQUIRE(assigned.history().size() == 1);
    CHECK(assigned.history().front().instant() == original.history().front().instant());
    CHECK(assigned.history().front().responsibleId() == 5);
    CHECK(assigned.parts().front().description() == original.parts().front().description());
    CHECK(assigned.parts().data() != original.parts().data());
    CHECK(assigned.history().data() != original.history().data());
    assigned.assignId(11);
    CHECK(original.id() == 42);
}
