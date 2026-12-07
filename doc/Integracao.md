# Guia de integração {#m360_integracao}

Use a [referência de API](API.md) para assinaturas e compatibilidade e a
[tabela de dependências](Dependencias.md) para preparar a máquina. A
[arquitetura](Arquitetura.md) descreve os módulos e as garantias do
armazenamento. O [histórico](Historico.md) registra commits e evidências.

## Escolha da árvore

| Árvore | O que compila |
| --- | --- |
| `feat/persistencia-sqlite-arquitetura-rayssa` | Console, `dataAccess`, `logicaNegocio`, testes do núcleo e da API. |
| `integration/m360-gui-oficial` | Os mesmos componentes, mais `gui`, os testes Qt de IoC e as suítes unitárias e de aceitação da GUI oficial em `3d7310d`. Continua disponível o executável de console. |

Em um repositório que já contém a branch local de integração, use
`git worktree list` para localizar a árvore existente. Para criar outra
cópia da revisão sem mudar a branch atual, execute
`git worktree add --detach ../m360-gui integration/m360-gui-oficial`.
Esse comando requer que os commits da integração já estejam presentes no
repositório usado. A integração foi organizada em commits locais.

## Build e testes

Na raiz da árvore escolhida, instale os pacotes correspondentes listados em
[Dependências](Dependencias.md) e execute os comandos abaixo. Use um diretório
de build por árvore.

```sh
cmake -S docker -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure

# Alternativas que usam as receitas do projeto
just teste all
just test-docker

# Console na árvore atual
build/bin/app --help
```

O CMake registra as suítes Catch2. A integração testa os controles Qt com
plataforma `offscreen`. A aceitação oficial usa Catch2. O teste de IoC também
usa `QTest::mouseClick`. Os filtros do CI localmente reproduzíveis são
`just teste develop` (unitários e funcionais), `just teste staging`
(funcionais, integração e IoC Qt) e `just teste main` (integração e IoC Qt).
Na árvore de trabalho, sem GUI, as receitas selecionam os casos disponíveis.

### Console com SQLite

Execute em uma pasta temporária para evitar gravar em dados de trabalho.
O caminho padrão é `mecanica360.db`, relativo ao diretório de execução.

```sh
m360_app="$PWD/build/bin/app"
m360_demo="$(mktemp -d)"
(
  cd "$m360_demo"
  "$m360_app" open mechanic 7 42 ABC1D23 Gol 2015 Freios 100 3 Pastilha 2
  "$m360_app" list manager 1
  "$m360_app" --sqlite oficina.db open mechanic 7 42 ABC1D23 Gol 2015 Freios 100 3 Pastilha 2
  "$m360_app" --sqlite oficina.db budget stockroom 5 1 90 100 3
  "$m360_app" --sqlite oficina.db show manager 1 1
)
```

### Migração de dados binários

O `FileRepository`, `RepositoryKind::File`, `dataPath`, `indexPath` e
`--file` foram aposentados. Para o fluxo atual, escolha um caminho SQLite e
use `--sqlite CAMINHO` ou `ApplicationSettings::sqlitePath`. Os contratos
públicos de serialização de domínio foram preservados nesta mudança.

Se houver um par legado de dados e índice, interrompa gravações do aplicativo
antigo, faça cópias verificadas dos dois arquivos e preserve os originais.
Os nomes padrão antigos eram `service_orders.dat` e `index_id.idx`.
Use um worktree separado da revisão `2de7cbb` para ler **as cópias** pela
implementação anterior. Se o índice estiver ausente ou inválido, interrompa
a migração para recuperar o par antes de exportar. Exporte apenas a versão
de cada ordem apontada pelo índice, com ID, partes ordenadas, orçamento e
todo o histórico com seus instantes originais.

Importe para **um novo banco** SQLite de versão 1 em uma única transação
com chaves estrangeiras habilitadas. Preserve os IDs explicitamente nas
linhas de `orders` e nas dependentes, e valide a sequência para as próximas
inserções. A API normal de `insert` gera IDs novos, por isso o importador
precisa tratar essa etapa separadamente. Compare contagens, IDs, campos,
ordem das peças, valores e histórico após reabrir o banco. Execute
`PRAGMA integrity_check` e `PRAGMA foreign_key_check`, e aponte o aplicativo
ao novo banco só após a conferência. Guarde o par original para recuperação.

A busca por arquivos de dados e índice nos dois worktrees não encontrou
pares legados. A estratégia é para uso se tais arquivos forem localizados
em outro ambiente. Nenhuma conversão foi executada.

### Negócio independente, sanitizers e Doxygen

```sh
cmake -S docker -B build-business -G Ninja -DM360_BUSINESS_ONLY=ON
cmake --build build-business
ctest --test-dir build-business --output-on-failure

cmake -S docker -B build-sanitize -G Ninja \
  -DCMAKE_CXX_FLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer -g' \
  -DCMAKE_EXE_LINKER_FLAGS=-no-pie
cmake --build build-sanitize
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 \
  UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
  ctest --test-dir build-sanitize --output-on-failure

git submodule update --init --recursive
doxygen Doxyfile
```

O perfil de sanitizers mostrado usa GCC em Linux. Para Doxygen, inicialize o
tema na revisão registrada pelo submódulo se ele estiver ausente. A saída
fica em `doc/html/index.html`.

### GUI e bibliotecas compartilhadas

Na árvore `integration/m360-gui-oficial`, instale os pacotes Qt6 antes de
configurar. As fontes oficiais já estão em `include/gui` e `src/gui`.

```sh
cmake -S docker -B build -G Ninja
cmake --build build
ctest --test-dir build -L gui --output-on-failure
ctest --test-dir build --output-on-failure

readelf -d build/bin/libdataAccess.so build/bin/liblogicaNegocio.so build/bin/libgui.so
ctest --test-dir build -R 'símbolos públicos' --output-on-failure
```

Se estiver na branch de trabalho e tiver uma árvore contendo somente as
fontes oficiais, `-DM360_GUI_SOURCE_ROOT=/caminho/para/a/arvore` habilita o
target Qt. Use a branch de integração para rodar também as suítes oficiais
de aceitação e de widget. A configuração Windows contém macros de exportação
para DLLs. Os comandos ELF acima são específicos do Linux.

## Clientes compiláveis

Os alvos em [`doc/exemplos`](exemplos/) são configurados em projeto CMake
separado e ligam apenas as bibliotecas compartilhadas compiladas na seção
anterior. O exemplo de console injeta uma vista e um validador de orçamento
de demonstração. O validador rejeita um orçamento acima de 500 e o exemplo
confere que a ordem aceita um orçamento válido.

```sh
cmake -S doc/exemplos -B build-exemplos -G Ninja \
  -DM360_ROOT="$PWD" -DM360_LIB_DIR="$PWD/build/bin"
cmake --build build-exemplos

m360_cliente="$PWD/build-exemplos/m360_cliente"
m360_demo="$(mktemp -d)"
(
  cd "$m360_demo"
  "$m360_cliente" memory
  "$m360_cliente" sqlite
)
```

Na árvore Qt, habilite o segundo cliente, que guarda dados em
`oficina-qt.db` no diretório de execução.

```sh
cmake -S doc/exemplos -B build-exemplos-qt -G Ninja \
  -DM360_EXAMPLE_QT=ON -DM360_ROOT="$PWD" -DM360_LIB_DIR="$PWD/build/bin"
cmake --build build-exemplos-qt

m360_qt="$PWD/build-exemplos-qt/m360_cliente_qt"
m360_demo_qt="$(mktemp -d)"
(cd "$m360_demo_qt" && QT_QPA_PLATFORM=offscreen "$m360_qt" --smoke)
```

Para abrir a janela interativa, execute o mesmo binário em um ambiente gráfico,
sem `--smoke` e sem a variável `QT_QPA_PLATFORM=offscreen`.

## Próximas integrações por issue

| Issue | Arquivos a conhecer | Como integrar |
| --- | --- | --- |
| S6-E1-01 (#43) | `include/IServiceOrderService.h`, `include/ServiceOrderApi.h` | Use as oito assinaturas do [contrato](API.md). Implemente a interface em serviços próprios e forneça uma fábrica. Substitua construções de `ServiceOrderService` por `defaultServiceFactory().create(*repository)` onde o padrão servir. |
| Repositórios externos e dublês (#54, #60) | `include/ServiceOrderRepository.h`, `include/IRepositoryFactory.h`, `tests/integration/test_concurrent_transitions.cpp` | Implemente `updateIfState` atomicamente e recompile. Faça `IRepositoryFactory::create(settings)` devolver seu backend e passe a fábrica como terceiro argumento de `runApplication`. Para usar memória ou SQLite, basta escolher `RepositoryKind`. |
| GUI (#64–#72), adaptador #75 e testes #76–#77 | `include/gui/OrderGateway.h`, `src/presentation/QtViewFactory.cpp`, `tests/AcceptanceSupport.h` na integração | Reuse a porta da GUI. Trabalho visual fica nas telas. Lógica de casos de uso continua no serviço. Para escrita e leitura, o adaptador recebe o serviço e encaminha erros e resultados. Fixtures criam memória/serviço pelas fábricas. |
| S10-E3-03 (#62) | `include/ServiceRules.h`, `include/IServiceFactory.h`, `tests/integration/test_public_api.cpp` | Implemente as regras desejadas e use `makeServiceFactory(rules)` como quarta dependência de `runApplication`. Validadores de entrada e política de acesso são extensões do serviço. A seleção da fábrica em execução e a escolha de políticas C++ em compilação são decisões distintas. |
| S10-E3-08 | `src/main.cpp`, `include/Application.h`, `doc/exemplos/cliente_qt.cpp` | A composição convencional continua explícita. A futura aplicação cliente fornece configurações e fábricas. Para Qt, crie `QApplication` na thread gráfica e chame `runApplication(qtViewFactory(), settings)` antes do loop de eventos. |
| S8-E2-01 e S8-E3-01 | `src/dataAccess/SqliteRepository.cpp`, `include/ServiceOrder.h`, `include/OpeningData.h` | O handle SQLite já preserva a posse e a conexão em `Body`. O template da equipe não aparece nas referências locais. Ao migrar os tipos de domínio, preserve cópias independentes, os contratos de serialização ainda públicos, IDs, orçamento e histórico. Reavalie os contratos que hoje retornam ordens por valor. |
| S9-E3-01 | `SqliteOrderMapper` em `src/dataAccess/SqliteRepository.cpp` | Se Composite for adotado, desenhe uma migração de esquema versionada após definir a relação entre peças e itens. Uma representação relacional pode usar ordem, nó pai, posição e tipo, com validação de referências e ciclos. Preserve leitura e migração do esquema de versão 1. A implementação do Composite não está nas referências locais conferidas. |

O documento original da Sprint 6 apresenta primeiro o modelo com objetos
de valor e depois um diagrama com Assembler, domínio polimórfico clonável e
uma DLL por serviço. A integração local segue a composição por três módulos,
com fábricas tipadas, valores e `runApplication`. A passagem para o outro
diagrama exigiria coordenar a mudança da ABI e adaptar persistência,
consumidores, GUI e testes em conjunto.
