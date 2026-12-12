# Histórico das issues e evidências {#m360_historico}

O comparativo parte de `f723cf0`. A tabela registra a entrega das dez issues
e a evolução até a aposentadoria do `FileRepository`. A análise considera os
dois diagramas do documento acadêmico da Sprint 6, que permanece como referência
da equipe.

| Issue | Entrega, arquivos e mudança de API | Dependências e impacto | Commits |
| --- | --- | --- | --- |
| S6-E1-02 (#44) | Forma canônica em `ValueClasses.h`, `ServiceOrder.h` e `OpeningData.h`. Construção padrão ou completa para os dados de abertura. | GUI conserva preenchimento campo a campo. Chamadas com inicialização designada ou parcial requerem migração. | `7f680fa`, `103535d`, `ad162e1` |
| S7-E1-01 (#54) | `IServiceOrderService.h`, `ServiceOrderRepository.h` e contrato de apresentação. `updateIfState` exige gravação condicional atômica. | Serviços, repositórios da equipe e testes precisam adotar as interfaces. Recompilação de implementações externas. | `ab3c78e`, `298f00e`, `e8b9b3b` |
| S7-E3-01 (#55) | `src/dataAccess` e `src/logicaNegocio` com targets próprios no CMake. Modo de build independente. | Uso explícito de `Threads::Threads`. Negócio independente de SQLite e Qt. | `eb45628`, `4804b20` |
| S7-E3-02 (#56) | `src/main.cpp` e `src/presentation/Console.cpp`. Composição convencional. SQLite padrão e seleção de caminho pela CLI. | Entrega a base para S10-E3-08. Fábricas substituem a inclusão direta de repositórios concretos. | `eb45628`, `9c53774`, `ed05d53`, `e9c5031`, `e8b9b3b`, `a5ac888` |
| S10-E3-01 (#60) | SQLite e Data Mapper em `src/dataAccess/SqliteRepository.cpp`. Transações, histórico, verificações de integridade. SQLite passa a ser a única persistência em disco. | SQLite ≥ 3.37 entra no módulo completo, no Docker e no CI. Reusa domínio por valor e habilita evolução versionada para Composite. | `efe3c3c`, `a2d0251`, `298f00e`, `e9c5031`, `a5ac888` |
| S10-E3-02 (#61) | `AppConfig.h` e `AppConfig.cpp`. Singleton e snapshot por valor. | Console, fábricas e apresentação compartilham `ApplicationSettings`. | `d481633`, `1698b7a` |
| S10-E1-02 (#80) | `ServiceOrderApi.h`, `ComponentExport.h` e cabeçalhos de extensão. Símbolos concretos ocultos, contratos públicos disponíveis. | Clientes migram para as fábricas. O Assembler polimórfico do diagrama posterior exige migração coordenada. | `8617fac`, `3456158`, `1698b7a`, `e8b9b3b`, `9296a2b` |
| S10-E3-05 (#82) | Fábricas de repositório, serviço e vista. `makeServiceFactory(ServiceRules)` com extensão individual de regras. | GUI e persistência independem dos validadores específicos da #62. | `8617fac`, `a1df3ce`, `9296a2b` |
| S10-E3-06 (#83) | Targets `dataAccess`, `logicaNegocio` e `gui`. Fontes Qt oficiais e aceitação em worktree separado. | Qt tornou-se condicional ao build da GUI. Qt Test entrou para a suíte de IoC. Símbolos e grafo ELF inspecionados. | `eb45628`, `a1df3ce`, `e8b9b3b`, `a8fc513`, `471a2ea`, `91cb1a5`, `159b54f` |
| S10-E3-07 (#84) | `runApplication` em `Application.cpp`, execução Qt via `QtViewFactory.cpp`. Dependências fornecidas por fábricas e destruídas na ordem inversa. | Prepara a main cliente e recebe extensões da #62. IoC tipada nesta revisão. | `8617fac`, `1698b7a`, `a1df3ce`, `9296a2b`, `471a2ea` |

`1c986d4` introduziu o mapa das tarefas. `66285d8` consolidou os contratos
e os procedimentos iniciais. Na integração, `a8fc513` importou as telas
idênticas à revisão `3d7310d` e `471a2ea` registrou os testes oficiais com
as adaptações de contrato. `da39000`, `e653664` e `56b9aba` são as
reaplicações locais dos ajustes de QTest/Just, seleção da suíte Qt e documentação.

Os hashes acima registram as revisões anteriores à revisão de atomicidade.
Elas estão nas branches locais de segurança
`backup/rayssa-feature-antes-da-revisao` e
`backup/rayssa-integracao-antes-da-revisao`. Para consultar a sequência revisada,
use `git log --first-parent --reverse --oneline f723cf0..HEAD`. Cada mensagem
da entrega começa com o código da issue. As evidências de TDD a seguir
descrevem execuções registradas durante a implementação.

## Aposentadoria do backend binário

Os commits `a5ac888` (trabalho) e `09790e6` (integração) removeram
`FileRepository.cpp`, `FileRepository.hpp`, `FileWriteLock.h` e os três casos
exclusivos de `test_file_repository.cpp`. O requisito acadêmico é persistência
em banco de dados. SQLite tornou-se padrão para o console, as fábricas e a
configuração. O CMake monta `dataAccess` apenas com memória e SQLite.
Serialização do domínio, Data Mapper, Singleton, Handle-Body, Abstract Factory,
injeção e IoC permanecem disponíveis.

A mudança afeta o uso de configuração e os exemplos para a GUI e para a
futura main cliente. A ABI de `ApplicationSettings` mudou, e componentes que
a usam precisam ser recompilados em conjunto. A interface de serviço e o
contrato de atualização condicional foram preservados nesta etapa. A extensão
de regras e os pontos para a evolução de Handle-Body e Composite continuam
no [guia de integração](Integracao.md). As dependências externas do build
completo continuam as mesmas.

A linha de base desta etapa passou com **96/96** na branch de trabalho e
**160/160** na integração. Em RED, testes falharam ao exigir SQLite como
padrão, confirmar o banco no caminho configurado, rejeitar o valor legado 0
e rejeitar `--file` com caminhos válidos. Em GREEN, a fábrica passou a
persistir em SQLite e a CLI repetiu abertura, orçamento, consulta e recusa
com caminho implícito e explícito, reabrindo o armazenamento entre processos.
Os testes funcionais, as disputas concorrentes e as fábricas continuam
cobrindo os dois backends ativos. A IoC Qt reabre o SQLite para conferir a
ordem do formulário. Foram removidos três casos binários e acrescentados
dois de API. As adaptações dos cenários existentes mantiveram suas asserções
de negócio e integridade.

## Validação após a aposentadoria

| Verificação | Branch de trabalho | Integração Qt |
| --- | --- | --- |
| CTest, Just e `just test-docker` | **95/95** | **159/159** |
| ASan, LSan e UBSan | **95/95** | **159/159** |
| Negócio independente | **26/26** | Mesmo módulo |
| Concorrência | Memória e conexões SQLite independentes cobertas | Caso repetido 30 vezes, sem falhas |
| Doxygen e exemplos | Índice e guias gerados. Cliente executado com memória e SQLite. | Índice e guias gerados. Cliente Qt offscreen criou o banco. Houve um aviso de limite de nós para o grafo de um helper de teste da GUI. |

A inspeção ELF confirmou `libdataAccess.so`, `liblogicaNegocio.so` e
`libgui.so`. SQLite está ligado a `dataAccess`. A GUI depende dos tipos de
negócio e de Qt. As fontes de tela seguem idênticas à revisão oficial
`3d7310d`. A validação executada é Linux e local.

## Validações históricas anteriores à aposentadoria

| Verificação | Trabalho | Integração |
| --- | --- | --- |
| CTest, Just e build Docker | **96/96**. A responsável pela entrega também confirmou pessoalmente os 96 testes no Ubuntu e no Docker. | **160/160** na revisão anterior à aposentadoria, com unitários, funcionais, aceitação oficial e IoC Qt. |
| Negócio independente | **26/26** com `M360_BUSINESS_ONLY=ON`. | Mesmo módulo de negócio. |
| ASan, LSan e UBSan | **96/96** | **160/160** |
| Concorrência e persistência | Disputas atômicas entre orçamento e recusa, reconstrução, integridade e rollback. | A disputa foi repetida 30 vezes no caso que cobre os três backends. A GUI persistiu pelo arquivo e pelo SQLite. |
| Auditoria ELF | Visibilidade dos símbolos de negócio e dados verificada. | As três `.so` foram inspecionadas. `gui` e `dataAccess` dependem de `logicaNegocio`, com SQLite ligado apenas a `dataAccess`. |
| Just por destino de CI | Receitas validadas localmente. | `develop` 128, `staging` 71 e `main` 32 casos aprovados localmente. |

Na árvore atual, as evidências de SQLite estão em `test/integration/test_sqlite_repository.cpp`
e `test/integration/test_SqliteRepository.cpp`. A memória é exercitada por
`test/unit/test_FakeRepository.cpp`. O backend binário foi aposentado.
A corrida é controlada pela barreira em `test_concurrent_transitions.cpp`.
O comportamento e as extensões da API aparecem em `test_public_api.cpp`.
O teste de IoC está em `test/integration/gui_ioc/`. O teste `check_exports.cmake`
inspeciona símbolos e dependências. A inspeção e as suítes Qt validadas
são Linux. O pipeline GitLab e a build Windows não fizeram parte das
execuções registradas.

Na revisão dos guias antes da aposentadoria, uma compilação limpa nativa no Ubuntu confirmou
novamente **96/96**. O exemplo externo executou nos três modos de repositório.
O cliente Qt compilou e executou em modo `offscreen`, com criação do arquivo
SQLite. Doxygen gerou as páginas dos cinco guias nas duas árvores. Na
integração, avisou que o grafo do helper de aceitação `require` excedeu o
limite de 100 nós.

## TDD e regressões

| Mudança | Evidência antes da correção | Verificação após a mudança |
| --- | --- | --- |
| Forma canônica de `OpeningData` | Em `a1df3ce`, o baseline passou **92/92**. O novo caso preservou os valores e falhou apenas na asserção sobre a forma agregada. | Construtores explícitos, cópia, atribuição, movimentação e chamada pela GUI passaram. |
| Índice binário truncado | O caso de corrupção falhou em três caminhos de consulta. | A consulta individual, a lista completa e o filtro por cliente rejeitam o índice truncado. |
| Limite de ID SQLite | O teste confirmou que o `CHECK` existente já rejeitava o novo ID fora da faixa. | A caracterização verifica que o rollback mantém a ordem anterior. |
| Encapsulamento | A inspeção reproduziu a presença de `FakeRepository::updateIfState` na tabela dinâmica. | Teste de símbolos passou com fábricas públicas e tipos concretos ocultos. |
| Regras customizáveis | O consumidor externo falhou na compilação antes das interfaces de validação e acesso. | O consumidor instalou suas regras, persistiu a ordem e conferiu estado e histórico. |
| Just e Qt | Just 1.40.0 rejeitava `[default]`. Após corrigir a sintaxe, `just teste all` revelou dois testes Qt ausentes da seleção. | A receita padrão funciona sem o atributo. O critério `gui` foi incluído, e Just passou com os 160 casos da integração. |

## Origem da entrega consolidada

Base do GitLab `6d637670358150b94095bde3b3719b84fefee1a3`, recuperada com
`git fetch origin --prune`. A base contém o checkpoint de infraestrutura
!53, a reorganização de testes de André Luiz (`fd63fc7`, `e5f8aab`,
`a155f41`), a documentação dos testes de GUI de Gabriel/Raposo
(`940332b`, `80ddf78`), a GUI de Ana Gabriela (!36, !39, !43, !44, !45
e `1031283`) e a integração SQLite de Rayssa (!38, `1bc7e89`).
As políticas alternativas de André Luiz entraram por !42 (`6a98037`),
e os testes funcionais foram adequados aos contratos em `c150d0c` (!50).

Da árvore local `feat/pendencias-mecanica360` (`c44d5db`), foram reaplicados
a separação do console (`527b02b`, `2ecfc71`), a prova gráfica entre
processos (`ab111ba`), o uso de política de compilação em cliente
(`bfbed51`) e o inventário acadêmico (`6d72710`, `c44d5db`), todos de
Rayssa Rodrigues. A GUI, suas evidências e os testes oficiais seguiram a
versão da base, preservando as contribuições de Ana Gabriela, Gabriel e
André Luiz. As branches `backup/rayssa-feature-antes-da-revisao` (`35ae4d6`)
e `backup/rayssa-integracao-antes-da-revisao` (`fe38dc6`) foram conferidas
com a versão integrada pela !38. As stashes foram inspecionadas por
inventário e contêm revisões anteriores de Justfile e README.

O worktree antigo em `/tmp/mecanica360-pendencias` consta como ausente e
podável no registro do Git. Seu último commit continuava acessível.
Alterações que só existiam nos arquivos daquele diretório não puderam ser
recuperadas. O worktree principal preserva o documento local da Sprint 6
e seus artefatos de compilação.

## Revisão de integração

A auditoria confirmou novamente a base `6d63767`. Foram recuperadas
as políticas estáticas por operação e os dois cenários de Rayssa Rodrigues
em `56d589a`, o exemplo de cliente de auditoria em `bfbed51` e as
asserções de somente leitura em `fc7f056`. O histórico da branch local
atribui as três contribuições à mesma autora. A interface de política
completa de André Luiz na !42 e o nome do cliente gráfico de Ana Gabriela
na !43 foram preservados. O mapper agora reconstrói a ordem pelo contrato
público `ServiceOrder::fromSnapshot`.

## 11 de dezembro de 2026 — Separação da aceitação

A revisão da Sprint 6 orientou a separação entre cenários funcionais por
interface e jornadas gráficas com armazenamento em disco. Os cenários das
issues #66, #71, #75, #76 e #77 mantêm sua origem e asserções. O rótulo
CTest `gui` foi distribuído entre integração e aceitação pela finalidade.
O suporte de sessão é compartilhado entre as duas suítes. A troca de backend
continua em integração. Os quatro grupos são descritos em [Testes](Testes.md).

Os registros anteriores de Docker, GitLab e LSan descrevem as execuções
daquelas revisões. A nova tentativa de fetch não alcançou o GitLab. A base
disponível localmente continua sendo `6d637670`.

## 12/12/2026 — Revisão da área visível

Reprodução em Qt offscreen, correção do rodapé da abertura, rolagem das páginas,
foco, tabelas e três cenários de aceitação. A referência remota permaneceu em
`6d63767`. Os resultados anteriores de 248 casos são históricos.
