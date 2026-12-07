# Dependências e ambientes de build {#m360_dependencias}

A coluna de histórico compara a configuração com `f723cf0`.
As versões Ubuntu abaixo correspondem à estação verificada em Ubuntu
26.04.1 LTS. As versões Docker correspondem à imagem de validação baseada
em `gcc:16.2-trixie`. Pacotes Ubuntu são indicados sem fixar revisões.
Em versões da distribuição com pacotes abaixo do mínimo, use o build Docker
ou disponibilize versões compatíveis antes de configurar CMake.

| Dependência | Mínimo do projeto | Versões observadas na validação | Histórico | Uso e obrigatoriedade | Ubuntu |
| --- | --- | --- | --- | --- | --- |
| GCC ou compilador C++ compatível | C++23 e `std::expected`. CMake não fixa uma versão do compilador. | GCC 15.2.0 (Ubuntu), 16.2.0 (Docker) | C++23 e a imagem GCC já existiam. | Compilação de todos os targets. Biblioteca padrão compatível em execução e para clientes C++. | `sudo apt install g++` |
| CMake/CTest | 3.25 | 4.2.3 (Ubuntu), 3.31.6 (Docker) | Já exigido. | CMake configura o projeto. CTest executa as suítes. | `sudo apt install cmake` |
| Ninja | Sem mínimo explícito. | 1.13.2 (Ubuntu), 1.12.1 (Docker) | Já usado no build Docker. | Gerador usado nos comandos e receitas. Opcional para CMake com outro gerador. | `sudo apt install ninja-build` |
| SQLite | 3.37, com suporte a tabelas `STRICT`. | 3.46.1 (Ubuntu e Docker) | Nova dependência de build e ligação de #60. `libsqlite3-dev` passou a constar do Docker e CI. | Obrigatória no build completo de `dataAccess`. Biblioteca dinâmica necessária em execução no Linux. Ausente no build `M360_BUSINESS_ONLY=ON`. | `sudo apt install libsqlite3-dev`. Para apenas executar, o pacote de runtime é `libsqlite3-0`. |
| Catch2 | Série 3 | 3.7.1 (Ubuntu e Docker) | Já usado. O pacote configurado em Docker/CI mudou de `catch2` para `libcatch2-dev`. | Necessário com `BUILD_TESTING=ON`, inclusive no modo negócio independente. | `sudo apt install libcatch2-dev` |
| Qt6 | Série 6. O CMake não fixa versão menor. | 6.8.2 (Docker) | Core, Gui e Widgets já existiam e eram exigidos pelo CMake do baseline. Agora só entram quando há fontes Qt. Qt Test foi acrescentado para a suíte de IoC. | Build de `gui`, execução Qt e testes de widget. `Qt6::Test` é exigido apenas ao compilar os testes com GUI. | `sudo apt install qt6-base-dev qt6-base-dev-tools libgl1-mesa-dev` |
| Threads | `find_package(Threads REQUIRED)`, sem versão própria. | glibc 2.43 (Ubuntu), 2.41 (Docker) | Novo requisito explícito no CMake desde #55. A pilha de threads do sistema já fazia parte da toolchain. | Sincronização de configuração, repositórios e testes concorrentes. `Threads::Threads` seleciona as opções da plataforma. | `sudo apt install build-essential`. No Linux/glibc, pthread faz parte da libc. |
| Just | 1.27 conforme comentado no Justfile. | 1.45.0 (Ubuntu), 1.40.0 (imagem auxiliar Debian) | Já usado no projeto e no CI. | Opcional para CMake direto. Necessário para `just teste` e `just test-docker`. | `sudo apt install just` |
| Docker Engine | Sem mínimo explícito. | 29.9.0 (host da validação) | Dockerfile e receita já existiam. A base GCC permanece. | Opcional para o build nativo. Necessário para a receita Docker, com daemon acessível para o usuário. | Em uma máquina sem Docker instalado, `sudo apt install docker.io`. |
| Doxygen e Graphviz | Sem mínimo imposto por CMake. O Doxyfile usa opções modernas de HTML e diagramas. | Doxygen 1.9.8 e Graphviz 2.42.4 (imagem auxiliar Debian) | Já configurados no CI, com o tema em submódulo. | Opcionais para build e testes. Geram documentação e grafos. | `sudo apt install doxygen graphviz` |
| Sanitizers | Toolchain com `-fsanitize=address,undefined` e suporte a LSan. | ASan, LSan e UBSan do GCC 16.2.0 (Docker) | Validação local adicionada durante o trabalho. Ausente como requisito do build, Dockerfile e pipeline. | Diagnóstico opcional de memória e comportamento indefinido. | `sudo apt install g++`; GCC traz os runtimes correspondentes como dependências. |
| Binutils | Sem versão fixada. | `nm`, `objdump` e `readelf` da toolchain Linux de validação | Novos usos na auditoria ELF, sem pacote de runtime acrescentado. | Auditoria Linux de exportação e dependências. CTest habilita a inspeção quando `CMAKE_NM` está disponível. | `sudo apt install binutils` |

A aposentadoria do `FileRepository` removeu o código de armazenamento e de
lock binários, sem remover pacotes externos. SQLite já fazia parte do build
completo e agora é o backend padrão. O build independente do negócio e a
GUI continuam sem depender diretamente da implementação SQLite. Docker,
CI e Just mantêm a configuração de ferramentas. As receitas passam a rodar
as suítes do CMake sem o backend aposentado.

## Docker e CI

O [Dockerfile](../docker/Dockerfile) contém CMake, Ninja, `pkg-config`, Qt6
base/dev tools, OpenGL, `libxkbcommon-x11-0`, Xvfb, Catch2 e SQLite. A base
fornece o compilador e as ferramentas GNU. Qt roda em `offscreen`. A receita
`just test-docker` usa Just no host, monta fontes e testes somente para leitura
e grava o build em volume Docker. Doxygen e Just 1.40.0 observados via Docker
vieram de uma imagem auxiliar, fora do Dockerfile do projeto.

O [CI versionado](../.gitlab-ci.yml) usa `gcc:16.2-trixie` para testes. Instala
CMake, Ninja, `pkg-config`, Qt6, OpenGL, Catch2, SQLite e `curl`. O script de
instalação do Just roda nessa imagem. A seleção de suítes depende da branch
destino do merge request. A geração de documentação usa `ubuntu:24.04`,
instala Doxygen e Graphviz e inicializa submódulos recursivamente. Os fluxos
de documentação de merge request e Pages saem do mesmo Doxyfile. As
configurações foram auditadas no código. As execuções registradas são locais.

## Instalação no Ubuntu

```sh
sudo apt update
sudo apt install build-essential cmake ninja-build libsqlite3-dev libcatch2-dev

# Acrescente conforme a tarefa local
sudo apt install qt6-base-dev qt6-base-dev-tools libgl1-mesa-dev
sudo apt install just
sudo apt install doxygen graphviz
```

Para validar somente `logicaNegocio`, o conjunto de pacotes de build/teste
é `build-essential cmake ninja-build libcatch2-dev`. Para build completo
com `BUILD_TESTING=OFF`, Catch2 fica fora. Se houver fontes Qt na árvore,
mantenha os pacotes Qt no build de produção e nos testes que os usam.
O [guia de integração](Integracao.md) tem os comandos de configuração.
