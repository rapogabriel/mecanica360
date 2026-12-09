# PROMPT DE CONTINUIDADE — CLAUDE / UTIA (MECÂNICA360)

Atualizado em 08/12/2026 (noite). Copiar o bloco abaixo e enviar à próxima instância.

---

Antes de executar qualquer ação, leia integralmente o relatório técnico `RELATORIO_CONTINUIDADE_MECANICA360.md` (branch `docs/relatorio-continuidade` ou onde estiver mais recente) e este prompt de continuidade. Confira o estado atual do GitLab e do repositório. Não repita tarefas já concluídas sem necessidade. Atualize os documentos de continuidade depois de cada etapa relevante. Preserve as alterações existentes e continue a partir da próxima ação registrada.

## Projeto

Mecânica360 (UFOP, Engenharia de Software), repositório GitLab `ufop-software-engineering/mecanica360`. C++23, Qt 6, Catch2, SQLite, Just. Objetivo desta frente: concluir as issues do GitLab, auditar cada uma, corrigir o que a auditoria achar e manter o relatório de continuidade atualizado.

## ESCOPO (vigente desde 08/12/2026, noite)

Somente duas categorias: **A** = issues com assignee `agsturn_` (Ana Gabriela; conta inferida, confirmar) e **B** = issues relacionadas à GUI, de qualquer responsável. Não ampliar para issues de outras pessoas sem relação direta com a GUI.

**23 issues únicas**: #15, #16, #17, #19, #22, #23, #26 (declarações antigas, fechadas); #64, #65, #66–#72, #73, #74, #75, #76, #77 (GUI, A e B); #78 e #85 (B, sem responsável, inclusão por conteúdo, confirmar).

**A confirmar**: #80, #83, #84, #86 (framework com componente de GUI), provisoriamente fora. **Fora**: as demais 43. Detalhe e motivos: relatório, seções 1.1 e 5.3. Esse escopo substitui o "todas as issues" do prompt anterior.

## Estado

- `develop` @ `08fc0d81`. MRs abertas e **sem merge, sem aprovação**: !37 (docs), !39 (QTest, #76), !40 (rascunho, P7/#71, commit `7b7c57e7`, pipeline #61 verde 133/133). Mescladas: !36 (GUI), !38 (SQLite/IoC).
- 70 work items: 41 fechados, 29 abertos. Lista completa e estado em `RELATORIO_CONTINUIDADE_MECANICA360.md`, seção 5. Os critérios das abertas (exceto #75) ainda não foram lidos.
- Fase 0 parcial. Fases 1–4 não iniciadas (sem ambiente de build na sessão anterior).
- #66–#72: auditadas (06/12 e 08/12 noite); nenhum critério marcado; validação manual e confirmação do grupo pendentes.
- Execução local `just teste all` no WSL: 166 testes, 161 passaram, 5 SegFault no encerramento (#105–#108 busca por número; #163 IoC). Hipótese: destruição da `QApplication` estática com dispositivos do QTest no `exit` (Qt 6.4.2). **Não confirmada.**

## Arquivos alterados até agora

- Na !40: `include/gui/OrderListScreen.h`, `src/gui/OrderListScreen.cpp`, `src/gui/MainWindow.cpp`, `tests/unit/test_gui_user_switch.cpp` (31 linhas).
- Nesta branch: apenas `RELATORIO_CONTINUIDADE_MECANICA360.md` e `PROMPT_CONTINUIDADE_CLAUDE_UTIA.md`.

## Testes e resultados reais

Pipelines: #53 117/117; #54 132/132; #58/#59 132/132; #60 132/133 (falha esperada); #61 133/133. WSL: 161/166. A suíte completa **nunca passou sem SegFault**.

## Decisões que não podem mudar sem confirmação

P1-C (Catch2 + QTest; `Qt6::Test` só nos alvos de teste), P2-B (busca por número da OS na T4). Arquitetura GUI → `IServiceOrderService` por adaptador; sem acesso a banco nas telas.

## Depende da responsável

Rodar comandos no WSL e informar resultados; validação manual da GUI; decisões sobre merge/aprovação das MRs; confirmação do grupo.

## Próximas ações exatas

0. (Escopo) Pedir confirmação da conta, de #78 e #85 dentro do escopo e de #80, #83, #84, #86 fora. Depois ler descrição, critérios e comentários de #64, #65, #73, #74, #76, #77 e das 7 declarações antigas, e registrar no relatório.

1. Pedir o resultado do experimento do SegFault: trocar a `QApplication` estática por `new QApplication` sem `delete` em `tests/GuiTestApp.h` e rodar só o teste de busca #105; pedir também `git status` e `git log -1 --oneline`.
2. Conforme o resultado, preparar a correção (listener Catch2 chamando `destroyApp()` em `testRunEnded`, ou ASan em build separado). Branch própria; não tocar em `develop`.
3. Ler os critérios das issues abertas e completar o relatório (seção 5.2).
4. S2: `REQUIRE(QTest::qWaitForWindowExposed(&window));` no `signIn` do `test_acceptance_search_by_id.cpp` (depende da !39 ou de MR pequena).
5. S3: avaliar `switch` sem `default` + `-Werror=switch` em `ErrorMessages.cpp` (ler o arquivo antes).
6. Só depois de S1 resolvido, avaliar incluir testes `gui` no CI.

## Cuidados com Git e GitLab

Sem push em `develop`, sem force push, sem `git reset --hard`, sem `git clean`, sem apagar branches, sem merge/aprovação em nome do grupo. Não marcar critérios sem evidência. Não declarar testes aprovados sem execução. Comentar issues só com informação nova. Registrar sempre o que foi **executado** separado do que foi **lido**.

## Se o contexto estiver acabando

Atualizar o relatório (seções 5, 7, 12, 13) e este arquivo; registrar issue/fase, último comando e resultado, e qualquer operação em andamento que não deva ser repetida.
