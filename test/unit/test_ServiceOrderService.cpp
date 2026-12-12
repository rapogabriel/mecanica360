/**
 * @file test_ServiceOrderService.cpp
 * @brief Verifica regras de autorização e transição por operação com o repositório em memória injetado.
 */
#include <catch2/catch_test_macros.hpp>

#include "FakeRepository.h"
#include "IServiceOrderService.h"
#include "IServiceFactory.h"
#include "../Fixtures.h"

using namespace fx;

TEST_CASE("ServiceOrderService::openSO valida permissao e cria ordem", "[unit][ServiceOrderService]") {
    FakeRepository repository;
    auto service = defaultServiceFactory().create(repository);
    SECTION("mecanico abre OS") {
        const auto result = service->openSO(mechanic(), validOpening());
        REQUIRE(result);
        CHECK(repository.findById(*result).has_value());
    }
    SECTION("perfil sem permissao") {
        CHECK(service->openSO(customer(), validOpening()).error() == OrderError::AcessDenied);
        CHECK(repository.listAll().empty());
    }
    SECTION("dados invalidos") {
        auto opening = validOpening();
        opening.parts.clear();
        CHECK(service->openSO(mechanic(), opening).error() == OrderError::InvalidData);
    }
}

TEST_CASE("ServiceOrderService::searchNewSO lista OS pendentes", "[unit][ServiceOrderService]") {
    FakeRepository repository;
    seed(repository, 10, 7);
    seed(repository, 11, 8, OrderStatus::PendingAcceptance);
    auto service = defaultServiceFactory().create(repository);
    const auto result = service->searchNewSO(stockroom());
    REQUIRE(result);
    REQUIRE(result->size() == 1);
    CHECK(result->front().state() == OrderStatus::PendingBudget);
    CHECK(service->searchNewSO(manager()).error() == OrderError::AcessDenied);
}

TEST_CASE("ServiceOrderService::sendBudget atualiza somente uma OS elegivel", "[unit][ServiceOrderService]") {
    FakeRepository repository;
    const int id = seed(repository, 10, 7);
    auto service = defaultServiceFactory().create(repository);
    SECTION("orçamento válido") {
        CHECK(service->sendBudget(stockroom(), id, Budget(800.0, 300.0, 3)));
        CHECK(repository.findById(id)->state() == OrderStatus::PendingAcceptance);
    }
    SECTION("orçamento inválido preserva OS") {
        CHECK(service->sendBudget(stockroom(), id, Budget(-1.0, 300.0, 3)).error() ==
              OrderError::InvalidData);
        CHECK(repository.findById(id)->state() == OrderStatus::PendingBudget);
    }
    SECTION("ID ausente") {
        CHECK(service->sendBudget(stockroom(), 999, Budget(1.0, 1.0, 1)).error() ==
              OrderError::ServiceOrderNotFound);
    }
}

TEST_CASE("ServiceOrderService::rejectDueLackOfStock registra recusa", "[unit][ServiceOrderService]") {
    FakeRepository repository;
    const int id = seed(repository, 10, 7);
    auto service = defaultServiceFactory().create(repository);
    CHECK(service->rejectDueLackOfStock(stockroom(), id));
    CHECK(repository.findById(id)->state() == OrderStatus::RejectedLackOfStock);
}

TEST_CASE("ServiceOrderService::checkSO aplica visibilidade por perfil", "[unit][ServiceOrderService]") {
    FakeRepository repository;
    const int own = seed(repository, 10, 7);
    seed(repository, 11, 8);
    auto service = defaultServiceFactory().create(repository);
    CHECK(service->checkSO(customer(10), own)->clientId() == 10);
    CHECK(service->checkSO(customer(10)).value().size() == 1);
    CHECK(service->checkSO(mechanic(8)).value().size() == 1);
    CHECK(service->checkSO(manager()).value().size() == 2);
    CHECK(service->checkSO(stockroom()).error() == OrderError::AcessDenied);
}

TEST_CASE("ServiceOrderService::checkSOById e alias checkSO distinguem acesso", "[unit][ServiceOrderService]") {
    FakeRepository repository;
    const int id = seed(repository, 10, 7);
    auto service = defaultServiceFactory().create(repository);
    CHECK(service->checkSOById(customer(10), id)->id() == id);
    CHECK(service->checkSO(manager(), id)->id() == id);
    CHECK(service->checkSOById(customer(11), id).error() == OrderError::AcessDenied);
    CHECK(service->checkSOById(manager(), 999).error() == OrderError::ServiceOrderNotFound);
}

TEST_CASE("ServiceOrderService::listRejectedDueLackOfStock restringe perfil", "[unit][ServiceOrderService]") {
    FakeRepository repository;
    seed(repository, 10, 7, OrderStatus::RejectedLackOfStock);
    auto service = defaultServiceFactory().create(repository);
    const auto result = service->listRejectedDueLackOfStock(manager());
    REQUIRE(result);
    REQUIRE(result->size() == 1);
    CHECK(service->listRejectedDueLackOfStock(stockroom()).error() == OrderError::AcessDenied);
}
