// CU-04 (checkSO, checkSOById e listRejectedDueLackOfStock): Cenarios CT-04.1 a CT-04.11.
#include <algorithm>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "FunctionalContext.h"

using namespace fx;

SCENARIO("CT-04.1 - Lista do gerente", "[func][cu04]") {
    const auto backend = GENERATE(RepositoryKind::Memory, RepositoryKind::Sqlite);
    CAPTURE(backend);
    GIVEN("um gerente autenticado e ordens de clientes e mecanicos diferentes nos estados "
          "pendente, enviada e recusada") {
        FunctionalContext context(backend);
        auto& service = context.service();
        const int a = seed(context.repository(), 10, 7, OrderStatus::PendingBudget);
        const int b = seed(context.repository(), 11, 8, OrderStatus::PendingAcceptance);
        const int c = seed(context.repository(), 12, 9, OrderStatus::RejectedLackOfStock);

        WHEN("o gerente solicita a listagem geral") {
            auto r = service.checkSO(manager());

            THEN("todas as ordens sao apresentadas, inclusive as recusadas") {
                REQUIRE(r.has_value());
                CHECK((ids(*r) == std::vector<int>{a, b, c}));
            }
        }
    }
}

SCENARIO("CT-04.2 - Lista do cliente", "[func][cu04]") {
    const auto backend = GENERATE(RepositoryKind::Memory, RepositoryKind::Sqlite);
    CAPTURE(backend);
    GIVEN("o cliente 10 com duas OS proprias nao recusadas, uma recusada e uma OS de outro "
          "cliente") {
        FunctionalContext context(backend);
        auto& service = context.service();
        const int own1 = seed(context.repository(), 10, 7, OrderStatus::PendingBudget);
        const int own2 = seed(context.repository(), 10, 8, OrderStatus::PendingAcceptance);
        const int ownRejected = seed(context.repository(), 10, 7, OrderStatus::RejectedLackOfStock);
        const int other = seed(context.repository(), 11, 7, OrderStatus::PendingBudget);

        WHEN("o cliente 10 solicita sua lista") {
            auto r = service.checkSO(customer(10));

            THEN("so aparecem as duas OS proprias nao recusadas; nem a recusada nem as alheias "
                 "sao reveladas") {
                REQUIRE(r.has_value());
                const auto got = ids(*r);
                CHECK((got == std::vector<int>{own1, own2}));
                CHECK(!std::ranges::contains(got, ownRejected));
                CHECK(!std::ranges::contains(got, other));
            }
        }
    }
}

SCENARIO("CT-04.3 - Lista do mecanico", "[func][cu04]") {
    const auto backend = GENERATE(RepositoryKind::Memory, RepositoryKind::Sqlite);
    CAPTURE(backend);
    GIVEN("o mecanico 7 que abriu ordens em estados diferentes e outro mecanico que abriu outras "
          "OS") {
        FunctionalContext context(backend);
        auto& service = context.service();
        const int a = seed(context.repository(), 10, 7, OrderStatus::PendingBudget);
        const int b = seed(context.repository(), 11, 7, OrderStatus::PendingAcceptance);
        const int c = seed(context.repository(), 12, 7, OrderStatus::RejectedLackOfStock);
        seed(context.repository(), 10, 8, OrderStatus::PendingBudget);

        WHEN("o mecanico 7 solicita sua lista") {
            auto r = service.checkSO(mechanic(7));

            THEN("a lista traz somente as OS abertas pelo mecanico 7, inclusive as recusadas") {
                REQUIRE(r.has_value());
                CHECK((ids(*r) == std::vector<int>{a, b, c}));
            }
        }
    }
}

SCENARIO("CT-04.4 - Almoxarife na lista geral", "[func][cu04]") {
    const auto backend = GENERATE(RepositoryKind::Memory, RepositoryKind::Sqlite);
    CAPTURE(backend);
    GIVEN("um almoxarife autenticado e ordens registradas") {
        FunctionalContext context(backend);
        auto& service = context.service();
        seed(context.repository(), 10, 7);

        WHEN("ele solicita a lista geral de acompanhamento") {
            auto r = service.checkSO(stockroom());

            THEN("o sistema nega o acesso a listagem geral") {
                REQUIRE(!r.has_value());
                CHECK(r.error() == OrderError::AcessDenied);
            }
        }
    }
}

SCENARIO("CT-04.5 - Numero visivel", "[func][cu04]") {
    const auto backend = GENERATE(RepositoryKind::Memory, RepositoryKind::Sqlite);
    CAPTURE(backend);
    GIVEN("uma OS do cliente 10, nao recusada") {
        FunctionalContext context(backend);
        auto& service = context.service();
        const int id = seed(context.repository(), 10, 7, OrderStatus::PendingAcceptance);

        WHEN("o cliente 10 consulta seu numero") {
            auto r = service.checkSOById(customer(10), id);

            THEN("o sistema apresenta dados e estado dessa OS") {
                REQUIRE(r.has_value());
                CHECK(r->id() == id);
                CHECK(r->clientId() == 10);
                CHECK(r->state() == OrderStatus::PendingAcceptance);
                CHECK(r->vehicle().plate() == "ABC1D23");
                CHECK(r->diagnosis() == "freios desgastados");
            }
        }
    }
}

SCENARIO("CT-04.6 - Numero nao visivel", "[func][cu04]") {
    const auto backend = GENERATE(RepositoryKind::Memory, RepositoryKind::Sqlite);
    CAPTURE(backend);
    GIVEN("um cliente que conhece o numero de uma OS de terceiro e da propria OS recusada por "
          "estoque") {
        FunctionalContext context(backend);
        auto& service = context.service();
        const int third = seed(context.repository(), 11, 7, OrderStatus::PendingBudget);
        const int ownRejected = seed(context.repository(), 10, 7, OrderStatus::RejectedLackOfStock);

        WHEN("ele consulta cada numero em tentativas separadas") {
            auto r1 = service.checkSOById(customer(10), third);
            auto r2 = service.checkSOById(customer(10), ownRejected);

            THEN("o sistema nega acesso aos detalhes em ambas as situacoes") {
                REQUIRE(!r1.has_value());
                CHECK(r1.error() == OrderError::AcessDenied);
                REQUIRE(!r2.has_value());
                CHECK(r2.error() == OrderError::AcessDenied);
            }
        }
    }
}

SCENARIO("CT-04.7 - Numero inexistente", "[func][cu04]") {
    const auto backend = GENERATE(RepositoryKind::Memory, RepositoryKind::Sqlite);
    CAPTURE(backend);
    GIVEN("um gerente autenticado e nenhuma OS de numero 999") {
        FunctionalContext context(backend);
        auto& service = context.service();
        seed(context.repository(), 10, 7);

        WHEN("o gerente consulta o numero 999") {
            auto r = service.checkSOById(manager(), 999);

            THEN("o sistema informa OS nao encontrada") {
                REQUIRE(!r.has_value());
                CHECK(r.error() == OrderError::ServiceOrderNotFound);
            }
        }
    }
}

SCENARIO("CT-04.8 - Relacao de recusas", "[func][cu04]") {
    const auto backend = GENERATE(RepositoryKind::Memory, RepositoryKind::Sqlite);
    CAPTURE(backend);
    GIVEN("um gerente autenticado e ordens recusadas e em outros estados") {
        FunctionalContext context(backend);
        auto& service = context.service();
        seed(context.repository(), 10, 7, OrderStatus::PendingBudget);
        seed(context.repository(), 10, 7, OrderStatus::PendingAcceptance);
        const int r1 = seed(context.repository(), 10, 7, OrderStatus::RejectedLackOfStock);
        const int r2 = seed(context.repository(), 11, 8, OrderStatus::RejectedLackOfStock);

        WHEN("o gerente solicita a lista especifica de recusas por estoque") {
            auto r = service.listRejectedDueLackOfStock(manager());

            THEN("somente ordens no estado Recusada por falta de estoque sao apresentadas") {
                REQUIRE(r.has_value());
                CHECK((ids(*r) == std::vector<int>{r1, r2}));
                for (const auto& so : *r) CHECK(so.state() == OrderStatus::RejectedLackOfStock);
            }
        }
    }
}

SCENARIO("CT-04.9 - Recusas sem permissao", "[func][cu04]") {
    const auto backend = GENERATE(RepositoryKind::Memory, RepositoryKind::Sqlite);
    CAPTURE(backend);
    GIVEN("um cliente autenticado") {
        FunctionalContext context(backend);
        auto& service = context.service();
        seed(context.repository(), 10, 7, OrderStatus::RejectedLackOfStock);

        WHEN("o cliente realiza a consulta especifica de ordens recusadas") {
            auto r = service.listRejectedDueLackOfStock(customer());

            THEN("o sistema nega a consulta por falta de permissao") {
                REQUIRE(!r.has_value());
                CHECK(r.error() == OrderError::AcessDenied);
            }
        }
    }
}

SCENARIO("CT-04.10 - Somente leitura", "[func][cu04]") {
    const auto backend = GENERATE(RepositoryKind::Memory, RepositoryKind::Sqlite);
    CAPTURE(backend);
    GIVEN("uma OS que ja possui estado, orcamento e historico previamente registrados") {
        FunctionalContext context(backend);
        auto& service = context.service();
        const int id = seed(context.repository(), 10, 7, OrderStatus::PendingAcceptance);
        const auto before = snapOf(service, id);
        const std::time_t instant = service.checkSOById(manager(), id)->history()[0].instant();

        WHEN("um usuario autorizado consulta listas e detalhes dessa OS") {
            (void)service.checkSO(manager());
            (void)service.checkSOById(manager(), id);
            (void)service.checkSO(customer(10));
            (void)service.checkSOById(customer(10), id);

            THEN("todos os dados permanecem iguais apos a consulta") {
                CHECK(service.checkSO(manager()).value().size() == 1);
                CHECK(snapOf(service, id) == before);
                CHECK(service.checkSOById(manager(), id)->history()[0].instant() == instant);
                REQUIRE(service.checkSOById(manager(), id)->budget().has_value());
                CHECK(service.checkSOById(manager(), id)->budget()->total() == Catch::Approx(1100.0));
            }
        }
    }
}

SCENARIO("CT-04.11 - Numero pelo almoxarife", "[func][cu04]") {
    const auto backend = GENERATE(RepositoryKind::Memory, RepositoryKind::Sqlite);
    CAPTURE(backend);
    GIVEN("um almoxarife autenticado e uma OS em Orcamento pendente e outra em Pendente "
          "aceitacao") {
        FunctionalContext context(backend);
        auto& service = context.service();
        const int pendingBudget = seed(context.repository(), 10, 7, OrderStatus::PendingBudget);
        const int pendingAcceptance = seed(context.repository(), 10, 7, OrderStatus::PendingAcceptance);

        WHEN("o almoxarife tenta consultar cada identificador") {
            auto ok = service.checkSOById(stockroom(), pendingBudget);
            auto denied = service.checkSOById(stockroom(), pendingAcceptance);

            THEN("o sistema exibe apenas a OS em Orcamento pendente e nega acesso a OS em "
                 "Pendente aceitacao") {
                REQUIRE(ok.has_value());
                CHECK(ok->id() == pendingBudget);
                REQUIRE(!denied.has_value());
                CHECK(denied.error() == OrderError::AcessDenied);
            }
        }
    }
}
