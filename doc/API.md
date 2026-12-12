# API C++ e migração {#m360_api}

A comparação usa `f723cf0` como base. Naquela revisão, os testes instanciavam
`ServiceOrderService(ServiceOrderRepository&)` diretamente e escolhiam classes
concretas ao compor as dependências. A injeção por referência já existia.
O CMake ligava os componentes em `project_lib` estática e usava `fake_repo_lib`
como suporte aos testes. A regra de build do executável era condicional à
presença de `src/main.cpp`, que ainda não existia nessa revisão. Hoje, o ponto de inclusão é
[`ServiceOrderApi.h`](../include/ServiceOrderApi.h). Ele reúne tipos de domínio,
interfaces, configuração, fábricas e o ponto de entrada. Em aplicações Qt,
inclua também [`GuiViewFactory.h`](../include/GuiViewFactory.h).

## Serviço de ordens de serviço

Em `f723cf0`, os oito métodos pertenciam a `ServiceOrderService`, sem
`virtual`. Hoje, são virtuais puros em `IServiceOrderService`, com destrutor
virtual. A implementação padrão fica privada. A tabela omite nomes dos
parâmetros e mantém seus tipos, qualificadores e retornos. A referência
`origin/feat/declarar-service` é anterior ao baseline e contém declarações
por valor. O baseline já usava referências constantes.

| Antes em `ServiceOrderService` | Agora em `IServiceOrderService` |
| --- | --- |
| `std::expected<int, OrderError> openSO(const User&, const OpeningData&)` | Mesma assinatura, virtual pura |
| `std::expected<std::vector<ServiceOrder>, OrderError> searchNewSO(const User&)` | Mesma assinatura, virtual pura |
| `std::expected<void, OrderError> sendBudget(const User&, int, const Budget&)` | Mesma assinatura, virtual pura |
| `std::expected<void, OrderError> rejectDueLackOfStock(const User&, int)` | Mesma assinatura, virtual pura |
| `std::expected<ServiceOrder, OrderError> checkSO(const User&, int)` | Mesma assinatura, virtual pura |
| `std::expected<std::vector<ServiceOrder>, OrderError> checkSO(const User&)` | Mesma assinatura, virtual pura |
| `std::expected<ServiceOrder, OrderError> checkSOById(const User&, int)` | Mesma assinatura, virtual pura |
| `std::expected<std::vector<ServiceOrder>, OrderError> listRejectedDueLackOfStock(const User&)` | Mesma assinatura, virtual pura |

`checkSO(user, id)` delega a `checkSOById(user, id)` no serviço padrão.
A abertura continua restrita ao mecânico. O almoxarife lista pendentes,
envia orçamento, recusa por falta de estoque e consulta por ID as ordens
pendentes de orçamento. O gerente consulta todas as ordens e lista recusadas.
Cliente e mecânico consultam suas próprias ordens conforme as regras de
visibilidade, com as recusadas ocultas para o cliente. Consultas devolvem
valores independentes. Erros de negócio continuam em `std::expected`, com a
grafia pública `OrderError::AcessDenied` preservada. Falhas do armazenamento
podem propagar exceções. Uma transição que perdeu a disputa retorna
`OrderError::InvalidTransition`.

## Repositório e tipos de valor

| Antes em `f723cf0` | Agora |
| --- | --- |
| `int insert(ServiceOrder)` e `void update(const ServiceOrder&)` em `ServiceOrderRepository` | Preservados. `insert` atribui e retorna o ID da cópia persistida. |
| Sem operação condicional no contrato | `virtual bool updateIfState(const ServiceOrder&, OrderStatus) = 0`. Compara o estado e grava atomicamente. Retorna `false` se o ID estiver ausente ou o estado divergir. |
| `std::optional<ServiceOrder> findById(int) const` | Preservada. ID ausente devolve `std::nullopt`. |
| `std::vector<ServiceOrder> listByState(OrderStatus) const`, `listByCustomer(int) const`, `listByMechanic(int) const`, `listAll() const` | Preservadas, todas com retorno `std::vector<ServiceOrder>` e ordem de inserção. |
| O cabeçalho do repositório incluía `ServiceOrder.h` | Usa declaração antecipada. Inclua `ServiceOrderApi.h` ou inclua explicitamente o cabeçalho do tipo completo. |
| `FileRepository::readBatch(std::streampos, size_t) const -> BatchResult`, `int creatNextId() const` e `std::vector<ServiceOrder> findBy(std::function<bool(const ServiceOrder&)>, size_t) const` eram públicos na classe concreta | A classe foi aposentada. Use as consultas do contrato por meio da fábrica padrão. |
| `OpeningData` agregava seis campos públicos, sem construtores declarados | Campos e valores padrão preservados. Construtores e atribuições declarados. Use a construção completa ou preencha os campos após `OpeningData{}`. |
| `ServiceOrder()`, `Vehicle()`, `NecessaryPart()`, `Budget()` e `StatusHistory()` declarados com definição fora da classe | Agora `= default` nas classes. Cópia, atribuição, movimentação e destruição foram declaradas explicitamente. `User()` segue indisponível, agora explícito com `= delete`. |

`OpeningData` oferece estas declarações.

```cpp
OpeningData() = default;
OpeningData(const OpeningData&) = default;
OpeningData& operator=(const OpeningData&) = default;
OpeningData(OpeningData&&) noexcept = default;
OpeningData& operator=(OpeningData&&) noexcept = default;
~OpeningData() = default;
OpeningData(int clientId, Vehicle vehicle, std::string diagnosis,
            std::vector<NecessaryPart> parts, double labor, int deadline);
```

Uma cópia de `OpeningData` mantém suas próprias strings e peças. A validação de dados de
abertura ocorre no serviço. Inicialização designada e listas parciais
herdadas do agregado precisam de migração. O construtor de seis argumentos
é usado pelo console, pelo Data Mapper e pelo [exemplo](exemplos/cliente.cpp).

## Composição e extensões novas desde o baseline

| Arquivo | Antes | API atual |
| --- | --- | --- |
| `ServiceOrderApi.h` | Inclusões escolhidas por cada consumidor | Cabeçalho agregador da API pública. |
| `AppConfig.h` | Sem objeto de composição comum | `ApplicationSettings`, `RepositoryKind`, `void validateSettings(const ApplicationSettings&)`, `static AppConfig& instance()`, `ApplicationSettings snapshot() const`, `void configure(ApplicationSettings)`. |
| `IRepositoryFactory.h` | Construção concreta pelo consumidor | `std::unique_ptr<ServiceOrderRepository> create(const ApplicationSettings&) const` e `const IRepositoryFactory& defaultRepositoryFactory()`. |
| `IServiceFactory.h` | `explicit ServiceOrderService(ServiceOrderRepository&)` | `std::unique_ptr<IServiceOrderService> create(ServiceOrderRepository&) const`, `const IServiceFactory& defaultServiceFactory()` e `std::unique_ptr<IServiceFactory> makeServiceFactory(ServiceRules)`. |
| `IViewFactory.h` e `IServiceOrderView.h` | Sem fronteira de composição para a vista | `std::unique_ptr<IServiceOrderView> create(const ApplicationSettings&) const` e `int run(IServiceOrderService&, const ApplicationSettings&)`. |
| `Application.h` e `GuiViewFactory.h` | Sem ponto de entrada do framework ou fábrica Qt | `int runApplication(const IViewFactory&, const ApplicationSettings& = {}, const IRepositoryFactory& = defaultRepositoryFactory(), const IServiceFactory& = defaultServiceFactory())` e `const IViewFactory& qtViewFactory()` no módulo Qt. |
| `ServiceRules.h` | Validações e permissões internas | `std::expected<void, OrderError> IOpeningValidator::validate(const OpeningData&) const`, `std::expected<void, OrderError> IBudgetValidator::validate(const Budget&) const`, `bool IAccessPolicy::allows(const User&, Operation) const` e `bool IAccessPolicy::canView(const User&, const ServiceOrder&) const`. |

`ApplicationSettings` contém `repository = RepositoryKind::Sqlite`,
`sqlitePath = "mecanica360.db"`, `companyName = "Oficina"` e
`brand = "Mecânica360"`. Caminho, nome e marca são strings.
`RepositoryKind::Sqlite = 1` e `Memory = 2` conservam os valores anteriores.
O valor 0 do antigo `File` é rejeitado pela configuração e pela fábrica
padrão. Os campos `dataPath` e `indexPath` foram removidos.
O console atualiza `AppConfig::instance()` e obtém um snapshot protegido por
mutex. Uma configuração inválida preserva a anterior. `runApplication` trabalha
com uma cópia dos parâmetros recebidos e valida nome e marca antes das
fábricas. Cabe à fábrica de persistência validar os parâmetros que usa.
A ordem de criação é repositório, serviço e vista. A de destruição é a
inversa, também em exceções. Uma fábrica que devolve ponteiro nulo causa
`std::logic_error`. A vista retorna o código de saída e encerra o uso das
referências ao retornar. A fábrica de serviço empresta o repositório. O
chamador o mantém vivo por todo o uso do serviço.

`Operation` enumera `Open`, `ListPending`, `SendBudget`,
`RejectLackOfStock`, `Find`, `List` e `ListRejected`. Um valor vazio em
`ServiceRules` seleciona a regra padrão correspondente. Validadores próprios
são chamados após a autorização e substituem o validador padrão daquela
entrada. Em consultas, a política própria autoriza a operação e filtra os
registros retornados. Na consulta por ID, a existência é verificada primeiro.
A fábrica e os serviços compartilham a posse das regras constantes. Se uma
regra mantém estado mutável e é usada por múltiplas threads, a sincronização
cabe à sua implementação.

As novas implementações incluem `SqliteRepository`, seu `Body`,
`SqliteOrderMapper`, `AppConfig`, as fábricas padrão privadas e a vista Qt
com adaptador `OrderGateway`. `User`, `Vehicle`, `NecessaryPart`, `Budget`,
`StatusHistory`, `OpeningData` e `ServiceOrder` continuam tipos públicos.

## Compatibilidade de código e ABI

- Consumidores que incluíam `ServiceOrderService.h`, `FakeRepository.h`,
  `FileRepository.hpp` ou `SqliteRepository.h` devem migrar para o agregador
  e as fábricas. Os cabeçalhos concretos ativos ficam em `src/`. Os testes unitários
  específicos compartilham os objetos de implementação pelo CMake.
- Repositórios externos, dublês e decoradores devem implementar o novo método
  virtual. Comparar e atualizar sob a mesma seção crítica ou transação faz
  parte do contrato. Encaminhe a operação inteira se o backend já oferece a
  garantia. Implementações existentes e seus clientes precisam recompilar
  porque o novo slot altera a tabela virtual da interface.
- Implementações próprias de serviço devem herdar de `IServiceOrderService`,
  implementar os oito métodos e expor uma fábrica que devolva a interface.
  GUI, ferramentas e testes que ligavam a classe anterior precisam relinkar.
- A API troca objetos C++ e tipos da biblioteca padrão entre bibliotecas.
  Recompile em conjunto usando compilador, biblioteca padrão e configurações
  de ABI compatíveis. A remoção de dois campos de `ApplicationSettings`
  altera o layout da estrutura. Recompile também os clientes, as
  implementações de fábricas e vistas externas e quaisquer componentes que
  trocam essa estrutura por valor ou referência. O layout e os slots de
  `IServiceOrderService` e `ServiceOrderRepository` permanecem os mesmos
  nesta etapa da aposentadoria.
- `OpeningData` mantém os seis campos. Construção designada e construção
  parcial são alterações de compatibilidade de fonte.

Os [exemplos compiláveis](exemplos/) e o [guia de integração](Integracao.md)
mostram como usar os contratos sem incluir cabeçalhos internos.

## Composite e ABI da entrega

`ServiceOrderApi.h` inclui `ServiceItems.h`. Para elaborar o orçamento, crie
uma folha com `ServiceItem(custo, dias)` ou monte um `ServicePackage` com
`add(std::unique_ptr<...>)`. Chame `makeServiceBudget(valorPecas, pacote)` e
passe o `Budget` retornado a `sendBudget`. Índices de filhos começam em zero.
Custo ou prazo fora da faixa são rejeitados. O SQLite grava os componentes
financeiros e prazo do orçamento consolidado.

O layout de `ServiceOrder` passa a conter o handle opaco. Recompile as três
bibliotecas e todos os clientes e extensões que usam a API, inclusive código
que recebe `std::vector<ServiceOrder>` ou `std::expected<ServiceOrder, ...>`.
Os métodos de CU-01 a CU-04 mantêm suas assinaturas. `ServiceOrderService`
tem mudança interna de layout e `SqliteRepository` mantém posse exclusiva.
A sobrecarga `makeServiceFactory<Policy>()` seleciona uma política completa.
A sobrecarga `makeServiceFactory<Opening, BudgetPolicy, Access>()` seleciona
regras individualmente. Use `void` em uma posição para usar a regra padrão
do serviço. Ambas estão no cabeçalho e são instanciadas no consumidor.
A injeção por `makeServiceFactory(ServiceRules)` continua disponível em
tempo de execução.

Repositórios próprios podem chamar `ServiceOrder::fromSnapshot` pela API
pública. Ela recebe a identificação positiva, os dados de abertura, o
mecânico, o estado, o orçamento opcional e o histórico. Os instantes e a
ordem dos eventos são preservados. A função rejeita identificações inválidas
e estados desconhecidos. O mapper SQLite usa a mesma API, dispensando
amizade e o antigo método privado `restore`. A mudança mantém o layout
Handle-Body da entrega anterior e preserva as assinaturas dos casos de uso.
Recompile a partir da develop para adotar a ABI do Handle-Body.
