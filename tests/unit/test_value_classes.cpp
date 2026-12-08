// Tarefa #4: classes de valor, User e Budget::total.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <type_traits>

#include "../Fixtures.h"

using namespace mecanica360;

TEST_CASE("Budget::total soma pecas e mao de obra", "[unit][value_classes]") {
    Budget b(800.0, 300.0, 3);
    CHECK(b.total() == Catch::Approx(1100.0));
    CHECK(b.partsValue() == Catch::Approx(800.0));
    CHECK(b.laborValue() == Catch::Approx(300.0));
    CHECK(b.deadline() == 3);
}

TEST_CASE("Budget::total com valores zero e decimais", "[unit][value_classes]") {
    CHECK(Budget(0.0, 0.0, 1).total() == Catch::Approx(0.0));
    CHECK(Budget(1e6, 0.5, 2).total() == Catch::Approx(1000000.5));
    CHECK(Budget(10.5, 0.25, 1).total() == Catch::Approx(10.75));
}

TEST_CASE("Vehicle guarda placa, modelo e ano", "[unit][value_classes]") {
    Vehicle v("ABC1D23", "Gol", 2015);
    CHECK(v.plate() == "ABC1D23");
    CHECK(v.model() == "Gol");
    CHECK(v.year() == 2015);
    Vehicle vazio;
    CHECK(vazio.plate().empty());
    CHECK(vazio.year() == 0);
}

TEST_CASE("NecessaryPart guarda descricao e quantidade", "[unit][value_classes]") {
    NecessaryPart p("pastilha", 4);
    CHECK(p.description() == "pastilha");
    CHECK(p.quantity() == 4);
}

TEST_CASE("StatusHistory guarda estados, responsavel e instante", "[unit][value_classes]") {
    StatusHistory h(OrderStatus::PendingBudget, OrderStatus::PendingAcceptance, 5, 1234);
    CHECK(h.previousState() == OrderStatus::PendingBudget);
    CHECK(h.newState() == OrderStatus::PendingAcceptance);
    CHECK(h.responsibleId() == 5);
    CHECK(h.instant() == 1234);
}

TEST_CASE("User expoe id, nome e perfil", "[unit][value_classes]") {
    User u(7, "Rayssa", Role::Mechanic);
    CHECK(u.id() == 7);
    CHECK(u.name() == "Rayssa");
    CHECK(u.role() == Role::Mechanic);
}

TEST_CASE("OpeningData permite preencher os dados do formulario", "[unit][value_classes]") {
    OpeningData d;
    d.clientId = 10;
    d.vehicle = Vehicle("ABC1D23", "Gol", 2015);
    d.diagnosis = "freios";
    d.parts.push_back(NecessaryPart("pastilha", 4));
    d.labor = 300.0;
    d.deadline = 3;
    CHECK(d.clientId == 10);
    CHECK(d.parts.size() == 1);
    CHECK(d.vehicle.model() == "Gol");
}

TEST_CASE("Enums de estado e erro possuem os valores do UML", "[unit][value_classes]") {
    CHECK(OrderStatus::PendingBudget != OrderStatus::PendingAcceptance);
    CHECK(OrderStatus::PendingAcceptance != OrderStatus::RejectedLackOfStock);
    CHECK(OrderError::AcessDenied != OrderError::InvalidData);
    CHECK(OrderError::ServiceOrderNotFound != OrderError::InvalidTransition);
}
namespace {
template<class T, class Check>
void checkValueSemantics(T original, T replacement, Check check) {
    T copy(original);
    replacement = copy;
    const T& alias = replacement;
    replacement = alias;
    T moved(std::move(replacement));
    replacement = std::move(moved);
    check(original, replacement);
}
}

TEST_CASE("Valores de dominio preservam os dados na copia, atribuicao e movimentacao",
          "[canonical]") {
    checkValueSemantics(fx::mechanic(), fx::manager(), [](const User& a, const User& b) {
        CHECK(a.id() == b.id());
        CHECK(a.role() == b.role());
        CHECK(a.name() == b.name());
    });
    checkValueSemantics(Vehicle("ABC", "Gol", 2015), Vehicle{}, [](const Vehicle& a, const Vehicle& b) {
        CHECK(a.plate() == b.plate());
        CHECK(a.model() == b.model());
        CHECK(a.year() == b.year());
    });
    checkValueSemantics(NecessaryPart("filtro", 3), NecessaryPart{},
                        [](const NecessaryPart& a, const NecessaryPart& b) {
        CHECK(a.description() == b.description());
        CHECK(a.quantity() == b.quantity());
    });
    checkValueSemantics(Budget(4.25, 6.5, 3), Budget{}, [](const Budget& a, const Budget& b) {
        CHECK(a.partsValue() == b.partsValue());
        CHECK(a.laborValue() == b.laborValue());
        CHECK(a.deadline() == b.deadline());
    });
    checkValueSemantics(StatusHistory(OrderStatus::PendingBudget, OrderStatus::PendingAcceptance, 5, 100),
                        StatusHistory{}, [](const StatusHistory& a, const StatusHistory& b) {
        CHECK(a.previousState() == b.previousState());
        CHECK(a.newState() == b.newState());
        CHECK(a.responsibleId() == b.responsibleId());
        CHECK(a.instant() == b.instant());
    });
    checkValueSemantics(fx::validOpening(), OpeningData{}, [](const OpeningData& a, OpeningData b) {
        CHECK(a.clientId == b.clientId);
        CHECK(a.vehicle.plate() == b.vehicle.plate());
        CHECK(a.diagnosis == b.diagnosis);
        CHECK(a.labor == b.labor);
        CHECK(a.deadline == b.deadline);
        CHECK(a.parts.data() != b.parts.data());
        b.parts.clear();
        CHECK(a.parts.size() == 1);
    });
}

TEST_CASE("OpeningData preserva valores padrão e construção completa", "[canonical][audit]") {
    CHECK_FALSE(std::is_aggregate_v<OpeningData>);
    CHECK_FALSE((std::is_convertible_v<int, OpeningData>));

    const OpeningData empty;
    CHECK(empty.clientId == 0);
    CHECK(empty.vehicle.plate().empty());
    CHECK(empty.diagnosis.empty());
    CHECK(empty.parts.empty());
    CHECK(empty.labor == 0);
    CHECK(empty.deadline == 0);

    const OpeningData data{10, Vehicle{"ABC1D23", "Gol", 2015}, "freios",
                           {NecessaryPart{"pastilha", 4}}, 125.5, 3};
    CHECK(data.clientId == 10);
    CHECK(data.vehicle.plate() == "ABC1D23");
    CHECK(data.vehicle.model() == "Gol");
    CHECK(data.vehicle.year() == 2015);
    CHECK(data.diagnosis == "freios");
    REQUIRE(data.parts.size() == 1);
    CHECK(data.parts[0].description() == "pastilha");
    CHECK(data.parts[0].quantity() == 4);
    CHECK(data.labor == 125.5);
    CHECK(data.deadline == 3);
}
