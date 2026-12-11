#ifdef M360_GUI_CLIENT
/// @file main.cpp
/// @brief Entradas dos clientes console e Qt Mecânica360.
///
/// Este executável usa somente os cabeçalhos públicos (`GuiViewFactory.h` e
/// `ServiceOrderApi.h`) e as bibliotecas dinâmicas `gui`, `dataAccess` e `logicaNegocio`.
/// Ele não instancia repositório, serviço nem telas: fornece a fábrica de visões e a
/// configuração, e o framework conduz o fluxo por `runApplication` (inversão de controle).
///
/// `M360_GUI_CLIENT` seleciona o cliente Qt; sem a macro, compila o cliente console.

#include <QApplication>
#include <QLatin1String>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

#include "GuiViewFactory.h"
#include "ServiceOrderApi.h"

namespace {

void printUsage() {
    std::cout << "Uso: app_gui [opções]\n"
                 "  --sqlite CAMINHO   usa o banco SQLite em CAMINHO (padrão: mecanica360.db)\n"
                 "  --memory           usa o repositório em memória (nada é gravado em disco)\n"
                 "  --company NOME     nome da empresa exibido na janela\n"
                 "  --brand MARCA      marca exibida na janela\n"
                 "  --smoke            abre a aplicação e encerra em seguida (verificação em CI)\n"
                 "  --help             mostra esta ajuda\n";
}

}  // namespace

int main(int argc, char** argv) {
    QApplication application(argc, argv);
    mecanica360::ApplicationSettings settings;
    bool smoke = false;

    try {
        const QStringList args = application.arguments().mid(1);
        for (qsizetype i = 0; i < args.size(); ++i) {
            const QString& option = args[i];
            const auto value = [&]() -> std::string {
                if (++i >= args.size()) {
                    throw std::invalid_argument("Faltou o valor de " + option.toStdString());
                }
                return args[i].toStdString();
            };
            if (option == QLatin1String("--help")) {
                printUsage();
                return 0;
            } else if (option == QLatin1String("--smoke")) {
                smoke = true;
            } else if (option == QLatin1String("--memory")) {
                settings.repository = mecanica360::RepositoryKind::Memory;
            } else if (option == QLatin1String("--sqlite")) {
                settings.repository = mecanica360::RepositoryKind::Sqlite;
                settings.sqlitePath = value();
            } else if (option == QLatin1String("--company")) {
                settings.companyName = value();
            } else if (option == QLatin1String("--brand")) {
                settings.brand = value();
            } else {
                throw std::invalid_argument("Opção inválida: " + option.toStdString());
            }
        }

        if (smoke) {
            QTimer::singleShot(0, &application, &QApplication::quit);
        }
        return mecanica360::runApplication(mecanica360::qtViewFactory(), settings);
    } catch (const std::invalid_argument& error) {
        std::cerr << error.what() << '\n';
        return 2;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

#else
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
            settings.sqlitePath = args[1];
            args = args.subspan(2);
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

#endif
