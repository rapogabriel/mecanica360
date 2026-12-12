/**
 * @file TemporaryTestDirectory.h
 * @brief Reserva e remove diretórios para testes de serialização e bancos descartáveis.
 */

#pragma once

#include <atomic>
#include <chrono>
#include <filesystem>
#include <stdexcept>
#include <string>

namespace unit_test {

class TemporaryTestDirectory {
public:
    TemporaryTestDirectory() {
        static std::atomic<unsigned long long> sequence{0};
        const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path = std::filesystem::temp_directory_path() /
               ("m360-unit-" + std::to_string(timestamp) + "-" +
                std::to_string(sequence.fetch_add(1, std::memory_order_relaxed)));
        if (!std::filesystem::create_directory(path)) {
            throw std::runtime_error("nao foi possivel criar diretorio temporario de teste");
        }
    }

    ~TemporaryTestDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path, error);
    }

    TemporaryTestDirectory(const TemporaryTestDirectory&) = delete;
    TemporaryTestDirectory& operator=(const TemporaryTestDirectory&) = delete;

    std::filesystem::path path;
};

}  // namespace unit_test
