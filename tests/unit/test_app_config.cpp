#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
#include <type_traits>

#include "AppConfig.h"

using namespace mecanica360;

TEST_CASE("AppConfig tem instancia unica e padroes explicitos", "[config]") {
    static_assert(!std::is_copy_constructible_v<AppConfig>);
    static_assert(!std::is_copy_assignable_v<AppConfig>);
    CHECK(&AppConfig::instance() == &AppConfig::instance());
    const ApplicationSettings defaults;
    CHECK(defaults.repository == RepositoryKind::Sqlite);
    CHECK(defaults.sqlitePath == "mecanica360.db");
    CHECK(defaults.brand == "Mecânica360");
}

TEST_CASE("AppConfig valida e conserva snapshots independentes", "[config]") {
    auto& config = AppConfig::instance();
    struct Restore {
        ApplicationSettings settings;
        ~Restore() { AppConfig::instance().configure(std::move(settings)); }
    } restore{config.snapshot()};
    auto custom = restore.settings;
    custom.repository = RepositoryKind::Sqlite;
    custom.sqlitePath = "outra oficina.db";
    config.configure(custom);
    const auto snapshot = config.snapshot();
    CHECK(snapshot.repository == RepositoryKind::Sqlite);
    CHECK(snapshot.sqlitePath == "outra oficina.db");
    custom.sqlitePath.clear();
    CHECK_THROWS_AS(config.configure(custom), std::invalid_argument);
    CHECK(config.snapshot().sqlitePath == snapshot.sqlitePath);
    custom.repository = static_cast<RepositoryKind>(999);
    CHECK_THROWS_AS(config.configure(custom), std::invalid_argument);
}
