/**
 * @file test_cu03_reject.cpp
 * @brief Cenários CU-03 nos backends memória e SQLite, pelo contrato do serviço.
 */
// CU-03 (rejectDueLackOfStock): Cenarios CT-03.1 a CT-03.4.
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <ctime>

#include "FunctionalContext.h"

using namespace fx;

/** @test Recusa uma ordem pendente com o Almoxarife. Confere estado, autor, ausência de orçamento e visibilidade. */
SCENARIO("CT-03.1 - Recusa valida", "[func][cu03]") {
    const auto backend = GENERATE(RepositoryKind::Memory, RepositoryKind::Sqlite);
    CAPTURE(backend);
    GIVEN("uma OS em Orcamento pendente, sem orcamento, e o almoxarife constatou falta de pecas") {
        FunctionalContext context(backend);
        auto& service = context.service();
        const int id = seed(context.repository(), 10, 7);

        WHEN("o almoxarife confirma a recusa") {
            const std::time_t before = std::time(nullptr);
            auto r = service.rejectDueLackOfStock(stockroom(5), id);
            const std::time_t after = std::time(nullptr);

            THEN("a OS fica Recusada por falta de estoque, sem orcamento, e seu historico recebe "
                 "uma mudanca com responsavel e instante") {
                REQUIRE(r.has_value());

                auto so = service.checkSOById(manager(), id);
                REQUIRE(so.has_value());
                CHECK(so->state() == OrderStatus::RejectedLackOfStock);
                CHECK(!so->budget().has_value());
                REQUIRE(so->history().size() == 1);
                const auto& h = so->history()[0];
                CHECK(h.previousState() == OrderStatus::PendingBudget);
                CHECK(h.newState() == OrderStatus::RejectedLackOfStock);
                CHECK(h.responsibleId() == 5);
                CHECK(h.instant() >= before);
                CHECK(h.instant() <= after);
            }
        }
    }
}

/** @test Tenta recusar com papel indevido e compara estado, orçamento e histórico antes e depois. */
SCENARIO("CT-03.2 - Recusa sem permissao", "[func][cu03]") {
    const auto backend = GENERATE(RepositoryKind::Memory, RepositoryKind::Sqlite);
    CAPTURE(backend);
    GIVEN("um mecanico autenticado que conhece uma OS em Orcamento pendente") {
        FunctionalContext context(backend);
        auto& service = context.service();
        const int id = seed(context.repository(), 10, 7);
        const auto before = snapOf(service, id);

        WHEN("o mecanico tenta recusa-la por falta de estoque") {
            auto r = service.rejectDueLackOfStock(mechanic(7), id);

            THEN("a operacao e negada e estado e historico da OS nao mudam") {
                REQUIRE(!r.has_value());
                CHECK(r.error() == OrderError::AcessDenied);
                CHECK(snapOf(service, id) == before);
            }
        }
    }
}

/** @test Tenta recusar ordens que já saíram da fila. Confere erro de estado e preservação dos dados. */
SCENARIO("CT-03.3 - Transicao proibida", "[func][cu03]") {
    const auto backend = GENERATE(RepositoryKind::Memory, RepositoryKind::Sqlite);
    CAPTURE(backend);
    GIVEN("um almoxarife autenticado e uma OS inicialmente em Pendente aceitacao ou ja Recusada "
          "por falta de estoque") {
        const OrderStatus states[] = {OrderStatus::PendingAcceptance,
                                      OrderStatus::RejectedLackOfStock};

        WHEN("o almoxarife solicita nova recusa") {
            THEN("a transicao e rejeitada e nao se acrescenta registro de historico") {
                for (OrderStatus s : states) {
                    FunctionalContext context(backend);
                    auto& service = context.service();
                    const int id = seed(context.repository(), 10, 7, s);
                    const auto before = snapOf(service, id);
                    auto r = service.rejectDueLackOfStock(stockroom(), id);
                    REQUIRE(!r.has_value());
                    CHECK(r.error() == OrderError::InvalidTransition);
                    CHECK(snapOf(service, id) == before);
                    CHECK(snapOf(service, id).historySize == 1);
                }
            }
        }
    }
}

/** @test Recusa um número que não existe. Confere o erro de inexistência sem introduzir registros. */
SCENARIO("CT-03.4 - OS inexistente", "[func][cu03]") {
    const auto backend = GENERATE(RepositoryKind::Memory, RepositoryKind::Sqlite);
    CAPTURE(backend);
    GIVEN("um almoxarife autenticado que indica numero que nao corresponde a qualquer OS") {
        FunctionalContext context(backend);
        auto& service = context.service();
        const int id = seed(context.repository(), 10, 7);
        const auto before = snapOf(service, id);

        WHEN("ele solicita a recusa por falta de estoque") {
            auto r = service.rejectDueLackOfStock(stockroom(), 999);

            THEN("o sistema informa que a OS nao existe e nao altera qualquer registro") {
                REQUIRE(!r.has_value());
                CHECK(r.error() == OrderError::ServiceOrderNotFound);
                CHECK(service.checkSO(manager()).value().size() == 1);
                CHECK(snapOf(service, id) == before);
            }
        }
    }
}
