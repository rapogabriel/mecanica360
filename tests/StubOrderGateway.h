/**
 * @file StubOrderGateway.h
 * @brief Dublê de `gui::OrderGateway` para testar as telas sem negócio nem persistência.
 */

#pragma once

#include <expected>
#include <optional>
#include <vector>

#include "gui/OrderGateway.h"

/// @brief Registra as chamadas recebidas e devolve resultados configuráveis.
class StubOrderGateway : public mecanica360::gui::OrderGateway {
public:
    using Error = mecanica360::OrderError;

    // Resultados configuráveis (por padrão, tudo é negado).
    std::expected<int, Error> openResult{std::unexpected(Error::AcessDenied)};

    // Registro das chamadas.
    int openCalls = 0;
    std::optional<mecanica360::User> lastUser;
    mecanica360::OpeningData lastData;

    std::expected<int, Error> openSO(const mecanica360::User& user,
                                     const mecanica360::OpeningData& data) override {
        ++openCalls;
        lastUser = user;
        lastData = data;
        return openResult;
    }

    std::expected<std::vector<mecanica360::ServiceOrder>, Error> searchNewSO(
        const mecanica360::User&) override {
        return std::unexpected(Error::AcessDenied);
    }

    std::expected<void, Error> sendBudget(const mecanica360::User&, int,
                                          const mecanica360::Budget&) override {
        return std::unexpected(Error::AcessDenied);
    }

    std::expected<void, Error> rejectDueLackOfStock(const mecanica360::User&, int) override {
        return std::unexpected(Error::AcessDenied);
    }

    std::expected<std::vector<mecanica360::ServiceOrder>, Error> checkSO(
        const mecanica360::User&) override {
        return std::unexpected(Error::AcessDenied);
    }

    std::expected<mecanica360::ServiceOrder, Error> checkSOById(const mecanica360::User&,
                                                                int) override {
        return std::unexpected(Error::AcessDenied);
    }

    std::expected<std::vector<mecanica360::ServiceOrder>, Error> listRejectedDueLackOfStock(
        const mecanica360::User&) override {
        return std::unexpected(Error::AcessDenied);
    }
};
