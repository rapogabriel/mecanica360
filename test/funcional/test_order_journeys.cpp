/**
 * @file test_order_journeys.cpp
 * @brief Acompanha orçamento e recusa do cadastro até a consulta por diferentes perfis.
 */

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <functional>

#include "../Fixtures.h"
#include "ServiceOrderApi.h"

using namespace fx;

TEST_CASE("Integracao: fluxo completo - abrir, listar, enviar orcamento e acompanhar",
          "[func]") {
    GIVEN("mecânico 7 e cliente 10 em uma oficina sem ordens") {
        auto repo = memoryRepository();
        auto service = defaultServiceFactory().create(*repo);

        auto id = service->openSO(mechanic(7), validOpening(10));
        REQUIRE(id.has_value());

        auto novas = service->searchNewSO(stockroom());
        REQUIRE(novas.has_value());
        CHECK((ids(*novas) == std::vector<int>{*id}));
        CHECK(service->checkSOById(stockroom(), *id).has_value());

        WHEN("o almoxarife envia o orçamento da ordem pendente") {
            REQUIRE(service->sendBudget(stockroom(5), *id, Budget(800.0, 300.0, 3)).has_value());
            THEN("a fila perde a ordem e o cliente recebe o total e o histórico") {
                CHECK(service->searchNewSO(stockroom()).value().empty());

                auto cliente = service->checkSOById(customer(10), *id);
                REQUIRE(cliente.has_value());
                CHECK(cliente->state() == OrderStatus::PendingAcceptance);
                REQUIRE(cliente->budget().has_value());
                CHECK(cliente->budget()->total() == Catch::Approx(1100.0));
                CHECK(cliente->history().size() == 1);

                // Almoxarife deixa de enxergar a OS apos o envio
                CHECK(service->checkSOById(stockroom(), *id).error() == OrderError::AcessDenied);
            }
        }
    }
}

TEST_CASE("Integracao: fluxo de recusa aparece para gerente e mecanico, nao para o cliente",
          "[func]") {
    GIVEN("mecânico 7 e cliente 10 em uma oficina sem ordens") {
        auto repo = memoryRepository();
        auto service = defaultServiceFactory().create(*repo);
        auto id = service->openSO(mechanic(7), validOpening(10));
        REQUIRE(id.has_value());
        WHEN("o almoxarife recusa a ordem por falta de estoque") {
            REQUIRE(service->rejectDueLackOfStock(stockroom(5), *id).has_value());

            THEN("a recusa fica visível ao gerente e ao mecânico e oculta ao cliente") {
                CHECK((ids(service->listRejectedDueLackOfStock(manager()).value()) == std::vector<int>{*id}));
                CHECK((ids(service->checkSO(mechanic(7)).value()) == std::vector<int>{*id}));
                CHECK(service->checkSO(customer(10)).value().empty());
                CHECK(service->checkSOById(customer(10), *id).error() == OrderError::AcessDenied);
                // sem orcamento e com 1 registro de historico
                auto so = service->checkSOById(manager(), *id);
                REQUIRE(so.has_value());
                CHECK(!so->budget().has_value());
                CHECK(so->history().size() == 1);
            }
        }
    }
}
