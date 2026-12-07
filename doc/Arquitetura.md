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

app (console convencional)
 ├─ libdataAccess.so ──┬─ liblogicaNegocio.so
 │                     └─ libsqlite3.so.0
 └─ liblogicaNegocio.so

cliente Qt
 ├─ libgui.so ─────────┬─ liblogicaNegocio.so
 ├─ libdataAccess.so   └─ Qt6 Widgets, Gui e Core
 ├─ liblogicaNegocio.so
 └─ Qt6 Widgets

logicaNegocio ── biblioteca padrão C++ e suporte a threads da plataforma
```

`gui` é criada apenas quando as fontes oficiais estão acessíveis. `dataAccess`
liga SQLite mesmo quando a aplicação seleciona memória ou arquivo.
`logicaNegocio` compila e liga independentemente de SQLite e Qt.
`runApplication` pertence a `logicaNegocio` e chama as fábricas recebidas por
interfaces. Os argumentos opcionais no cabeçalho fazem o **cliente** que usa
a fábrica de persistência padrão referenciar `dataAccess`. A GUI chama a
porta `OrderGateway`. O adaptador traduz para `IServiceOrderService`, sem
chamar o repositório.

O CMake aplica visibilidade restrita. `ComponentExport.h` marca os símbolos
públicos das bibliotecas, inclusive na configuração de DLLs. As classes
`ServiceOrderService`, `FakeRepository`, `FileRepository`, `SqliteRepository`
e as telas Qt ficam internas. Os testes que exercitam diretamente as
implementações reutilizam os objetos compilados pelos respectivos targets.
Clientes públicos ligam as bibliotecas compartilhadas.

## Padrões implementados

| Padrão ou mecanismo | Finalidade, classes e localização |
| --- | --- |
| Repository | `include/ServiceOrderRepository.h` define acesso e transição condicional. As três implementações em `src/dataAccess/` guardam o mesmo modelo. `src/logicaNegocio/ServiceOrderService.cpp` usa apenas a interface. |
| Data Mapper | `SqliteOrderMapper`, em `src/dataAccess/SqliteRepository.cpp`, traduz linhas e coleções ordenadas em `ServiceOrder` e seus valores. A reconstrução preserva ID, estado, orçamento e histórico sem disparar transições. |
| Singleton | `AppConfig::instance()` em `src/logicaNegocio/AppConfig.cpp` guarda uma instância por processo, com snapshot por valor e atualização protegida por mutex. O console usa a configuração para compor os componentes. |
| Abstract Factory | `IRepositoryFactory`, `IServiceFactory` e `IViewFactory` em `include/` descrevem a criação de componentes compatíveis. Implementações padrão em `RepositoryFactory.cpp`, `ServiceFactory.cpp` e `QtViewFactory.cpp`. Cada fábrica entrega um `std::unique_ptr` da abstração. |
| Handle-Body | `SqliteRepository` possui `std::unique_ptr<Body>`. O `Body` privado guarda a conexão RAII e o mutex. O handle é não copiável e não oferece movimentação. A fábrica transfere a posse do ponteiro, preservando a conexão no mesmo objeto. |
| Injeção de dependências | A fábrica de serviço recebe `ServiceOrderRepository&`. A vista recebe `IServiceOrderService&`. As políticas de domínio podem entrar por `ServiceRules`. A composição convencional vive em `src/main.cpp`. |
| Inversão de controle | `src/logicaNegocio/Application.cpp` implementa `runApplication`. O cliente fornece configurações e fábricas, e o framework decide quando produzir os objetos, executar a vista e encerrar seus ciclos de vida. |

## Escolha do armazenamento

**A aplicação seleciona um repositório por composição.** O build completo
contém os três backends, mas a fábrica padrão cria apenas aquele indicado em
`ApplicationSettings::repository`. Os padrões da API e do console são
`RepositoryKind::File`, `service_orders.dat` e `index_id.idx`. No console,
`--file DADOS INDICE` troca os caminhos, e `--sqlite BANCO` muda o backend.
A seleção de `RepositoryKind::Memory` está disponível pela API. O
[exemplo compilável](exemplos/cliente.cpp) executa os três modos.
As instâncias independentes podem selecionar backends distintos, como fazem
os testes. A troca de backend envolve arquivos diferentes e não converte
automaticamente os registros.

| Backend | Armazenamento e concorrência | Limitações |
| --- | --- | --- |
| `FakeRepository` | Vetor por instância e contador iniciado em 1. Um mutex no módulo protege as operações, incluindo comparação e gravação. | Dados desaparecem ao destruir a instância. Consultas percorrem o vetor. |
| `FileRepository` | Registros binários serializados por apêndice. Um segundo arquivo guarda ID e offset. Escritores cooperam pelo lock lateral `.lock` associado ao índice. | Instâncias que compartilham dados devem usar o mesmo par de caminhos. O arquivo cresce com as revisões. A recuperação do índice perdido é externa e não há garantia contra perda de energia. |
| `SqliteRepository` | Banco relacional em arquivo, com `:memory:` disponível por conexão. O caminho vem de `sqlitePath`. O construtor abre ou cria o banco. A conexão tem mutex e espera de até 5 s por bloqueios do SQLite. | Pasta pai deve existir. Escritas disputam o bloqueio do SQLite. Esquema de versão incompatível é rejeitado. `:memory:` descarta os dados ao fechar a conexão. |

### Gravação atômica e integridade do arquivo

O orçamento e a recusa são operações incompatíveis enquanto a mesma ordem
está em `PendingBudget`. Cada serviço trabalha em uma cópia, aplica a
transição e chama `updateIfState` com o estado que observou. Se outro serviço
confirmou antes, a atualização condicional falha sem escrever o orçamento
ou o histórico da tentativa perdedora. `update` continua sendo uma operação
incondicional para quem já detém o controle da atualização. Dublês e
implementações externas devem proteger a comparação e a substituição juntas.

No arquivo binário, escritores mantêm o lock do índice durante verificação
do estado, alocação do próximo ID, escrita e publicação. A gravação prepara
um índice temporário no mesmo sistema de arquivos, acrescenta e fecha o
registro de dados e publica o índice por rename. Antes da publicação, leitores
continuam acessando a versão anterior. Uma consulta abre um único índice e
verifica tamanho, ID, offset e correspondência com o registro quando o lê.
Falhas de I/O antes da publicação preservam o índice anterior e a recuperação
tenta remover o apêndice. Um encerramento abrupto pode deixar dados órfãos.
Com dados presentes e índice ausente ou vazio, o backend recusa novas
gravações até a recuperação. O formato de registros e índice foi preservado.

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
