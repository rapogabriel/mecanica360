#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <stdexcept>

#include "FileRepository.hpp"
#include "../Fixtures.h"
#include "../TemporaryDirectory.h"

using namespace fx;

TEST_CASE("FileRepository preserva dados quando o indice fica inacessivel", "[file-integrity]") {
    TemporaryDirectory dir;
    auto data = dir.path / "orders.dat";
    auto index = dir.path / "orders.idx";
    auto backup = dir.path / "saved.idx";
    FileRepository repo(data.string(), index.string());
    const int id = seed(repo, 10, 7);
    auto order = repo.findById(id).value();
    order.transition(OrderStatus::RejectedLackOfStock, 5);
    const auto size = std::filesystem::file_size(data);
    std::filesystem::rename(index, backup);
    std::filesystem::create_directory(index);

    CHECK_THROWS_AS(seed(repo, 20, 7), std::runtime_error);
    CHECK_THROWS_AS(repo.update(order), std::runtime_error);
    CHECK(std::filesystem::file_size(data) == size);

    std::filesystem::remove(index);
    std::filesystem::rename(backup, index);
    FileRepository reopened(data.string(), index.string());
    REQUIRE(reopened.findById(id));
    CHECK(reopened.findById(id)->state() == OrderStatus::PendingBudget);
    CHECK(reopened.listAll().size() == 1);
    CHECK(seed(reopened, 20, 7) == id + 1);
}

TEST_CASE("FileRepository recusa recriar indice perdido sobre dados existentes", "[file-integrity]") {
    TemporaryDirectory dir;
    const auto data = dir.path / "orders.dat";
    const auto index = dir.path / "orders.idx";
    const auto backup = dir.path / "saved.idx";
    FileRepository repo(data.string(), index.string());
    const int id = seed(repo, 10, 7);
    const auto size = std::filesystem::file_size(data);
    std::filesystem::rename(index, backup);
    CHECK_THROWS_AS(seed(repo, 20, 7), std::runtime_error);
    CHECK_FALSE(std::filesystem::exists(index));
    CHECK(std::filesystem::file_size(data) == size);
    std::filesystem::rename(backup, index);
    CHECK(repo.findById(id)->clientId() == 10);
    CHECK(seed(repo, 20, 7) == id + 1);
}

TEST_CASE("FileRepository detecta truncamento do índice em consultas", "[file-integrity]") {
    TemporaryDirectory dir;
    const auto data = dir.path / "orders.dat";
    const auto index = dir.path / "orders.idx";
    FileRepository repo(data.string(), index.string());
    const int id = seed(repo, 10, 7);
    REQUIRE(seed(repo, 20, 7) == id + 1);
    const auto length = std::filesystem::file_size(index);
    std::filesystem::resize_file(index, length - 1);

    CHECK_THROWS_AS(repo.findById(id), std::runtime_error);
    CHECK_THROWS_AS(repo.listAll(), std::runtime_error);
    CHECK_THROWS_AS(repo.listByCustomer(10), std::runtime_error);
}
