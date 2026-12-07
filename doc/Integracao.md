# Dependências e integração técnica

O documento local da Sprint 6 contém dois diagramas. O primeiro usa
`ServiceOrderService`, `ServiceOrderRepository`, `OpeningData` e `ServiceOrder`
com semântica de valor. O segundo introduz Assembler com registro e carregamento
de DLLs, interfaces de domínio clonáveis, quatro portas de serviço e uma DLL
por serviço. A integração em três bibliotecas solicitada para #83 usa a API
de valor atual. A migração para o segundo desenho exige mudança coordenada nos
contratos de serviço, persistência e GUI.

| Tarefa da equipe | Dependência local | Ponto compartilhado e encaminhamento |
| --- | --- | --- |
| S6-E1-01 | #44, #54, #80 | `IServiceOrderService.h` é a interface única usada hoje. A referência `origin/feat/declarar-service` declara sete operações em uma classe concreta com parâmetros por valor. A implementação consolidada usa referências constantes e conserva as sete operações, com uma sobrecarga adicional para consulta por ID já presente no domínio. Implementações precisam recompilar com o cabeçalho atual. |
| S8-E2-01 e S8-E3-01 | #44, #54, #60, #80 | Pontos de mudança em `OpeningData`, `ServiceOrder`, interfaces do serviço e Data Mapper. SQLite já tem um Body privado de posse exclusiva. A migração do domínio para Handle-Body deve preservar cópia independente, reconstrução e histórico. Nenhum template correspondente foi localizado nas referências Git disponíveis. |
| S9-E3-01 | #60 | Composite pode acrescentar itens hierárquicos ao domínio e ao Mapper. Uma futura migração versionada pode representar ordem, nó pai, posição e tipo de cada nó, validar referências e ciclos e preservar a leitura dos dados da versão 1. Manter as peças existentes e migrar somente após definição da relação delas com o Composite. Nenhuma implementação correspondente foi localizada nas referências disponíveis. |
| S10-E3-03 (#62) | #54, #80, #82, #84 | `IServiceFactory::create(repository)` permite injetar outro serviço ou decorar o padrão. Validadores de abertura e orçamento tratam validade de entrada. Política de acesso trata permissão e visibilidade. Templates podem selecionar políticas na compilação. A escolha de fábrica pelo cliente ocorre em execução e `runApplication` controla montagem e ciclo de vida. |
| GUI oficial (#64–#72) e testes de aceitação (#76, #77) | #54, #55, #80, #83, #84 | `OrderGateway` traduz os casos de uso em `QtViewFactory.cpp`. A apresentação recebe `IServiceOrderService`. Adaptações de testes devem trocar a construção concreta por fábricas e manter asserções. |
| S10-E3-08 | #56, #61, #80, #82, #84 | A composição convencional explicita criação e injeção em `src/main.cpp`. O cliente do framework pode incluir `ServiceOrderApi.h`, configurar `ApplicationSettings` e chamar `runApplication` com uma fábrica de vista. Para Qt, criar `QApplication` na thread gráfica e fornecer `qtViewFactory()`. |
| Suítes e documentação da equipe | #44, #54, #60, #80, #83 | Funcionais usam os contratos públicos. Unitários podem usar cabeçalhos privados. Os repositórios externos e dublês devem implementar `updateIfState` atomicamente e recompilar pela alteração na ABI. |

A cadeia principal é #44 → #54 → #55 → #56. #60 implementa a porta
de #54. #61 fornece a configuração que alimenta #82. #80 publica os contratos
compostos por #82 e #84, com #83 definindo a fronteira de ligação que a GUI
oficial e o cliente de S10-E3-08 usam.

Os principais pontos de conflito são as assinaturas do serviço, a representação
de `OpeningData` e `ServiceOrder`, a atomicidade das transições, a composição
de `main.cpp`, o CMake e as fixtures da GUI. O contrato compilável encontra-se
em `include/`. [Arquitetura e API](Arquitetura.md) descreve a configuração e
a persistência.

## Contratos para a issue S6-E1-01 (#43)

Todos os métodos são virtuais em `IServiceOrderService`. Os retornos usam
`std::expected<T, OrderError>` e `ServiceOrder` é um valor independente.
As exceções de infraestrutura são propagadas ao chamador.
A sobrecarga de `checkSO` com ID é equivalente a `checkSOById`.

| Método | `T` em `std::expected<T, OrderError>` |
| --- | --- |
| `openSO(const User&, const OpeningData&)` | `int` |
| `searchNewSO(const User&)` | `std::vector<ServiceOrder>` |
| `sendBudget(const User&, int, const Budget&)` | `void` |
| `rejectDueLackOfStock(const User&, int)` | `void` |
| `checkSO(const User&)` | `std::vector<ServiceOrder>` |
| `checkSO(const User&, int)` | `ServiceOrder` |
| `checkSOById(const User&, int)` | `ServiceOrder` |
| `listRejectedDueLackOfStock(const User&)` | `std::vector<ServiceOrder>` |

O repositório implementa `int insert(ServiceOrder)`,
`void update(const ServiceOrder&)`,
`bool updateIfState(const ServiceOrder&, OrderStatus)`,
`std::optional<ServiceOrder> findById(int) const` e as quatro consultas que
retornam `std::vector<ServiceOrder>` por estado, cliente, mecânico ou sem filtro.
`updateIfState` deve comparar e gravar na mesma seção crítica ou transação.
Os repositórios e dublês que delegam a outro backend devem encaminhar a
operação atômica inteira ao backend.

## Extensões da S10-E3-03 (#62)

`ServiceRules.h` fornece `IOpeningValidator::validate(const OpeningData&) const`
e `IBudgetValidator::validate(const Budget&) const`, ambos com retorno
`std::expected<void, OrderError>`. Eles são chamados após a autorização. Cada
validador substitui a validação do serviço para sua entrada e deve aplicar as
restrições necessárias aos dados que pretende persistir.

`IAccessPolicy::allows(const User&, Operation) const` autoriza a operação.
`IAccessPolicy::canView(const User&, const ServiceOrder&) const` filtra os
registros das consultas autorizadas. Sem política customizada, o serviço
continua usando as consultas por perfil do repositório. Com política
customizada, a consulta geral lê os candidatos e aplica `canView` para admitir
perfis e regras que escapam aos filtros padrão. Transições e gravação
condicional são responsabilidade do serviço e do repositório.

`makeServiceFactory(ServiceRules)` devolve uma fábrica do serviço padrão
configurada com as regras fornecidas. Referências compartilhadas constantes
mantêm as regras vivas durante o uso por serviços criados pela fábrica. Um
ponteiro vazio seleciona a regra padrão correspondente. Implementações
compartilhadas entre threads devem sincronizar seu estado mutável.
`IServiceFactory` permite substituir o serviço inteiro, inclusive por uma
implementação com templates, e pode ser passada a `runApplication` da mesma forma.

## Build reproduzível da integração

As fontes oficiais estão presentes na branch local `integration/m360-gui-oficial`.
O worktree criado para esta integração fica em `/tmp/mecanica360-gui`.
Ele referencia as fontes da revisão local `3d7310d`, com a adaptação dos testes
em commit separado. Em outro ambiente, use o mesmo commit local para criar
seu worktree. O build dessa revisão gera três bibliotecas no Linux.

```sh
cmake -S docker -B build-gui -G Ninja
cmake --build build-gui
ctest --test-dir build-gui --output-on-failure
ctest --test-dir build-gui -R 'IoC|símbolos públicos' --output-on-failure
readelf -d build-gui/bin/lib{dataAccess,logicaNegocio,gui}.so
```

A GUI e os repositórios dependem da biblioteca de negócio. O executável cliente
define a composição entre as três. O adaptador de produção usa `OrderGateway`
e `IServiceOrderService`. Os testes de widget ligam os objetos internos de
Qt, e o teste de IoC dirige a janela por controles Qt enquanto usa a biblioteca
`gui` compartilhada. Os testes de aceitação oficiais usam Catch2 e o teste de IoC usa QTest. A plataforma é
Qt offscreen.

O responsável por S10-E3-08 pode construir o seguinte cliente em um executável
ligado a `gui`, `dataAccess`, `logicaNegocio` e `Qt6::Widgets`.

```cpp
#include <QApplication>
#include "GuiViewFactory.h"
#include "ServiceOrderApi.h"

int main(int argc, char** argv) {
    QApplication application(argc, argv);
    mecanica360::ApplicationSettings settings;
    settings.repository = mecanica360::RepositoryKind::Sqlite;
    settings.sqlitePath = "oficina.db";
    return mecanica360::runApplication(mecanica360::qtViewFactory(), settings);
}
```

O consumidor de teste `tests_public_api` constrói as próprias fábricas e vistas
apenas pelos cabeçalhos públicos. `tests_gui_ioc` valida a variante Qt em SQLite
e no arquivo binário. O app de console exercita a composição manual da #56.

## Regressão local

O baseline em `a1df3ce` reproduziu 92/92 testes. A caracterização confirmou que
a construção e os valores de `OpeningData` já funcionavam, com falha apenas na
asserção sobre forma agregada. O teste de índice truncado falhou nas três
consultas antes da correção. O SQLite rejeitou um novo ID acima do intervalo
pelo `CHECK` da tabela, com rollback, e esse comportamento passou a ter teste.
A auditoria de símbolos detectou `FakeRepository::updateIfState` exportado
antes do encapsulamento. O consumidor de regras falhou na compilação antes
das interfaces de extensão. O Just empacotado no ambiente rejeitou o
atributo `[default]`, resolvido mantendo a receita padrão como primeira receita.

```sh
just teste all
just test-docker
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
doxygen Doxyfile
git diff --check
```

O Doxygen usa os arquivos da revisão fixada no submódulo
`doxygen-awesome-css`. A configuração das bibliotecas prevê DLLs via macros
de exportação. A matriz executada localmente é Linux. O código local não
depende do resultado do pipeline remoto para reproduzir essas verificações.
