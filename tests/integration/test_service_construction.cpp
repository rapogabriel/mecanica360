// Tarefa #13: ServiceOrderService (construtor e injecao do repositorio).
#include <catch2/catch_test_macros.hpp>

#include <type_traits>

#ifdef M360_BUSINESS_ONLY
#include "FakeRepository.h"
#endif
#include "../Fixtures.h"
#include "ServiceOrderApi.h"

using namespace fx;

static_assert(std::is_abstract_v<IServiceOrderService>);

namespace {
std::unique_ptr<ServiceOrderRepository> repositoryForConstructionTest() {
#ifdef M360_BUSINESS_ONLY
    return std::make_unique<FakeRepository>();
#else
    return memoryRepository();
#endif
}
}  // namespace

TEST_CASE("Service: usa o repositorio injetado (le dados ja existentes)", "[service]") {
    auto repo = repositoryForConstructionTest();
    const int id = seed(*repo, 10, 7);
    std::unique_ptr<IServiceOrderService> service = defaultServiceFactory().create(*repo);
    REQUIRE(service);
    IServiceOrderService& serviceRef = *service;
    auto r = serviceRef.checkSOById(manager(), id);
    REQUIRE(r.has_value());
    CHECK(r->id() == id);
}

TEST_CASE("Service: contrato atende chamadas por referencia e ponteiro da interface", "[service]") {
    auto repo = repositoryForConstructionTest();
    std::unique_ptr<IServiceOrderService> service = defaultServiceFactory().create(*repo);
    REQUIRE(service);

    IServiceOrderService* servicePtr = service.get();
    IServiceOrderService& serviceRef = *servicePtr;
    auto id = serviceRef.openSO(mechanic(), validOpening());

    REQUIRE(id.has_value());
    CHECK(servicePtr->checkSOById(manager(), *id).has_value());
}

TEST_CASE("Service: grava no repositorio injetado", "[service]") {
    auto repo = repositoryForConstructionTest();
    auto service = defaultServiceFactory().create(*repo);
    auto id = service->openSO(mechanic(), validOpening());
    REQUIRE(id.has_value());
    CHECK(repo->findById(*id).has_value());
    CHECK(repo->listAll().size() == 1);
}

TEST_CASE("Service: dois servicos sobre o mesmo repositorio compartilham os dados", "[service]") {
    auto repo = repositoryForConstructionTest();
    auto a = defaultServiceFactory().create(*repo);
    auto b = defaultServiceFactory().create(*repo);
    auto id = a->openSO(mechanic(), validOpening());
    REQUIRE(id.has_value());
    CHECK(b->checkSOById(manager(), *id).has_value());
}

TEST_CASE("Service: servicos com repositorios distintos sao isolados", "[service]") {
    auto repo1 = repositoryForConstructionTest();
    auto repo2 = repositoryForConstructionTest();
    auto a = defaultServiceFactory().create(*repo1);
    auto b = defaultServiceFactory().create(*repo2);
    auto id = a->openSO(mechanic(), validOpening());
    REQUIRE(id.has_value());
    CHECK(repo2->listAll().empty());
    auto r = b->checkSOById(manager(), *id);
    REQUIRE(!r.has_value());
    CHECK(r.error() == OrderError::ServiceOrderNotFound);
}
