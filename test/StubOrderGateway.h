/**
 * @file StubOrderGateway.h
 * @brief Dublê de `gui::OrderGateway` para testar as telas sem negócio nem persistência.
 */

#pragma once

#include <expected>
#include <optional>
#include <vector>

#include "gui/OrderGateway.h"

/// @brief Registra as chamadas recebidas e devolve resultados configuráveis (padrão: acesso negado).
class StubOrderGateway : public mecanica360::gui::OrderGateway {
public:
    using Error = mecanica360::OrderError;
    using Orders = std::vector<mecanica360::ServiceOrder>;

    // Resultados configuráveis.
    std::expected<int, Error> openResult{std::unexpected(Error::AcessDenied)};
    std::expected<Orders, Error> searchResult{std::unexpected(Error::AcessDenied)};
    std::expected<void, Error> sendBudgetResult{std::unexpected(Error::AcessDenied)};
    std::expected<void, Error> rejectResult{std::unexpected(Error::AcessDenied)};
    std::expected<Orders, Error> checkResult{std::unexpected(Error::AcessDenied)};
    std::expected<mecanica360::ServiceOrder, Error> byIdResult{std::unexpected(Error::AcessDenied)};
    std::expected<Orders, Error> rejectedListResult{std::unexpected(Error::AcessDenied)};

    // Registro das chamadas.
    int openCalls = 0;
    int searchCalls = 0;
    int sendBudgetCalls = 0;
    int rejectCalls = 0;
    int checkCalls = 0;
    int byIdCalls = 0;
    int rejectedListCalls = 0;
    int lastSoId = 0;
    std::optional<mecanica360::User> lastUser;
    mecanica360::OpeningData lastData;
    std::optional<mecanica360::Budget> lastBudget;

    std::expected<int, Error> openSO(const mecanica360::User& user,
                                     const mecanica360::OpeningData& data) override {
        ++openCalls;
        lastUser = user;
        lastData = data;
        return openResult;
    }

    std::expected<Orders, Error> searchNewSO(const mecanica360::User& user) override {
        ++searchCalls;
        lastUser = user;
        return searchResult;
    }

    std::expected<void, Error> sendBudget(const mecanica360::User& user, int soId,
                                          const mecanica360::Budget& budget) override {
        ++sendBudgetCalls;
        lastUser = user;
        lastSoId = soId;
        lastBudget = budget;
        return sendBudgetResult;
    }

    std::expected<void, Error> rejectDueLackOfStock(const mecanica360::User& user,
                                                    int soId) override {
        ++rejectCalls;
        lastUser = user;
        lastSoId = soId;
        return rejectResult;
    }

    std::expected<Orders, Error> checkSO(const mecanica360::User& user) override {
        ++checkCalls;
        lastUser = user;
        return checkResult;
    }

    std::expected<mecanica360::ServiceOrder, Error> checkSOById(const mecanica360::User& user,
                                                                int soId) override {
        ++byIdCalls;
        lastUser = user;
        lastSoId = soId;
        return byIdResult;
    }

    std::expected<Orders, Error> listRejectedDueLackOfStock(
        const mecanica360::User& user) override {
        ++rejectedListCalls;
        lastUser = user;
        return rejectedListResult;
    }
};
