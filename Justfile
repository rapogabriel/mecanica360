# Just 1.27 ou superior.
set shell := ["bash", "-cu"]

image_name := "qt-catch2-env"
build_vol  := "qt-catch2-build-cache"

# Tutorial de texto de commit
como:
  @printf "Prefixos abaixo seguido de suas funções: \n \
  feat:     nova funcionalidade \n \
  fix:      correção de bug\n \
  docs:     mudança em documentação\n \
  style:    alterações que não modificam o significado do código (Ex: formatação)\n \
  refactor: alteração no código que não adiciona funcionalidade ou corrige bug\n \
  perf:     mudança no código para melhorar performance\n \
  test:     adição ou correção de testes\n \
  build:    alterações que afetam o sistema de build ou dependências externas\n \
  ci:       mudança nos arquivos de config e scripts de CI\n \
  chore:    mudança fora de arquivos de código e teste (manutenção)\n\n \
  Exemplo de uso => fix: Bug da função de fatorial com número negativo resolvido\n"

# Constrói (ou reconstrói) a imagem quando o Dockerfile mudar
docker-build:
    docker build -t {{image_name}} docker/

# Atualiza a imagem via cache do Docker e roda os testes de forma isolada.
test-docker: docker-build
    docker run --rm \
        -v "{{justfile_directory()}}/include:/workspace/include:ro" \
        -v "{{justfile_directory()}}/src:/workspace/src:ro" \
        -v "{{justfile_directory()}}/test:/workspace/test:ro" \
        -v "{{justfile_directory()}}/docker:/workspace/docker:ro" \
        -v {{build_vol}}:/workspace/build \
        -e CMAKE_BUILD_PARALLEL_LEVEL \
        {{image_name}} \
        bash -c "cmake -S /workspace/docker -B /workspace/build -G Ninja -DBUILD_TESTING=ON -DM360_BIN_DIR=/workspace/build/bin -DM360_SANITIZERS=OFF && cmake --build /workspace/build && ctest --test-dir /workspace/build --output-on-failure --no-tests=error --output-junit reports/all.xml"

# Executa a suíte completa com ASan, LSan e UBSan no Linux.
test-docker-sanitizers: docker-build
    docker run --rm \
        -v "{{justfile_directory()}}:/workspace:ro" \
        -e ASAN_OPTIONS=detect_leaks=1 \
        -e UBSAN_OPTIONS=print_stacktrace=1 \
        -e CMAKE_BUILD_PARALLEL_LEVEL \
        {{image_name}} \
        bash -ec 'cmake -S /workspace/docker -B /tmp/m360-build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DM360_BIN_DIR=/tmp/m360-build/bin -DM360_SANITIZERS=ON && cmake --build /tmp/m360-build && ctest --test-dir /tmp/m360-build --output-on-failure'

test-sanitizers:
    cmake -S docker -B build/sanitizers -G Ninja -DCMAKE_BUILD_TYPE=Debug -DM360_BIN_DIR="{{justfile_directory()}}/build/sanitizers/bin" -DM360_SANITIZERS=ON
    cmake --build build/sanitizers
    ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=print_stacktrace=1 ctest --test-dir build/sanitizers --output-on-failure --no-tests=error

# Limpa o cache de build do container.
test-docker-clean:
    docker volume rm -f {{build_vol}}

build_dir := "build"

teste branch='all':
    #!/usr/bin/env bash
    set -euo pipefail

    selection=()
    report="{{branch}}"
    case "{{branch}}" in
        unit|funcional|integration|acceptance)
            TARGETS=("{{branch}}_tests")
            selection=(-L "^{{branch}}$")
            ;;
        staging)
            TARGETS=(funcional_tests integration_tests acceptance_tests policy_tests)
            selection=(-E '^(unit_tests_NOT_BUILT|\[unit_tests\])')
            ;;
        main)
            TARGETS=(integration_tests acceptance_tests workflow_tests policy_tests)
            selection=(-E '^(unit_tests|funcional_tests)_NOT_BUILT|^\[(unit_tests|funcional_tests)\]')
            ;;
        all|develop)
            TARGETS=(unit_tests funcional_tests integration_tests acceptance_tests)
            ;;
        *)
            report=all
            TARGETS=(unit_tests funcional_tests integration_tests acceptance_tests)
            ;;
    esac

    cmake -S docker/ -B {{build_dir}} -G Ninja -DBUILD_TESTING=ON
    cmake --build {{build_dir}} --target "${TARGETS[@]}"
    mkdir -p {{build_dir}}/reports
    ctest --test-dir {{build_dir}} "${selection[@]}" --output-on-failure --no-tests=error \
        --output-junit "reports/$report.xml"

# Cria as pastas
start:
  @mkdir -p bin doc include lib lib_backup src test/unit test/funcional test/integration test/acceptance

# Runner do executável montado pelo CMake.
[positional-arguments]
run *args:
  ./bin/app "$@"

build:
  cmake -S docker/ -B {{build_dir}} -G Ninja -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
  cmake --build {{build_dir}} --target app

# Constrói o cliente gráfico.
build-gui:
  cmake -S docker/ -B {{build_dir}} -G Ninja
  cmake --build {{build_dir}} --target app_gui

# Executa o cliente gráfico. Ex.: just run-gui --sqlite oficina.db --company "Minha Oficina"
[positional-arguments]
run-gui *args:
  ./bin/app_gui "$@"

build-console:
  cmake -S docker/ -B {{build_dir}} -G Ninja
  cmake --build {{build_dir}} --target app_conventional

[positional-arguments]
run-console *args:
  ./bin/app_conventional "$@"

# Clientes externos de doc/exemplos (m360_cliente e m360_cliente_qt).
clientes_dir := build_dir / "clientes"

# O Ninja só refaz o que mudou e religa os clientes quando alguma biblioteca de bin/ muda.
[doc("Recompila dataAccess, logicaNegocio, gui e os clientes externos (só o que mudou)")]
build-clientes:
  cmake -S docker/ -B {{build_dir}} -G Ninja
  cmake --build {{build_dir}} --target dataAccess logicaNegocio gui
  cmake -S doc/exemplos -B {{clientes_dir}} -G Ninja \
    -DM360_ROOT="{{justfile_directory()}}" \
    -DM360_LIB_DIR="{{justfile_directory()}}/bin" \
    -DM360_EXAMPLE_QT=ON
  cmake --build {{clientes_dir}}

# O banco oficina-qt.db fica em `dir` (padrão build/clientes/dados) e persiste entre execuções.
[doc("Atualiza tudo e abre o cliente Qt. Ex.: just run-cliente-qt [PASTA_DO_BANCO]")]
run-cliente-qt dir=(clientes_dir / "dados"): build-clientes
  #!/usr/bin/env bash
  set -euo pipefail
  mkdir -p "{{dir}}"
  cd "{{dir}}"
  echo "Banco: $PWD/oficina-qt.db"
  exec "{{justfile_directory()}}/{{clientes_dir}}/m360_cliente_qt"

[doc("Atualiza tudo e abre o cliente Qt com banco novo em pasta temporária, apagada ao sair")]
run-cliente-qt-limpo: build-clientes
  #!/usr/bin/env bash
  set -euo pipefail
  work="$(mktemp -d)"
  trap 'rm -rf "$work"' EXIT
  cd "$work"
  "{{justfile_directory()}}/{{clientes_dir}}/m360_cliente_qt"

[doc("Atualiza tudo e verifica os clientes externos sem display (Qt offscreen e console)")]
smoke-clientes: build-clientes
  #!/usr/bin/env bash
  set -euo pipefail
  work="$(mktemp -d)"
  trap 'rm -rf "$work"' EXIT
  cd "$work"
  QT_QPA_PLATFORM=offscreen "{{justfile_directory()}}/{{clientes_dir}}/m360_cliente_qt" --smoke
  "{{justfile_directory()}}/{{clientes_dir}}/m360_cliente" memory
  "{{justfile_directory()}}/{{clientes_dir}}/m360_cliente" sqlite
  echo "Clientes externos OK"

# Gera as bibliotecas compartilhadas disponíveis ou o componente solicitado.
build-dll component='components':
  cmake -S docker/ -B {{build_dir}} -G Ninja
  cmake --build {{build_dir}} --target {{component}}

# Gera as entradas usadas pelo clangd.
bear:
  just build

clean:
  cmake --build {{build_dir}} --target clean

alias c := commit
# Comando de commit rápido
commit mensagem="":
  @if [ "{{mensagem}}" = "" ]; then \
    just como; \
  else \
    git add .; \
    git commit -m "{{mensagem}}"; \
  fi
