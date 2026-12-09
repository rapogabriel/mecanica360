# RELATÓRIO DE CONTINUIDADE — MECÂNICA360 (UFOP)

> Memória operacional do projeto. Atualizar ao concluir cada issue, cada fase e cada rodada de validação.
> Não apagar o histórico: acrescentar o estado mais recente no topo e registrar a atualização na seção 13.

## 1. Identificação

| Item | Valor |
|---|---|
| Projeto | `ufop-software-engineering/mecanica360` |
| Base deste relatório | `develop` @ `08fc0d81` (merge da !38) |
| Branch deste relatório | `docs/relatorio-continuidade` |
| Última atualização | 08/12/2026, ~21h (BRT) / 09/12/2026 00h UTC |
| Autoria | Claude (Fase 0 — levantamento). Sem acesso a checkout, build nem WSL nesta sessão. |

## 1.1 ESCOPO VIGENTE (substitui o escopo "todas as issues" da rodada anterior)

Por instrução de 08/12/2026 (noite), o trabalho cobre **somente** dois grupos:

- **Grupo A**: issues em que a responsável é assignee, GUI ou não.
- **Grupo B**: issues relacionadas à GUI, de qualquer responsável (critério: objetivo e critérios de aceitação, não só a menção a biblioteca visual).

Issues fora desse escopo não recebem implementação, auditoria nem alteração. O inventário completo da seção 5 continua como referência histórica; a seção 5.3 abaixo é a lista que vale.

**Conta**: a conta autenticada nas ferramentas do GitLab é `agsturn_` (Ana Gabriela, `gabrielaana36473@gmail.com`). Indicações de que é a pessoa solicitante: os comentários e commits desta frente saem com esse autor e o diretório local `C:\Users\gabri` é compatível. É uma inferência: **confirmar com a responsável**.

### Contagens (conferidas em 08/12/2026 noite)

| Item | Total |
|---|---|
| Issues no projeto | 70 (41 fechadas, 29 abertas) |
| Grupo A (assignee `agsturn_`) | 21 |
| Grupo B (GUI, qualquer responsável) | 16 |
| Em A e B ao mesmo tempo | 14 (#64–#77) |
| **Issues únicas no escopo** | **23** (21 de A + #78 e #85) |
| Excluídas definitivamente | 43 |
| Excluídas provisoriamente, classificação a confirmar | 4 (#80, #83, #84, #86) |

### 5.3 Issues do escopo

| Issue | Título | Responsável | GUI? | Motivo da inclusão | Situação no GitLab |
|---|---|---|---|---|---|
| 15 | "#1" Declarar OrderStatus, OrderError e Role | agsturn_ | Não | Grupo A | Fechada (11/11) |
| 16 | "#2" Declarar classes de valor e User | agsturn_ | Não | Grupo A | Fechada (11/11) |
| 17 | "#3" Declarar struct OpeningData | agsturn_ | Não | Grupo A | Fechada (11/11) |
| 19 | "#5" Declarar ServiceOrder e atribuição do ID | agsturn_ | Não | Grupo A | Fechada (11/11) |
| 22 | "#8" Declarar interface ServiceOrderRepository | agsturn_ | Não | Grupo A | Fechada (11/11) |
| 23 | "#9" Declarar FakeRepository | agsturn_ | Não | Grupo A | Fechada (11/11) |
| 26 | "#12" Declarar ServiceOrderService com as 7 operações | agsturn_ | Não | Grupo A | Fechada (17/11) |
| 64 | [S10-E1-03] Contrato da GUI: mapa de telas e navegação | agsturn_ | Sim | A e B | Aberta; ligação com !37 |
| 65 | [S10-E3-04] Estrutura da aplicação gráfica e navegação | agsturn_ | Sim | A e B | Aberta |
| 66 | [S10-E3-09] Identificação do usuário e perfil | agsturn_ | Sim | A e B | Fechada; auditada (seção 6) |
| 67 | [S10-E3-15] Erros (OrderError) | agsturn_ | Sim | A e B | Fechada; auditada |
| 68 | [S10-E3-10] Mecânico abre OS | agsturn_ | Sim | A e B | Fechada; auditada |
| 69 | [S10-E3-11] Almoxarife lista e envia orçamento | agsturn_ | Sim | A e B | Fechada; auditada |
| 70 | [S10-E3-12] Almoxarife recusa OS | agsturn_ | Sim | A e B | Fechada; auditada |
| 71 | [S10-E3-13] Consulta de OS por perfil | agsturn_ | Sim | A e B | Fechada; auditada; P7 (!40) |
| 72 | [S10-E3-14] Gerente lista recusadas | agsturn_ | Sim | A e B | Fechada; auditada |
| 73 | [S10-E4-02] Revisão visual, usabilidade e doc da GUI | agsturn_ | Sim | A e B | Aberta; exige validação visual |
| 74 | [S10-CP4] Checkpoint 4 – GUI concluída | agsturn_ | Sim (checkpoint da GUI) | A e B | Aberta |
| 75 | [S10-E3-16] Integração da GUI com negócio e persistência | agsturn_ | Sim | A e B | Aberta; sem evidência registrada |
| 76 | [S10-E2-01] Aceitação GUI (Catch2+QTest): Mecânico e Almoxarife | agsturn_ | Sim | A e B | Aberta; !39 |
| 77 | [S10-E2-02] Aceitação GUI: consulta, Gerente e erros | agsturn_ | Sim | A e B | Aberta |
| 78 | [S10-CP5] Checkpoint 5 – Integração GUI, negócio e persistência | (ninguém) | Sim | B: integração da GUI com serviços e persistência; testes de aceitação; depende de #74–#77 | Aberta |
| 85 | [S10-E3-08] Converter main.cpp em aplicação cliente do framework | (ninguém) | Sim | B: critérios exigem operações pela GUI com persistência, aceitação com o cliente e marca alterando a GUI; inicialização da app gráfica | Aberta |

Notas: #78 e #85 não têm o label `GUI` (têm `Checkpoint`/`Etapa4` e `Persistência-Framework`); entraram pelo critério de conteúdo. **Confirmar com a responsável.** Nenhuma delas tem responsável: não assumir que é dela fora do Grupo B.

### Excluídas provisoriamente (a confirmar)

| Issue | Motivo da dúvida |
|---|---|
| 80 [S10-E1-02] API pública, contrato das fábricas e ponto de entrada da IoC | Framework (Rayssa). Pode envolver a fábrica da GUI; critérios não lidos |
| 83 [S10-E3-06] Três bibliotecas dinâmicas (dataAccess, logicaNegocio, gui) | Framework; inclui a biblioteca `gui`; critérios não lidos |
| 84 [S10-E3-07] IoC como mecanismo do framework | Framework; o teste IoC #163 abre a GUI oficial; critérios não lidos |
| 86 [S10-CP8] Checkpoint 8 – DLLs, API pública, IoC e cliente | Checkpoint de framework; depende de #85 |

### Excluídas definitivamente (43)

Issues antigas de domínio e testes (iid 18, 20, 21, 24, 25, 27, 29–38, 40, 41), arquitetura e testes da Sprint 6–9 (43–53, 54–59), regras e persistência (56, 60, 61, 62), checkpoints sem GUI (52, 53, 63, 79, 81), doc final (87) e demais fora da GUI, todas atribuídas a outras pessoas ou sem responsável e sem relação direta com a GUI. Aviso: a lista por iid acima é uma síntese; a conta correta é 70 − 23 − 4 = 43. **Não reauditar nem alterar essas issues.**

## 2. Fases

| Fase | Descrição | Estado |
|---|---|---|
| 0 | Levantamento completo do GitLab e relatório | **Concluída em parte**: issues, MRs e branches listadas; critérios só lidos para parte das issues (ver seção 5) |
| 1 | Concluir todas as issues | Não iniciada. Bloqueio: não há ambiente de build/testes nesta sessão (seção 9) |
| 2 | Auditoria integral | Não iniciada. Parcial: #66–#72 auditadas em 06/12 e 08/12 (seção 6) |
| 3 | Correções | Parcial: P7 corrigido (!40). SegFaults com causa provável e patch proposto, não aplicado |
| 4 | Validação final e encerramento | Não iniciada |

## 3. MRs

| MR | Branch | Estado (conferido 08/12 noite) | Observação |
|---|---|---|---|
| !36 | `feat/gui` | Mesclada em 08/12 | GUI, busca por número (P2-B) |
| !37 | `docs/73-doxygen-mapa-telas` | Aberta, sem reviewer, último commit `36a9d523`, pipeline #56 verde | Doxygen e mapa de telas (#64, #73) |
| !38 | `revisao/rayssa-integracao` | Mesclada em 08/12 | SQLite, arquitetura, IoC (Rayssa) |
| !39 | `test/76-qtest-acceptance` | Aberta, sem reviewer, último commit `6436b1d4`, pipeline #59 132/132 | QTest (#76). Corrige o `-Wunused-result` em `tests/GuiInteraction.h` |
| !40 | `fix/gui-limpar-busca-ao-trocar-usuario` | **Rascunho**, aberta, commit `7b7c57e7`, pipeline #61 verde 133/133 | P7 / #71 |

Nenhuma MR deve ser mesclada ou aprovada sem decisão do grupo.

Branches existentes: `main`, `staging`, `develop` (protegidas), `develop-backup`, `feat/repository`, `feat/tests_`, `docs/73-doxygen-mapa-telas`, `test/76-qtest-acceptance`, `fix/gui-limpar-busca-ao-trocar-usuario`, `docs/relatorio-continuidade`. Não apagar nenhuma.

## 4. CI

`.gitlab-ci.yml` (conferido em `7b7c57e7`): job `run-tests` em eventos de MR, imagem `gcc:16.2-trixie` (Qt do Debian trixie), `QT_QPA_PLATFORM=offscreen`, executa `just teste "$BRANCH"` (filtro de labels `unit|func`, segundo auditorias anteriores). Job `docs:build` em MRs. Testes com label `gui` (ex.: `tests/gui_ioc`) e de integração **não** rodam no CI.

Pipelines relevantes: #53 117/117; #54 132/132; #56 verde (!37); #58 e #59 132/132 (!39); #60 132/133 (falha esperada, reprodução P7); #61 133/133 (!40).

## 5. Inventário de todas as issues (70 work items: 41 fechadas, 29 abertas)

Observação: os números abaixo são os `iid` do GitLab. Nas issues antigas, o título tem outro número (iid 15 = título "#1"; iid 29 = "#15" etc.). Os iids 28, 39 e 42 não existem como issue.

Legenda de "leitura": **lida** = descrição e critérios lidos nesta rodada; **lista** = só título e estado vistos; **aud.** = auditada em rodadas anteriores (comentários no GitLab).

### 5.1 Fechadas (41)

| iid | Título | Leitura | Observação |
|---|---|---|---|
| 15–27 | Declarações e implementações de domínio, FakeRepository, ServiceOrderService (títulos "#1" a "#13") | lista | Fechadas em novembro. Não reauditadas. |
| 29–38 | CT-01 a CT-04 e CU-01 a CU-04, build (títulos "#15" a "#24") | lista | Cobertas pelos funcionais CT-xx no CI (ex.: CT-04.x nos pipelines #58/#59). |
| 40 | Guia de estilo e revisão de código (ERS 6.4a) | lista | Revisão de código: sem evidência levantada |
| 44 | [S6-E1-02] Forma canônica nas classes de valor e domínio | lista | Fechada em 08/12 |
| 54 | [S7-E1-01] Contratos das camadas | lista | Fechada em 08/12 (Rayssa, !38) |
| 55 | [S7-E3-01] Separar dataAccess e logicaNegocio | lista | idem |
| 56 | [S7-E3-02] main.cpp convencional | lista | idem |
| 60 | [S10-E3-01] SqliteRepository (Data Mapper) | lista | idem |
| 61 | [S10-E3-02] Singleton AppConfig | lista | idem |
| 66 | [S10-E3-09] Identificação do usuário e perfil | **lida, aud.** | Ver seção 6 |
| 67 | [S10-E3-15] Tratamento de erros (OrderError) | **lida, aud.** | Ver seção 6 |
| 68 | [S10-E3-10] Mecânico abre OS | **lida, aud.** | Ver seção 6 |
| 69 | [S10-E3-11] Almoxarife lista pendentes e envia orçamento | **lida, aud.** | Ver seção 6 |
| 70 | [S10-E3-12] Almoxarife recusa OS | **lida, aud.** | Ver seção 6 |
| 71 | [S10-E3-13] Consulta de OS por perfil | **lida, aud.** | Ver seção 6 e P7 |
| 72 | [S10-E3-14] Gerente lista recusadas | **lida, aud.** | Ver seção 6 |
| 80 | [S10-E1-02] API pública, fábricas, IoC | lista | Fechada em 08/12 |
| 82 | [S10-E3-05] Fábricas (Abstract Factory) | lista | idem |
| 83 | [S10-E3-06] Três bibliotecas dinâmicas | lista | idem |
| 84 | [S10-E3-07] IoC como mecanismo do framework | lista | idem |

### 5.2 Abertas (29)

| iid | Título | Leitura | Estado inicial / observação |
|---|---|---|---|
| 41 | [#27] Integrar Sanitizers (opcional) | lista | Relevante para o diagnóstico dos SegFaults (ASan) |
| 43 | [S6-E1-01] Extrair IServiceOrderService | lista | Atribuída a André em planejamento anterior; interface existe pela !38. Verificar se pode fechar |
| 45 | [S6-E1-03] Forma canônica de FakeRepository, FileRepository, ServiceOrderService | lista | Não lida |
| 46 | [S6-E1-04] Reorganizar diretórios e build (sem main de testes) | lista | Não lida |
| 47 | [S6-E2-01] Testes unitários em Catch2, um arquivo por classe | lista | Não lida |
| 48 | [S6-E2-02] Testes de FileRepository, ServiceOrderService e globais (friend) | lista | Não lida |
| 49 | [S6-E2-03] Funcionais só por interfaces (Catch2/BDD, sem main próprio) | lista | Não lida |
| 50 | [S6-E4-01] Documentar testes (Doxygen) | lista | Não lida |
| 51 | [S6-E3-01] CI: compilar e rodar todas as suítes em cada MR e push | lista | Relaciona-se ao filtro `unit|func` e a testes `gui`/integração fora do CI |
| 52 | [S6-CP1] Checkpoint 1 | lista | Checkpoint (verificação, depende do grupo) |
| 53 | [S6-CP2] Checkpoint 2 | lista | idem |
| 57 | [S8-E2-01] Template Handle-Body + testes | lista | Não lida |
| 58 | [S8-E3-01] Aplicar Handle-Body às classes concretas | lista | Não lida |
| 59 | [S9-E3-01] Composite de itens de serviço (bônus) | lista | Bônus; não lida |
| 62 | [S10-E3-03] Customização das regras em C++ em tempo de compilação | lista | Não lida |
| 63 | [S10-CP3] Checkpoint 3 | lista | Checkpoint |
| 64 | [S10-E1-03] Contrato da GUI: mapa de telas e navegação | aud. parcial | Tem verificação de 08/12; ligada à !37 (aberta) |
| 65 | [S10-E3-04] Estrutura da aplicação gráfica e navegação | lista | Não lida; atribuída a agsturn_ |
| 73 | [S10-E4-02] Revisão visual, usabilidade e documentação da GUI | lista | Exige validação visual (manual) |
| 74 | [S10-CP4] Checkpoint 4 – GUI concluída | lista | Checkpoint |
| 75 | [S10-E3-16] Integração da GUI com negócio e persistência | **lida** | Dois critérios sem marcação: persistir após reiniciar com os dois repositórios; trocar repositório não altera GUI/negócio. Sem comentário de evidência. Indício: teste IoC `tests/gui_ioc/test_gui_ioc.cpp` (SQLite, mesmo processo) |
| 76 | [S10-E2-01] Testes de aceitação da GUI (Catch2 + QTest): Mecânico e Almoxarife | aud. parcial | Evidências da !39 comentadas; !39 aberta |
| 77 | [S10-E2-02] Testes de aceitação: consulta, Gerente e erros | lista | Provavelmente coberto em parte por `test_acceptance_search_by_id.cpp` e `test_acceptance_query_manager.cpp`; não verificado |
| 78 | [S10-CP5] Checkpoint 5 | lista | Checkpoint |
| 79 | [S10-CP6] Checkpoint 6 | lista | Checkpoint |
| 81 | [S10-CP7] Checkpoint 7 | lista | Checkpoint |
| 85 | [S10-E3-08] main.cpp como aplicação cliente do framework | lista | Não lida |
| 86 | [S10-CP8] Checkpoint 8 | lista | Checkpoint |
| 87 | [S10-E4-01] Doxygen final, README e evidências de persistência | lista | Não lida |

**Itens nunca lidos nesta rodada**: critérios de aceitação das abertas, exceto #75. Primeira tarefa da Fase 0 pendente: ler cada uma e preencher a coluna de critérios.

## 6. Auditoria já feita: #66, #67, #68, #69, #70, #71, #72

Todas têm auditoria de 06/12 (código e testes lidos) e verificação de 08/12 à noite (números dos pipelines #58 e #59). Em todas, cada critério tem teste de CI identificado; nenhum critério está marcado; validação manual e confirmação do grupo pendentes. Não comentar novamente sem informação nova.

Ressalvas abertas:

1. **#66, critério 3**: o `User` escolhido chega ao serviço em duas partes no CI (identificação→janela; janela→serviço). O ponta a ponta está em `tests/gui_ioc/test_gui_ioc.cpp` (label `gui`, fora do CI) e hoje termina em SegFault local (seção 7). Não contar como evidência limpa.
2. **#67**: `kAll` em `tests/unit/test_gui_error_messages.cpp` é manual; novo valor de `OrderError` não falharia teste.
3. **#71**: P7 corrigido na !40 (comentário de 09/12 UTC). Defeito era `searchEdit` mantido após logout.

Numeração de testes: os números citados nos comentários (#90, #99, etc.) são da numeração dos pipelines #58/#59. No #61 o teste novo desloca a numeração. A execução local de 166 testes tem outra numeração (ex.: #105–#108 são os cenários de busca; #163 é o IoC).

## 7. Problemas abertos

| ID | Problema | Evidência | Prioridade | Estado |
|---|---|---|---|---|
| S1 | 5 testes terminam em SegFault no WSL (#105–#108, #163 na numeração local). Catch2 reporta asserções aprovadas, processo cai no encerramento | Execução local informada: 161/166; GDB do #105: `exit` → `QObject::~QObject` → `QPointingDevice::~QPointingDevice` → `QInputDevice::~QInputDevice` | P1 | Causa **provável, não confirmada** (abaixo). Patch proposto, **não aplicado** |
| S2 | `-Wunused-result` em `signIn` (`test_acceptance_search_by_id.cpp`, `QTest::qWaitForWindowExposed(&window);`) | Lido no código em `7b7c57e7`; commit `6436b1d4` da !39 corrige o mesmo padrão em `tests/GuiInteraction.h` | P2 | Confirmado. Correção: `REQUIRE(QTest::qWaitForWindowExposed(&window));`. Depende da !39 ou de MR pequena |
| S3 | `kAll` manual em #67 | Ver seção 6 | P2 | Proposta: `switch` sem `default` + `-Werror=switch`; confirmar leitura de `ErrorMessages.cpp` |
| S4 | Testes `gui`/integração fora do CI | `-L ^(unit|func)$` | P2 | Incluir só depois de S1 resolvido e validado na imagem do CI |
| S5 | P8: `objectName` repetidos | Nenhuma falha comprovada; busca de código do GitLab retornou vazio para `setObjectName` | P3 | **Não investigado**; precisa de `grep` local |
| S6 | Validação manual da GUI nunca realizada | — | P1 (para #73/#74) | Pendente (pessoa) |

### Diagnóstico S1 (hipótese)

- Os 5 testes que caem são os únicos que usam simulação de entrada do QTest (`keyClicks`, `keyClick`, `mouseClick`). Os demais testes de GUI usam a mesma `QApplication` estática (`tests/GuiTestApp.h::ensureApp`) e terminam sem crash.
- A `develop` e a !40 não são a causa: o arquivo de busca já existia na `develop` (!36).
- No CI (Qt do Debian trixie) os mesmos cenários passam; no WSL (Ubuntu 24.04, Qt 6.4.2) caem. Coerente com um problema de versão ou de ordem de destruição, não confirmado.
- **Experimento de confirmação** (rodar no WSL): trocar `static QApplication app(...)` por `static auto* app = new QApplication(...)` (nunca destruída) e rodar só o #105. Sumiu o crash → destruição no `exit` confirmada. Continuou → build separado com ASan.
- **Correção proposta**: guardar a aplicação em ponteiro em `GuiTestApp.h`, criar em `ensureApp()` e destruir com `destroyApp()` num listener Catch2 (`testRunEnded`), em um único `.cpp` por executável; fazer o `test_gui_ioc.cpp` usar o mesmo mecanismo. Equivale ao `QTEST_MAIN`. Não ignorar testes, não alterar label nem CTest.

## 8. Decisões técnicas vigentes (informadas pela responsável; não alterar sem confirmação)

- **P1-C**: manter Catch2; QTest só para interação/aceitação da GUI; vincular `Qt6::Test` apenas aos alvos de teste; sem QtTest na biblioteca de produção; CMake mínimo.
- **P2-B**: busca direta por número da OS na T4 (já integrada pela !36). Decisão tomada pela responsável pela GUI, sem resposta do grupo; validação coletiva pendente.
- Preservar trabalho dos colegas (André: #43; Rayssa: #54, #55, #56, #60, #61, #80, #82, #83, #84).
- Arquitetura: GUI → `IServiceOrderService` via adaptador (`OrderGatewayAdapter`, `src/presentation/QtViewFactory.cpp`); sem acesso direto ao banco nas telas; sem serviços paralelos.

## 9. Bloqueios

- **Ambiente**: a sessão do Claude que produziu este relatório tinha só ferramentas de API do GitLab (leitura, branch, commit, comentários, MRs). Sem checkout, compilador, Qt, Docker nem WSL. Não é possível implementar C++ com validação nem rodar `just teste all`.
- **Execução local (WSL)** é da responsável: `just --set build_dir build-wsl teste all` já executado (161/166, 5 SegFaults). Reexecutar após a correção S1.
- **Decisões do grupo**: merge/aprovação de !37, !39, !40; confirmação coletiva dos critérios; checkpoints (#52, #53, #63, #74, #78, #79, #81, #86).

## 10. Dependências

- #75 depende de #74 e #60. #72 depende de #71. #69/#70 dependem de #66/#67. #66–#70 dependem de #65.
- S2 depende de !39 (ou MR pequena separada).
- S4 (GUI no CI) depende de S1.
- #51 (CI) relaciona-se a S4.

## 11. Ambiente de execução local conhecido

WSL Ubuntu 24.04, CMake 3.28.3, Ninja 1.11.1, GCC 13.3.0, Qt 6.4.2, Catch2, SQLite 3.45.1, GDB 15.1. Diretório: `/mnt/c/Users/gabri/Documents/Codex/mecanica360`; build separado `build-wsl`; `QT_QPA_PLATFORM=offscreen`. Comando: `just --set build_dir build-wsl teste all`. Aviso XKB não fatal. **Commit testado localmente: não informado** (confirmar com `git log -1`; a recomendação era `7b7c57e7`).

## 12. Próxima ação exata

1. (Responsável, WSL) `git status`, `git log -1 --oneline`; rodar o experimento `new QApplication` no teste #105 e informar o resultado.
2. (Claude) Com o resultado, preparar o diff do S1 (listener Catch2 ou ASan) numa branch de trabalho própria, sem tocar em `develop`.
3. (Claude, só API) Ler os critérios das 28 issues abertas restantes e completar a seção 5.2.
4. (Claude) Comentar na #75 apenas depois de checar o código de `QtViewFactory.cpp` e `test_gui_ioc.cpp`.

## 13. Histórico de atualizações do relatório

| Data | Autor | Mudança |
|---|---|---|
| 08/12/2026 noite | Claude | Criação. Fase 0 parcial: 70 work items, 5 MRs, branches, CI. Diagnóstico S1 (hipótese), S2 confirmado, S3–S6 registrados. Nenhum código de produção alterado. |
| 08/12/2026 noite (2) | Claude | Escopo reduzido: Grupo A (assignee `agsturn_`, 21) + Grupo B (GUI, 16); 23 issues únicas. Seção 1.1 e 5.3 criadas. Conta inferida, a confirmar. 4 issues a confirmar (#80, #83, #84, #86). Fase 0 do escopo: classificação feita; leitura dos critérios de #64, #65, #73, #74, #76, #77 e das 7 declarações antigas ainda pendente. |
