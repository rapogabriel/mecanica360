# Arquitetura, padrões e persistência {#m360_arquitetura}

O núcleo implementa os casos de abertura, orçamento, recusa por falta de
estoque e acompanhamento de ordens de serviço. O [contrato C++ e sua evolução](API.md)
detalham a API. O [guia de integração](Integracao.md) descreve a composição
pelos clientes e os procedimentos de build.

## Camadas e contratos

```text
                             cliente
                     configuração + fábricas
                                |
                         runApplication
         |                 chama create                 |
 IRepositoryFactory       IServiceFactory         IViewFactory
         |                      |                       |
 ServiceOrderRepository <── IServiceOrderService <── IServiceOrderView
         |                 referência emprestada          |
    implementação        ServiceOrder e valores   na GUI: OrderGateway
                                |
                            ServiceRules
                  IOpeningValidator · IBudgetValidator
                              IAccessPolicy
```

As setas do serviço e da vista representam chamadas por contrato. A lógica de
negócio inclui a interface do repositório para compilar. Durante a ligação,
as bibliotecas concretas de apresentação e dados reutilizam o código de
domínio que está em `logicaNegocio`.

```text
Dependências de ligação no Linux

app / app_conventional
 ├─ libdataAccess.so ──┬─ liblogicaNegocio.so
 │                     └─ libsqlite3.so.0
 └─ liblogicaNegocio.so

app_gui (cliente Qt)
 ├─ libgui.so ─────────┬─ liblogicaNegocio.so
 ├─ libdataAccess.so   └─ Qt6 Widgets, Gui e Core
 ├─ liblogicaNegocio.so
 └─ Qt6 Widgets

logicaNegocio ── biblioteca padrão C++ e suporte a threads da plataforma
```

`gui` é criada apenas quando as fontes oficiais estão acessíveis. `dataAccess`
liga SQLite também quando a aplicação seleciona memória.
`logicaNegocio` compila e liga independentemente de SQLite e Qt.
`runApplication` pertence a `logicaNegocio` e chama as fábricas recebidas por
interfaces. Os argumentos opcionais no cabeçalho fazem o **cliente** que usa
a fábrica de persistência padrão referenciar `dataAccess`. A GUI chama a
porta `OrderGateway`. O adaptador traduz para `IServiceOrderService`, sem
chamar o repositório.

O CMake aplica visibilidade restrita. `ComponentExport.h` marca os símbolos
públicos das bibliotecas, inclusive na configuração de DLLs. As classes
`ServiceOrderService`, `FakeRepository`, `SqliteRepository`
e as telas Qt ficam internas. Os testes que exercitam diretamente as
implementações reutilizam os objetos compilados pelos respectivos targets.
Clientes públicos ligam as bibliotecas compartilhadas.

## Padrões implementados

| Padrão ou mecanismo | Finalidade, classes e localização |
| --- | --- |
| Repository | `include/ServiceOrderRepository.h` define acesso e transição condicional. As duas implementações em `src/dataAccess/` guardam o mesmo modelo. `src/logicaNegocio/ServiceOrderService.cpp` usa apenas a interface. |
| Data Mapper | `SqliteOrderMapper`, em `src/dataAccess/SqliteRepository.cpp`, traduz linhas e coleções ordenadas em `ServiceOrder` e seus valores. A reconstrução usa `ServiceOrder::fromSnapshot` e preserva ID, estado, orçamento e histórico sem disparar transições. |
| Singleton | `AppConfig::instance()` em `src/logicaNegocio/AppConfig.cpp` guarda uma instância por processo, com snapshot por valor e atualização protegida por mutex. O console usa a configuração para compor os componentes. |
| Abstract Factory | `IRepositoryFactory`, `IServiceFactory` e `IViewFactory` em `include/` descrevem a criação de componentes compatíveis. Implementações padrão em `RepositoryFactory.cpp`, `ServiceFactory.cpp` e `QtViewFactory.cpp`. Cada fábrica entrega um `std::unique_ptr` da abstração. |
| Handle-Body | `ServiceOrder` e `ServiceOrderService` encapsulam o estado em `Body` opaco, com `HandleBody<T>`. O repositório SQLite mantém seu corpo RAII com conexão e mutex e proíbe cópia e movimento. |
| Composite | `ServiceComponent` define a operação de estimativa. `ServiceItem` é a folha e `ServicePackage` agrega filhos de forma recursiva. `makeServiceBudget` integra a estimativa ao orçamento. |
| Factory Method | Os métodos virtuais `IRepositoryFactory::create`, `IServiceFactory::create` e `IViewFactory::create` delegam aos provedores a escolha de cada produto. As três fábricas tipadas são injetadas juntas no ponto de composição. Não existe um registro dinâmico de provedores por nome. |
| MVC | Os widgets Qt renderizam dados e emitem ações. `MainWindow` coordena a navegação e `OrderGateway` encaminha operações ao modelo pelo serviço. A coordenação é distribuída entre a janela e os handlers Qt. |
| Customização | `makeServiceFactory<Policy>()` seleciona uma política completa em compilação. A versão com três tipos escolhe abertura, orçamento e acesso separadamente. A sobrecarga com `ServiceRules` recebe validadores e políticas em execução. Fábricas substituíveis permitem trocar persistência, serviço e vista. |
| Injeção de dependências | A fábrica de serviço recebe `ServiceOrderRepository&`. A vista recebe `IServiceOrderService&`. As políticas de domínio podem entrar por `ServiceRules`. A composição convencional vive em `src/presentation/ConsoleMain.cpp`. |
| Inversão de controle | `src/logicaNegocio/Application.cpp` implementa `runApplication`. O cliente fornece configurações e fábricas, e o framework decide quando produzir os objetos, executar a vista e encerrar seus ciclos de vida. |

## Propriedade e semântica de valor

```text
ServiceOrder  ◆── HandleBody<Body> ◆── Body (abertura, estado, orçamento e histórico)
ServiceOrderService ◆── HandleBody<Body> ◆── Body ──> ServiceOrderRepository&
SqliteRepository ◆── Body ◆── conexão SQLite e mutex
ServiceComponent <|── ServiceItem
ServiceComponent <|── ServicePackage ◆── 0..* ServiceComponent
ServiceComponent ──> makeServiceBudget ──> Budget ──> ServiceOrder
```

O losango representa composição. A ordem copia todo o seu corpo. Ao mover,
a origem volta ao estado de ordem vazia, podendo ser consultada e reutilizada.
O serviço mantém empréstimo do repositório e posse compartilhada de políticas
imutáveis. As interfaces puras não possuem estado a ocultar. `OpeningData`,
`Budget`, `Vehicle` e demais valores pequenos compõem os contratos públicos
e conservam representação direta.

A árvore do orçamento tem filhos de posse exclusiva e cópia profunda. A
forma agregada retém peças, mão de obra e prazo com `Budget`. Isso conserva
os contratos de CU-01 a CU-04 e o esquema SQLite 1. O escopo da #59 pede
agregação para elaboração do orçamento. A edição de pacotes salvos entre
sessões exigiria modelagem própria da hierarquia e confirmação na ERS.

## Evolução arquitetural e divergência da Sprint 6

O histórico integra interfaces e DI convencional antes do ponto de entrada
`runApplication`. Consulte `f723cf0`, `8617fac`, `4993706` e a integração
!38 para recuperar as etapas, conforme descrito no histórico de entrega.
Os testes atuais comprovam a composição convencional e a composição com IoC
na mesma revisão. Eles não datam a aprovação que a CP7 pede.

O documento da Sprint 6 traz um desenho com `Assembler::load`, criadores
registrados por nome e DLLs independentes por serviço. Já a #86 pede três
bibliotecas, fábricas tipadas, API pública e IoC. No desenho implementado,
ELF confirma dependências de GUI e dados em `logicaNegocio`. Em particular,
as fábricas tipadas são ligadas ao cliente e não podem trocar uma DLL de
serviço individual por nome na inicialização. A exigência acadêmica de carga
dinâmica por nome permanece sujeita ao enunciado original ou à confirmação
formal do grupo e do professor.

## Escolha do armazenamento

**A aplicação seleciona um repositório por composição.** A fábrica padrão
cria a implementação indicada em `ApplicationSettings::repository`.
`RepositoryKind::Sqlite` é o padrão e a única opção que persiste em disco.
O caminho padrão é `mecanica360.db`, relativo ao diretório de execução.
O console aceita `--sqlite BANCO` para trocar o caminho. Selecione
`RepositoryKind::Memory` pela API para usar o backend em memória.
O [exemplo compilável](exemplos/cliente.cpp) exercita as duas opções.

| Backend | Armazenamento e concorrência | Limitações |
| --- | --- | --- |
| `FakeRepository` | Vetor por instância e contador iniciado em 1. Um mutex no módulo protege as operações, incluindo comparação e gravação. | Dados desaparecem ao destruir a instância. Consultas percorrem o vetor. |
| `SqliteRepository` | Banco relacional em arquivo, com `:memory:` disponível por conexão. A conexão tem mutex e espera de até 5 s por bloqueios do SQLite. | A pasta pai deve existir. Escritas disputam o bloqueio do SQLite. Esquema de versão incompatível é rejeitado. `:memory:` descarta os dados ao fechar a conexão. |

### Atualização atômica

O orçamento e a recusa são operações incompatíveis enquanto a mesma ordem
está em `PendingBudget`. Cada serviço trabalha em uma cópia, aplica a
transição e chama `updateIfState` com o estado que observou. Se outro serviço
confirmou antes, a atualização condicional falha sem escrever o orçamento
ou o histórico da tentativa perdedora. `update` continua sendo uma operação
incondicional para quem já detém o controle da atualização. Dublês e
implementações externas devem proteger a comparação e a substituição juntas.

A implementação binária foi aposentada pelo requisito de usar banco de
dados. Sua contribuição permanece no Git. O
[guia de integração](Integracao.md#migração-de-dados-binários) descreve como
tratar arquivos legados encontrados fora das árvores ativas.

### Esquema SQLite e transações

O schema usa tabelas `STRICT` e `PRAGMA user_version = 1`. A criação é
transacional. Um banco sem versão com objetos homônimos ou de versão
incompatível gera erro. A conexão ativa `PRAGMA foreign_keys = ON`.

| Tabela | Campos e chaves |
| --- | --- |
| `orders` | `id` inteiro autoincrementável, PK, de 1 a 2.147.483.647. Colunas `client_id`, `mechanic_id`, `plate`, `model`, `vehicle_year`, `diagnosis`, `labor`, `deadline` e `status`. Cliente e mecânico são IDs escalares do domínio. |
| `order_parts` | PK `(order_id, position)`. Guarda `description` e `quantity`, na ordem da lista. |
| `order_budgets` | `order_id` é PK. Guarda `parts_value`, `labor_value` e `deadline`. Uma linha equivale a um orçamento presente. |
| `order_history` | PK `(order_id, position)`. Guarda `previous_status`, `new_status`, `responsible_id` e `instant`. |

As tabelas filhas usam `order_id REFERENCES orders(id) ON DELETE CASCADE`.
Os índices `orders_client(client_id, id)`, `orders_mechanic(mechanic_id, id)`
e `orders_status(status, id)` atendem os filtros do repositório. As consultas
retornam ordens por ID crescente. Os estados persistidos são
`PendingBudget = 0`, `PendingAcceptance = 1` e `RejectedLackOfStock = 2`.

O Mapper usa parâmetros vinculados e lê as linhas filhas ordenadas por
`position`. Uma consulta usa `BEGIN` para ler ordem, peças, orçamento e
histórico no mesmo snapshot. Inserção e atualização usam `BEGIN IMMEDIATE`.
Na atualização condicional, o estado é consultado e comparado dentro dessa
transação. Só então são gravados a ordem e seus dependentes. A operação
valida o efeito dos comandos de escrita e confirma com `COMMIT` após gravar
todos os dados. Em erro, o objeto da transação aplica rollback quando
necessário. Gravações ignoradas, dependentes que não foram removidos e
violações de integridade causam falha em vez de confirmar um registro parcial.

## Limites observados pelas quatro suítes

Os testes unitários exercitam objetos do domínio e widgets isolados. Os
funcionais dependem da API e das fábricas públicas. Os testes de integração
observam a comunicação entre bibliotecas e executam verificações específicas
do SQLite, inclusive por gatilhos em arquivos descartáveis.

Em aceitação, `AcceptanceWorld` mantém o diretório vivo até o encerramento
do serviço e da conexão. O adaptador encaminha ações das telas ao serviço
real. O executável `acceptance_tests` usa os objetos Qt para inspecionar
controles tipados. A dependência `acceptance_api_tests` entra por
`runApplication` e `qtViewFactory`, sem ligar os objetos internos da GUI.
O segundo caminho permite verificar também a troca de processo. O estado
observável continua disponível por `ServiceOrderRepository`. Nenhum campo
privado ou símbolo adicional faz parte da API para atender aos testes.

## Dimensionamento das páginas Qt

A função interna `scrollablePage` em `src/gui/ScrollablePage.h` transfere a
propriedade do conteúdo ao QScrollArea e acompanha mudanças de foco durante
a vida da área. MainWindow coloca essas áreas na pilha. OpenOrderScreen cria
sua própria área acima das ações e entra diretamente na pilha para evitar
rolagem duplicada. As telas mantêm o mesmo OrderGateway e os mesmos sinais.
