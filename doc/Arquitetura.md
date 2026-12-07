# Arquitetura e API C++ {#m360_arquitetura}

## Camadas

@verbatim
app  ── compõe ──┬─ apresentação ── IServiceOrderService
                 ├─ logicaNegocio ── ServiceOrderRepository
                 └─ dataAccess ──── memória | arquivo | SQLite
@endverbatim

A interface `IServiceOrderView` define a execução da apresentação. Ela recebe
o serviço por referência, limitada à duração de `run`. O serviço recebe
`ServiceOrderRepository&` no construtor e usa apenas esse contrato.
A implementação do repositório conhece os tipos de domínio necessários para
reconstruir uma OS. Isso gera uma dependência de ligação de `dataAccess` para
`logicaNegocio`, onde os tipos de valor são implementados. A lógica de negócio
compila sem SQLite. A GUI é ligada ao Qt e ao domínio e usa o serviço por uma
porta abstrata.

## Cabeçalhos e símbolos

| Componente | Contratos e tipos | Símbolos produzidos para clientes da API |
| --- | --- | --- |
| `dataAccess` | `ServiceOrderRepository.h`, `IRepositoryFactory.h` | `defaultRepositoryFactory()` |
| `logicaNegocio` | `IServiceOrderService.h`, `IServiceFactory.h`, `ServiceRules.h`, `Application.h`, `AppConfig.h`, `OpeningData.h`, `ServiceOrder.h`, `ValueClasses.h`, `Types.h` | `defaultServiceFactory()`, `makeServiceFactory(...)`, `runApplication(...)`, `validateSettings(...)`, métodos de `AppConfig` e dos tipos de domínio |
| Apresentação | `IServiceOrderView.h`, `IViewFactory.h` | `qtViewFactory()` em `GuiViewFactory.h`, quando a biblioteca é compilada com as fontes oficiais. |

`ServiceOrderApi.h` agrega os contratos para um cliente. `ComponentExport.h`
define `M360_DATA_API`, `M360_BUSINESS_API` e `M360_GUI_API` para compartilhamento
dos símbolos por plataforma. O executável convencional e os consumidores
de negócio e apresentação usam as interfaces. Os cabeçalhos de
`FakeRepository`, `FileRepository` e `SqliteRepository` ficam em `src/dataAccess`.
O de `ServiceOrderService` fica em `src/logicaNegocio`. As implementações
concretas, o Mapper e as telas Qt ficam ocultos por padrão nas bibliotecas.
Os testes unitários de repositório e os testes diretos das telas ligam os
objetos de implementação produzidos pelo mesmo build. Consumidores das
bibliotecas usam as fábricas e os cabeçalhos públicos, sem os objetos internos.

O contrato atual manipula `ServiceOrder` e `OpeningData` por valor e via
referências constantes. Consultas produzem cópias independentes. Um ID ausente
retorna `std::nullopt` no repositório. A API preserva dados de veículo e peças,
erros de negócio e o formato binário existente. `OpeningData` declara os seis
membros especiais e pode ser preenchido campo a campo após construção padrão
ou construído com `OpeningData(clientId, vehicle, diagnosis, parts, labor, deadline)`.
Troque antigos inicializadores designados por uma dessas formas. Consumidores
C++ devem usar uma toolchain compatível com a usada para construir as bibliotecas
e recompilar após a migração dos cabeçalhos e da ABI do repositório.

## Criação e inversão de controle

@verbatim
cliente ── runApplication(fábrica da vista, configuração, fábricas opcionais)
              │
              ├─ valida e copia configuração
              ├─ IRepositoryFactory::create(settings) → repositório
              ├─ IServiceFactory::create(repository) → serviço
              ├─ IViewFactory::create(settings) → vista
              └─ IServiceOrderView::run(service, settings) → código de saída
                  destruição: vista → serviço → repositório
@endverbatim

O nome Mecânica360 identifica o framework. A aplicação cliente escolhe
`companyName` e `brand` enviados à apresentação. `ApplicationSettings` também
carrega a seleção de persistência e os caminhos. A fábrica de dados padrão
oferece memória, arquivo e SQLite. A de negócio cria um serviço com as regras
existentes e aceita qualquer repositório pelo contrato. O cliente pode trocar
essas fábricas e fornece a fábrica da vista. Cada fábrica valida os parâmetros
de persistência que usa. `makeServiceFactory(ServiceRules)` injeta validadores
e política de acesso no serviço padrão. Um cliente também pode fornecer
outra implementação de `IServiceFactory`. Os contratos e exemplos para a
#62 estão no [guia de integração](Integracao.md).

As fábricas recebem referências emprestadas e retornam `std::unique_ptr`.
O framework mantém seus produtos vivos enquanto a vista roda. Fábrica que
retorna um produto nulo gera `std::logic_error`, e configuração inválida gera
`std::invalid_argument`. Exceções de infraestrutura propagam-se ao cliente.
A montagem é síncrona, com dependências em uma ordem fixa. Os módulos são
ligados como bibliotecas compartilhadas. A API usa as fábricas tipadas das
issues #80, #82 e #84.

O aplicativo de console da #56 faz composição manual em `src/main.cpp`.
Ele chama as fábricas para instanciar repositório e serviço, injeta o primeiro
no segundo e passa o serviço a `runConsole`. O commit `eb45628` documenta a
primeira versão da composição, com construção direta das classes concretas.
`AppConfig::instance()` mantém só parâmetros de inicialização, com atualização
validada e leitura por cópia. O serviço e os repositórios recebem as suas
dependências explicitamente. O console recebe o perfil pela linha de comando
para exercitar os serviços já existentes. O adaptador Qt consome `IServiceOrderService` e encaminha as chamadas do
`OrderGateway` das telas oficiais. O cliente Qt cria `QApplication` e chama
`runApplication(qtViewFactory(), settings)` na thread gráfica antes do loop
de eventos. A vista constrói e destrói a janela e o gateway dentro de `run`.
A composição de console continua disponível em `src/main.cpp`.

## Concorrência e persistência binária

`ServiceOrderRepository::updateIfState(order, expected)` devolve `false` quando
a ordem está ausente ou seu estado diverge. A comparação e a gravação são
atômicas perante outros escritores do mesmo armazenamento. O serviço converte
a divergência em `OrderError::InvalidTransition`. Introduzir esse método virtual
puro requer recompilar os clientes C++ e implementar a operação em repositórios
externos. O teste usa duas leituras sincronizadas por barreira para reproduzir
a disputa, com conexões e instâncias independentes nos backends persistentes.

SQLite compara o estado dentro da transação `BEGIN IMMEDIATE`. O repositório
binário usa um bloqueio do sistema operacional no arquivo lateral `.lock`.
As instâncias que compartilham o armazenamento devem usar o mesmo par de caminhos
de dados e índice. Cada gravação prepara um índice inteiro temporário no mesmo
sistema de arquivos, acrescenta dados e publica o índice por rename.
Cada consulta abre um único snapshot do índice publicado. Antes da publicação,
leitores continuam usando o índice anterior. Entradas truncadas, inválidas ou
divergentes do registro geram erro de infraestrutura.
Falhas de I/O detectadas antes da publicação preservam o índice anterior e
tentam remover o apêndice. Um encerramento abrupto pode deixar dados
sem referência. Um arquivo com dados e índice ausente ou vazio exige recuperar
o índice antes de voltar a gravar. Essas garantias cobrem I/O detectado e
concorrência cooperativa, sem promessa de durabilidade contra perda de energia.

## SQLite

`SqliteRepository` é o Handle e `SqliteRepository::Body` mantém a conexão RAII.
`SqliteOrderMapper` reconstrói os campos sem disparar transições de negócio ou
alterar os instantes históricos. O formato binário continua sob FileRepository.

| Tabela | Chave e relacionamentos |
| --- | --- |
| `orders` | `id` autoincrementável. Guarda cliente, mecânico, veículo, diagnóstico, mão de obra, prazo e estado. |
| `order_parts` | `(order_id, position)`, com FK para a OS. Guarda descrição e quantidade. |
| `order_budgets` | `order_id` é chave e FK para a OS. Uma linha representa orçamento presente. |
| `order_history` | `(order_id, position)`, com FK para a OS. Guarda estados anterior e novo, responsável e instante. |

O esquema tem versão 1 em `PRAGMA user_version`. A criação é transacional e
idempotente. Uma versão futura ou um banco sem versão com objetos homônimos
aos do esquema é rejeitado. Índices de cliente, mecânico e
estado suportam as consultas, que retornam ordens por ID crescente. Strings e
números são vinculados a parâmetros SQLite. A leitura usa uma transação para
obter um snapshot consistente da OS e dos filhos. Inserção e atualização usam
`BEGIN IMMEDIATE`, com rollback automático em caso de exceção. O repositório detecta inserções
ignoradas e dependentes que permaneceram após remoção. O repositório
serializa as operações em cada conexão e ativa as chaves estrangeiras por
conexão.

## Compilação e execução

```sh
cmake -S docker -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
ctest --test-dir build -R SQLite --output-on-failure
build/bin/app --help
```

São necessários C++23 com `std::expected`, CMake 3.25+, SQLite 3.37+ e Catch2 3
para testes. Qt6 é necessário quando as fontes oficiais da GUI estiverem
presentes em `src/gui`. O target `components` gera as bibliotecas que têm fontes
disponíveis. Os cenários funcionais CU‑01 a CU‑04 usam as fábricas e repetem cada
cenário em memória, arquivo binário e SQLite temporário. Os testes SQLite no
disco fecham e reabrem a conexão após inserção e atualização, e um trigger de
teste prova o rollback quando a gravação de dependentes falha.


### Módulo de negócio e GUI isolada

```sh
cmake -S docker -B build-business -G Ninja -DM360_BUSINESS_ONLY=ON
cmake --build build-business
ctest --test-dir build-business --output-on-failure

cmake -S docker -B build-gui -G Ninja -DM360_GUI_SOURCE_ROOT=/caminho/para/fontes-oficiais
cmake --build build-gui --target components tests_gui_ioc
ctest --test-dir build-gui -L gui --output-on-failure
```

Para o segundo build, a árvore oficial deve ter `src/gui` e `include/gui`, como
a revisão local de `origin/feat/gui`. O teste de IoC submete o formulário da
janela oficial e reabre os backends binário e SQLite para verificar a gravação.
