/**
 * @file test_app_config.cpp
 * @brief Testes unitários para a configuração global da aplicação (@ref mecanica360::AppConfig).
 * @details Valida o comportamento de Singleton, valores padrão de @ref mecanica360::ApplicationSettings,
 * isolamento de snapshots e tratamento de exceções para configurações inválidas.
 */

#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
#include <type_traits>

#include "AppConfig.h"

using namespace mecanica360;

/**
 * @test Verifica o padrão Singleton de AppConfig e os valores padrão de ApplicationSettings.
 * @details Garante em tempo de compilação que @ref AppConfig não é copiável nem atribuível por cópia,
 * confirma que chamadas consecutivas a @ref AppConfig::instance retornam o mesmo endereço de memória
 * e valida os valores iniciais explícitos de @ref ApplicationSettings.
 */
TEST_CASE("AppConfig tem instancia unica e padroes explicitos", "[unit][config]") {
    static_assert(!std::is_copy_constructible_v<AppConfig>);
    static_assert(!std::is_copy_assignable_v<AppConfig>);
    CHECK(&AppConfig::instance() == &AppConfig::instance());
    const ApplicationSettings defaults;
    CHECK(defaults.repository == RepositoryKind::Sqlite);
    CHECK(defaults.sqlitePath == "mecanica360.db");
    CHECK(defaults.brand == "Mecânica360");
}

/**
 * @test Verifica a validação de parâmetros e a integridade de snapshots em AppConfig.
 * @details Aplica configurações válidas e confirma que @ref AppConfig::snapshot retorna uma cópia
 * consistente. Em seguida, testa entradas inválidas (caminho SQLite vazio e @ref RepositoryKind
 * fora do intervalo), garantindo o lançamento de @c std::invalid_argument sem corromper o estado
 * anterior. Um guarda RAII restaura a configuração original ao final do teste.
 */
TEST_CASE("AppConfig valida e conserva snapshots independentes", "[unit][config]") {
    auto& config = AppConfig::instance();
    /// Guarda RAII para restaurar o estado original do Singleton ao sair do escopo.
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