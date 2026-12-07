#include <iostream>
#include <span>
#include <stdexcept>
#include <string_view>

#include "ServiceOrderApi.h"
#include "presentation/Console.h"

int main(int argc, char** argv) {
    using namespace mecanica360;

    if (argc == 1 || (argc == 2 && std::string_view(argv[1]) == "--help")) {
        printUsage();
        return 0;
    }

    try {
        ApplicationSettings settings;
        std::span args(argv + 1, static_cast<std::size_t>(argc - 1));
        const std::string_view option = args.front();
        if (option == "--sqlite" && args.size() >= 3) {
            settings.repository = RepositoryKind::Sqlite;
            settings.sqlitePath = args[1];
            args = args.subspan(2);
        } else if (option == "--file" && args.size() >= 4) {
            settings.dataPath = args[1];
            settings.indexPath = args[2];
            args = args.subspan(3);
        } else if (option.starts_with("--")) {
            throw std::invalid_argument("Opção de persistência inválida");
        }
        AppConfig::instance().configure(std::move(settings));
        const auto configured = AppConfig::instance().snapshot();

        auto repository = defaultRepositoryFactory().create(configured);
        auto service = defaultServiceFactory().create(*repository);
        return runConsole(*service, args);
    } catch (const std::invalid_argument& error) {
        std::cerr << error.what() << '\n';
        return 2;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
