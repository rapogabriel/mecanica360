# Integração da entrega

Use `6d637670358150b94095bde3b3719b84fefee1a3` como referência da
comparação. Em 12/12/2026, fetch e ls-remote confirmaram a mesma revisão
no GitLab. As limitações descritas na seção de reorganização são históricas.
As origens das alterações aproveitadas constam em [Histórico](Historico.md).

O inventário lista caminhos relativos para adicionar, substituir ou mover.
O tema Doxygen tem revisão `46483f1e5a70ffb9ecd3b82d0a1cd1b24edf13da` e
continua sendo submódulo no repositório. O conteúdo disponível na árvore
de entrega serve à geração offline do HTML. Preserve o gitlink e
`.gitmodules` na integração.

## Validação anterior da reorganização

A entrega anterior tinha 125 arquivos C++ próprios, 90 com as duas tags.
Agora são 130, incluindo 33 em `include`, 35 em `src`, 59 em `test`,
dois clientes de exemplo e uma ferramenta de pré-visualização. Os 35
cabeçalhos incompletos foram atendidos. Dos 92 caminhos C++ novos ou
alterados em relação à cópia local, 91 têm documentação nova, revista ou
reposicionada. Em `GuiInteraction.h` mudou a dependência de suporte.
Não houve mudança executável em produção. Foram conferidos os nomes
em 130 blocos de arquivo, 110 tags de parâmetro e sete de parâmetro de
template. Zero divergências. O bloco de parâmetros de `User` agora
acompanha o construtor de três argumentos. Doxygen 1.18.0 gerou o HTML
com grafos e zero avisos. O ambiente usou o SDK local para Doxygen e um
lançador temporário para as bibliotecas Graphviz instaladas, sem mudar
a dependência de Graphviz do projeto.

| Verificação | Aprovados | Reprovados | Ignorados |
| --- | ---: | ---: | ---: |
| Unidade | 131 | 0 | 0 |
| Funcional | 35 | 0 | 0 |
| Integração | 55 | 0 | 0 |
| Aceitação | 27 | 0 | 0 |
| Suíte completa, casos distintos | 248 | 0 | 0 |
| Lógica isolada, execução separada | 92 | 0 | 0 |
| ASan e UBSan, detecção de vazamentos desligada para isolar a restrição | 248 | 0 | 0 |

A compilação limpa com Ninja começou pelo alvo de aceitação. Os quatro
alvos e filtros independentes passaram, assim como as oito seleções de
`just teste` descritas no [guia](Testes.md). A execução de reinício
confirmou 31 asserções no processo de escrita e 17 no de leitura.
O comparativo não encontrou títulos ausentes ou repetidos. A seleção
`staging` passou de 113 para 118 casos e `main` de 88 para 93. A diferença
são as cinco verificações com SQLite real promovidas a integração.
A política e os dez casos funcionais reclassificados permaneceram obrigatórios.

Os arquivos [inventário anterior e atual](../docs/evidencias/entrega/inventario-ctest.csv),
[JUnit completo](../docs/evidencias/entrega/ctest-all.xml) e
[JUnit de aceitação](../docs/evidencias/entrega/ctest-acceptance.xml)
registram esta execução. Os arquivos `ctest-junit.xml`, `execucao-linux.txt`
e o grafo de dependências da entrega anterior são históricos.

### Limites da validação anterior

- O novo fetch falhou na configuração SSH do sistema e, na segunda tentativa, na resolução de `gitlab.com`. A revisão remota atual permanece sem confirmação.
- `just test-docker` parou ao acessar `/var/run/docker.sock` por falta de permissão. A imagem já declara as dependências necessárias. A montagem de `test/` inclui aceitação e a receita executa o CTest completo.
- `just test-sanitizers` manteve a detecção de vazamentos ligada. O LSan não pôde suspender as threads (`Could not attach to thread`, errno 1). O CTest registrou 247 falhas instrumentadas e uma aprovação da inspeção ELF. Não há resultado conclusivo de vazamentos. A execução separada com `ASAN_OPTIONS=detect_leaks=0` manteve ASan e UBSan.
- A árvore de entrega não contém `.git`. A verificação `git diff --check` usou índice temporário da base indicada, além da verificação dos arquivos novos. O índice do checkout original foi preservado. Nenhum pipeline remoto foi disparado.

## Conteúdo para compactação

Inclua fontes, contratos públicos, testes, exemplos, configurações de CI,
documentação e evidências versionáveis de `docs/evidencias/`. Exclua
`.git`, `.agents`, `.codex`, `.aws`, `build*`, caches, `doc/html`,
`doc/latex`, binários em `bin/` (mantenha `bin/.gitkeep`), arquivos
`.db`/SQLite e seus sidecars, credenciais e arquivos temporários ou
pessoais. O documento local da Sprint 6 permanece no checkout original.
`doc/html` pode ser regenerado com o Doxyfile. Para um ZIP que precise gerar
Doxygen offline, mantenha o conteúdo do tema. Em uma integração Git, use o
submódulo fixado.

## Inventário por ação

A comparação usa a árvore Git da revisão indicada e os arquivos da entrega,
sem produtos de compilação. As remoções se aplicam à base Git. As mudanças
desde a cópia local anterior estão na [classificação dos testes](Testes.md).

### Adicionar (35)

- `doc/AuditoriaIntegracao.md`
- `doc/IntegracaoEntrega.md`
- `doc/RelatorioEntrega.md`
- `doc/Requisitos.md`
- `doc/Testes.md`
- `docker/gui.exports`
- `docs/evidencias/entrega/auditoria.txt`
- `docs/evidencias/entrega/ctest-acceptance.xml`
- `docs/evidencias/entrega/ctest-all.xml`
- `docs/evidencias/entrega/ctest-junit.xml`
- `docs/evidencias/entrega/dependencias-cmake.dot`
- `docs/evidencias/entrega/execucao-linux.txt`
- `docs/evidencias/entrega/inventario-ctest.csv`
- `docs/evidencias/entrega/simbolos-elf.txt`
- `include/HandleBody.h`
- `include/ServiceItems.h`
- `src/logicaNegocio/ServiceItems.cpp`
- `src/presentation/ConsoleMain.cpp`
- `test/GuiLookup.h`
- `test/GuiSession.h`
- `test/GuiTestLifecycle.cpp`
- `test/TemporaryTestDirectory.h`
- `test/acceptance/gui_widgets/test_acceptance_identification.cpp`
- `test/acceptance/gui_widgets/test_acceptance_mechanic_stockroom.cpp`
- `test/acceptance/gui_widgets/test_acceptance_query_manager.cpp`
- `test/acceptance/gui_widgets/test_acceptance_search_by_id.cpp`
- `test/acceptance/test_gui_persistence.cpp`
- `test/acceptance/test_gui_restart.cmake`
- `test/funcional/test_order_journeys.cpp`
- `test/funcional/test_permissions.cpp`
- `test/integration/gui_ioc/test_gui_backends.cpp`
- `test/integration/test_SqliteRepository.cpp`
- `test/unit/test_HandleBody.cpp`
- `test/unit/test_ServiceItems.cpp`
- `test/unit/test_policy.cpp`

### Substituir (86)

- `.gitlab-ci.yml`
- `Doxyfile`
- `Justfile`
- `README.md`
- `doc/API.md`
- `doc/Arquitetura.md`
- `doc/Dependencias.md`
- `doc/Historico.md`
- `doc/IndiceDoxygen.dox`
- `doc/Integracao.md`
- `doc/exemplos/cliente.cpp`
- `doc/exemplos/cliente_qt.cpp`
- `docker/CMakeLists.txt`
- `include/AppConfig.h`
- `include/Application.h`
- `include/ComponentExport.h`
- `include/GuiViewFactory.h`
- `include/IRepositoryFactory.h`
- `include/IServiceFactory.h`
- `include/IServiceOrderService.h`
- `include/IServiceOrderView.h`
- `include/IViewFactory.h`
- `include/ServiceOrder.h`
- `include/ServiceOrderApi.h`
- `include/ServiceRules.h`
- `include/ValueClasses.h`
- `src/dataAccess/FakeRepository.cpp`
- `src/dataAccess/FakeRepository.h`
- `src/dataAccess/RepositoryFactory.cpp`
- `src/dataAccess/SqliteRepository.cpp`
- `src/dataAccess/SqliteRepository.h`
- `src/gui/DeadlineInput.h`
- `src/gui/ErrorMessages.cpp`
- `src/gui/ErrorPresenter.cpp`
- `src/gui/IdentificationScreen.cpp`
- `src/gui/MainWindow.cpp`
- `src/gui/NavigationMap.cpp`
- `src/gui/OpenOrderScreen.cpp`
- `src/gui/OrderDetailScreen.cpp`
- `src/gui/OrderFormat.cpp`
- `src/gui/OrderListScreen.cpp`
- `src/gui/PendingOrdersScreen.cpp`
- `src/gui/PlaceholderScreen.cpp`
- `src/gui/RejectedOrdersScreen.cpp`
- `src/gui/SendBudgetScreen.cpp`
- `src/gui/Theme.cpp`
- `src/logicaNegocio/AppConfig.cpp`
- `src/logicaNegocio/Application.cpp`
- `src/logicaNegocio/ApplicationSettingsValidation.h`
- `src/logicaNegocio/ServiceFactory.cpp`
- `src/logicaNegocio/ServiceOrder.cpp`
- `src/logicaNegocio/ServiceOrderService.cpp`
- `src/logicaNegocio/ServiceOrderService.h`
- `src/logicaNegocio/ValueClasses.cpp`
- `src/main.cpp`
- `src/presentation/Console.cpp`
- `src/presentation/Console.h`
- `src/presentation/QtViewFactory.cpp`
- `test/AcceptanceSupport.h`
- `test/Fixtures.h`
- `test/GuiInteraction.h`
- `test/GuiTestApp.h`
- `test/TemporaryDirectory.h`
- `test/funcional/FunctionalContext.h`
- `test/funcional/test_cu01_open_so.cpp`
- `test/funcional/test_cu02_budget.cpp`
- `test/funcional/test_cu03_reject.cpp`
- `test/funcional/test_cu04_check.cpp`
- `test/integration/check_exports.cmake`
- `test/integration/gui_ioc/test_gui_ioc.cpp`
- `test/integration/test_concurrent_transitions.cpp`
- `test/integration/test_public_api.cpp`
- `test/integration/test_service_construction.cpp`
- `test/integration/test_service_repository.cpp`
- `test/integration/test_sqlite_repository.cpp`
- `test/unit/test_Budget.cpp`
- `test/unit/test_DomainEnums.cpp`
- `test/unit/test_FakeRepository.cpp`
- `test/unit/test_NecessaryPart.cpp`
- `test/unit/test_OpeningData.cpp`
- `test/unit/test_ServiceOrder.cpp`
- `test/unit/test_ServiceOrderService.cpp`
- `test/unit/test_StatusHistory.cpp`
- `test/unit/test_User.cpp`
- `test/unit/test_Vehicle.cpp`
- `test/unit/test_globals.cpp`

### Remover após mover ou substituir (8)

- `test/funcional/gui/test_acceptance_identification.cpp`
- `test/funcional/gui/test_acceptance_mechanic_stockroom.cpp`
- `test/funcional/gui/test_acceptance_query_manager.cpp`
- `test/funcional/gui/test_acceptance_search_by_id.cpp`
- `test/integration/gui_ioc/test_gui_persistence.cpp`
- `test/integration/test_permissions.cpp`
- `test/unit/TemporaryTestDirectory.h`
- `test/unit/test_FileRepository.cpp`

## Inventário incremental da revisão de usabilidade de 12/12/2026

Aplicar sobre a entrega local já documentada acima. Preservar as demais
diferenças em relação a develop. Os caminhos abaixo identificam apenas a
revisão de interface. Arquivos gerados em build, bin e HTML ficam fora do
inventário de integração. Não houve alteração de API, dependências, permissões,
serviço, persistência, fábricas ou composição. Ver [Usabilidade](Usabilidade.md).

O CTest passou com 251 casos, sendo 131 unitários, 35 funcionais, 55 de
integração e 30 de aceitação. Just executou 30 em acceptance, 251 em develop,
251 em all, 121 em staging e 96 em main. A compilação limpa no contêiner
qt-catch2-env e a suíte instrumentada local com ASan, LSan e UBSan passaram
com 251 casos cada. A detecção de vazamentos funcionou fora do sandbox.
O Doxygen foi verificado em saída temporária. Os 248 testes da entrega anterior
continuam representados. A conferência de espaços usou Git temporário, pois
a pasta de entrega não tem metadados Git.

| Operação | Caminho relativo |
|---|---|
| Atualizar | `README.md` |
| Atualizar | `doc/Arquitetura.md` |
| Atualizar | `doc/Historico.md` |
| Atualizar | `doc/IntegracaoEntrega.md` |
| Atualizar | `doc/Requisitos.md` |
| Atualizar | `doc/Testes.md` |
| Adicionar | `doc/Usabilidade.md` |
| Adicionar | `docs/evidencias/usabilidade/abertura.png` |
| Adicionar | `docs/evidencias/usabilidade/antes.png` |
| Adicionar | `docs/evidencias/usabilidade/confirmacao.png` |
| Adicionar | `docs/evidencias/usabilidade/detalhe.png` |
| Adicionar | `docs/evidencias/usabilidade/enviar.png` |
| Adicionar | `docs/evidencias/usabilidade/erro.png` |
| Adicionar | `docs/evidencias/usabilidade/historico.png` |
| Adicionar | `docs/evidencias/usabilidade/lista.png` |
| Adicionar | `docs/evidencias/usabilidade/login.png` |
| Adicionar | `docs/evidencias/usabilidade/longo.png` |
| Adicionar | `docs/evidencias/usabilidade/matriz.csv` |
| Adicionar | `docs/evidencias/usabilidade/orcamento.png` |
| Adicionar | `docs/evidencias/usabilidade/pecas-150.png` |
| Adicionar | `docs/evidencias/usabilidade/pecas.png` |
| Adicionar | `docs/evidencias/usabilidade/pendentes.png` |
| Adicionar | `docs/evidencias/usabilidade/recusadas.png` |
| Adicionar | `docs/evidencias/usabilidade/sem-historico.png` |
| Atualizar | `docs/validacao-manual-gui.md` |
| Atualizar | `include/gui/GuiaUsuario.md` |
| Atualizar | `include/gui/MapaDeTelas.md` |
| Atualizar | `src/gui/DeadlineInput.h` |
| Atualizar | `src/gui/IdentificationScreen.cpp` |
| Atualizar | `src/gui/MainWindow.cpp` |
| Atualizar | `src/gui/OpenOrderScreen.cpp` |
| Atualizar | `src/gui/OrderDetailScreen.cpp` |
| Atualizar | `src/gui/OrderListScreen.cpp` |
| Atualizar | `src/gui/PendingOrdersScreen.cpp` |
| Atualizar | `src/gui/RejectedOrdersScreen.cpp` |
| Adicionar | `src/gui/ScrollablePage.h` |
| Atualizar | `src/gui/SendBudgetScreen.cpp` |
| Atualizar | `src/gui/Theme.cpp` |
| Atualizar | `test/acceptance/gui_widgets/test_acceptance_mechanic_stockroom.cpp` |
| Atualizar | `test/acceptance/gui_widgets/test_acceptance_query_manager.cpp` |
