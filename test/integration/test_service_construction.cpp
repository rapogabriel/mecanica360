/**
 * @file test_service_construction.cpp
 * @brief Verifica injeção, compartilhamento de repositórios e seleção de políticas pelo cliente.
 */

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

/** @brief O cliente seleciona a política pelo tipo e reutiliza as mesmas bibliotecas. */
TEST_CASE("O cliente escolhe a política do serviço em compilação", "[service][policy]") {
    auto repository = repositoryForConstructionTest();
    auto restricted = makeServiceFactory<DefaultServicePolicy>()->create(*repository);
    auto permissive = makeServiceFactory<ExampleOpenAccessPolicy>()->create(*repository);
    const auto denied = restricted->openSO(customer(), validOpening());
    REQUIRE_FALSE(denied);
    CHECK(denied.error() == OrderError::AcessDenied);
    REQUIRE(permissive->openSO(customer(), validOpening()));
}

namespace {
struct ImportedVehiclesOnly {
    static std::expected<void, OrderError> validate(const OpeningData& data) {
        if (data.vehicle.plate() != "IMP1234") {
            return std::unexpected(OrderError::InvalidData);
        }
        return {};
    }
};

struct RejectAllBudgets {
    static std::expected<void, OrderError> validate(const Budget&) {
        return std::unexpected(OrderError::InvalidData);
    }
};

struct ReadOnlyAccess {
    static bool allows(const User&, Operation operation) {
        return operation == Operation::Find || operation == Operation::List;
    }

    static bool canView(const User&, const ServiceOrder&) {
        return false;
    }
};
}  // namespace

SCENARIO("Clientes selecionam políticas de abertura e orçamento pelo tipo", "[service][policies]") {
    GIVEN("o mesmo repositório e dois serviços configurados na compilação") {
        auto repository = repositoryForConstructionTest();
        auto defaults = makeServiceFactory<>()->create(*repository);
        auto custom = makeServiceFactory<ImportedVehiclesOnly, RejectAllBudgets>()->create(*repository);

        WHEN("as mesmas operações são encaminhadas a ambos os serviços") {
            auto ordinary = validOpening();
            auto ordinaryId = defaults->openSO(mechanic(), ordinary);
            const auto denied = custom->openSO(mechanic(), ordinary);

            auto imported = ordinary;
            imported.vehicle = Vehicle("IMP1234", "Gol", 2015);
            const auto importedId = custom->openSO(mechanic(), imported);

            THEN("cada serviço aplica suas políticas e o orçamento inválido preserva a ordem") {
                REQUIRE(ordinaryId.has_value());
                REQUIRE(!denied.has_value());
                CHECK(denied.error() == OrderError::InvalidData);
                REQUIRE(importedId.has_value());

                const Budget budget(100, 200, 3);
                REQUIRE(defaults->sendBudget(stockroom(), *ordinaryId, budget).has_value());
                const auto rejected = custom->sendBudget(stockroom(), *importedId, budget);
                REQUIRE(!rejected.has_value());
                CHECK(rejected.error() == OrderError::InvalidData);
                const auto pending = repository->findById(*importedId);
                REQUIRE(pending.has_value());
                CHECK(pending->state() == OrderStatus::PendingBudget);
            }
        }
    }
}

SCENARIO("Cliente seleciona autorização e visibilidade pelo tipo", "[service][policies]") {
    GIVEN("uma ordem existente e um serviço com visibilidade restrita") {
        auto repository = repositoryForConstructionTest();
        const auto id = seed(*repository, 10, 7);
        auto service = makeServiceFactory<void, void, ReadOnlyAccess>()->create(*repository);

        WHEN("o gerente lista a ordem e o mecânico tenta abrir outra") {
            const auto listed = service->checkSO(manager());
            const auto opened = service->openSO(mechanic(), validOpening());

            THEN("a consulta é filtrada e a escrita é proibida") {
                REQUIRE(listed.has_value());
                CHECK(listed->empty());
                REQUIRE(!opened.has_value());
                CHECK(opened.error() == OrderError::AcessDenied);
                CHECK(repository->listAll().size() == 1);
                CHECK(repository->findById(id).has_value());
            }
        }
    }
}
