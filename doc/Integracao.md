# Guia de integração {#m360_integracao}

O build deve ser executado na raiz. Instale as ferramentas de
[Dependências](Dependencias.md), ou use o Dockerfile do projeto.

```sh
cmake -S docker -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
just teste develop
just teste all
just test-docker
```

Os MRs executam todas as suítes. As receitas de push continuam seguindo a
política da equipe para `develop`, `staging` e `main`. CTest usa os rótulos
`unit`, `funcional`, `integration` e `acceptance`. Para reproduzir uma jornada
isoladamente, comece por `just teste acceptance`. Os arquivos agregados
`build/reports/*.xml` incluem os roteiros CMake. O GitLab publica somente
esse nível como JUnit e guarda os relatórios Catch2 por caso como artefatos.
Veja as seleções no [guia de testes](Testes.md).

## Execução das aplicações

`app_gui` é o cliente gráfico em `src/main.cpp`. `app` preserva o binário de
console da develop e `app_conventional` oferece o mesmo console com nome
explícito para as demonstrações de arquitetura.

```sh
just run-gui --sqlite oficina.db --company "Oficina Validação" --brand "M360"
just build-console
just run-console --help
```

Para o console, execute os comandos em uma pasta temporária e aponte
`m360_app` para o caminho absoluto de `bin/app_conventional`.

```sh
"$m360_app" --sqlite oficina.db open mechanic 7 42 ABC1D23 Gol 2015 Freios 100 3 Pastilha 2
"$m360_app" --sqlite oficina.db budget stockroom 5 1 90 100 3
"$m360_app" --sqlite oficina.db show manager 1 1
```

## Persistência gráfica entre processos

```sh
ctest --test-dir build -V -R 'SQLite após reinício|app grafico'
```

O primeiro processo abre uma OS pela GUI, preenchendo Mecânico 7, Cliente 42,
placa ABC1D23 e uma peça. O segundo abre o mesmo banco com outra marca,
identifica o Gerente e confere a placa na tabela. O roteiro usa um diretório
temporário e verifica a existência do arquivo. Outra jornada pela API pública
testa prazo inválido, envio após correção, visibilidade para os clientes e
histórico para o Gerente. As evidências visuais históricas estão em
`docs/evidencias/74`.

### Migração de dados binários

O `FileRepository`, `RepositoryKind::File`, `dataPath`, `indexPath` e
`--file` foram aposentados. Para o fluxo atual, escolha um caminho SQLite e
use `--sqlite CAMINHO` ou `ApplicationSettings::sqlitePath`. Os contratos
públicos de serialização de domínio foram preservados nesta mudança.

Se houver um par legado de dados e índice, interrompa gravações do aplicativo
antigo, faça cópias verificadas dos dois arquivos e preserve os originais.
Os nomes padrão antigos eram `service_orders.dat` e `index_id.idx`.
Use um worktree separado da revisão `6c5595b` para ler **as cópias** pela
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

## Negócio isolado, sanitizers e Doxygen

```sh
cmake -S docker -B build/business -G Ninja -DM360_BUSINESS_ONLY=ON -DM360_BIN_DIR="$PWD/build/business/bin"
cmake --build build/business
ctest --test-dir build/business --output-on-failure
just test-docker-sanitizers

git submodule update --init --recursive
doxygen Doxyfile
```

`M360_SANITIZERS=ON` configura AddressSanitizer e UndefinedBehaviorSanitizer.
A receita Docker ativa a detecção de vazamentos do ASan (LSan) no Linux. As
bibliotecas compartilhadas e os executáveis são instrumentados no mesmo
build. A saída da referência fica em `doc/html/index.html`. O job Pages do
GitLab usa o mesmo Doxyfile e publica na branch padrão.

## Clientes externos Linux

```sh
cmake -S doc/exemplos -B build/clientes -G Ninja \
  -DM360_ROOT="$PWD" -DM360_LIB_DIR="$PWD/bin" -DM360_EXAMPLE_QT=ON
cmake --build build/clientes
readelf -d bin/libdataAccess.so bin/liblogicaNegocio.so bin/libgui.so
ctest --test-dir build -R 'símbolos públicos' --output-on-failure
```

Atalhos do Justfile. Cada um recompila antes as bibliotecas e os clientes
que estiverem desatualizados:

```sh
just build-clientes        # só compila: dataAccess, logicaNegocio, gui e clientes
just run-cliente-qt        # abre o cliente Qt; banco em build/clientes/dados/oficina-qt.db
just run-cliente-qt /tmp/x # idem, com o banco em outra pasta
just run-cliente-qt-limpo  # banco novo em pasta temporária, apagada ao sair
just smoke-clientes        # verificação sem display (Qt offscreen + m360_cliente)
```

Execute os clientes a partir de um diretório temporário. `m360_cliente`
aceita os argumentos `memory` e `sqlite`. `m360_cliente_qt --smoke` usa a
fábrica de vista e uma política da oficina escolhida em compilação no
cliente, que reaproveita `DefaultServicePolicy`: o Mecânico abre a OS, o
Almoxarife orça ou recusa e o Gerente consulta. A política injetada substitui
a regra padrão no serviço, mas o menu da GUI é fixo por perfil. Uma política
restritiva, como uma de auditoria só para o Gerente, mostra "Abrir OS" ao
Mecânico e devolve `AcessDenied` no envio.
Em ambiente sem display use `QT_QPA_PLATFORM=offscreen`.

## Windows

Use uma única toolchain para Qt, SQLite, Catch2, as três DLLs e os clientes.
Em um terminal MSYS2 UCRT64 com os pacotes GCC, Ninja, CMake, Qt 6 Base,
SQLite3 e Catch2 da mesma distribuição:

```sh
cmake -S docker -B build/windows -G Ninja -DM360_BIN_DIR="$PWD/build/windows/bin"
cmake --build build/windows
QT_QPA_PLATFORM=offscreen ctest --test-dir build/windows --output-on-failure
cmake -S doc/exemplos -B build/windows-clientes -G Ninja \
  -DM360_ROOT="$PWD" -DM360_LIB_DIR="$PWD/build/windows/bin" -DM360_EXAMPLE_QT=ON
cmake --build build/windows-clientes
export PATH="$PWD/build/windows/bin:$PATH"
objdump -p build/windows/bin/libgui.dll
```

Verifique as DLLs e bibliotecas de importação na saída e mantenha Qt e
SQLite da mesma arquitetura no `PATH`. Rode o cliente externo e o teste de
reabertura nativamente, sob perfil normal e `offscreen`. Para MSVC, selecione
um kit Qt compilado com MSVC e faça a inspeção com `dumpbin /exports`.
A validação desta entrega foi feita no Linux. Recompile todos os consumidores
por causa da mudança no layout de `ServiceOrder`.
