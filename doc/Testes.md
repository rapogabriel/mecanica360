# Validação dos testes {#m360_testes}

A Sprint 6 pede cenários funcionais pelas interfaces e aceitação pela GUI
com persistência em disco. O critério de classificação é o resultado
observado. Um clique simulado por QTest pode fazer parte de três suítes.
Um widget com entrada controlada é unitário, a navegação entre páginas
com gateway dublê é integração e a jornada de um perfil com efeito
observável sobre uma ordem real é aceitação.

## Compilação e execução independentes

Na raiz, com as [dependências instaladas](Dependencias.md), configure uma vez
com `cmake -S docker -B build -G Ninja -DBUILD_TESTING=ON`. Para cada linha,
use `cmake --build build --target ALVO` e
`ctest --test-dir build -L '^ROTULO$' --output-on-failure --no-tests=error`,
substituindo ALVO e ROTULO pelos valores indicados.

| Pasta | Alvo | Rótulo CTest | Compilar e executar | Casos Linux |
| --- | --- | --- | --- | ---: |
| `test/unit` | `unit_tests` | `unit` | `just teste unit` | 131 |
| `test/funcional` | `funcional_tests` | `funcional` | `just teste funcional` | 35 |
| `test/integration` | `integration_tests` | `integration` | `just teste integration` | 55 |
| `test/acceptance` | `acceptance_tests` | `acceptance` | `just teste acceptance` | 30 |

Para rodar apenas aceitação a partir de uma árvore limpa, use

```sh
cmake -S docker -B build -G Ninja -DBUILD_TESTING=ON
cmake --build build --target acceptance_tests
ctest --test-dir build -L '^acceptance$' --output-on-failure --no-tests=error --output-junit reports/acceptance.xml
```

O alvo também constrói `acceptance_api_tests`. O filtro reúne os dois
executáveis e o roteiro entre processos. A seleção pelo executável sozinho
deixaria de fora parte da cobertura. Catch2 3 fornece o ponto de entrada e
organiza os cenários. O CTest configura Qt em `offscreen`. A aplicação de
teste é criada sob demanda e o listener a libera depois de cada caso.
QTest simula entrada, seleção e cliques. As asserções comparam os resultados
do serviço, a apresentação e os dados consultados.

## O que cada suíte comprova

| Grupo | Given — preparação | When — ação | Then — evidência |
| --- | --- | --- | --- |
| Unidade | Ordem com peças ou árvore de serviços com custos e dias | Copiar, mover, incluir e somar | Cópias independentes, soma correta, rejeição de ciclos e estouro |
| Unidade | Widget isolado, perfil ou código de erro | Fornecer campo inválido ou consultar a tradução | Feedback em português, destino permitido e chamadas esperadas ao dublê |
| Funcional | Mecânico 7, cliente 10, Gol ABC1D23, quatro pastilhas, R$ 300 e três dias | Abrir pelos contratos de CU-01 | ID próprio, estado pendente, sem orçamento e sem histórico |
| Funcional | Ordem pendente e diferentes perfis | Orçar, recusar ou consultar em CU-02 a CU-04 | Autorização, precedência dos erros, total, transição e visibilidade por perfil |
| Integração | SQLite temporário com dependentes e gatilho de falha | Atualizar e reler a ordem | Rollback preserva ordem e dependentes. Em disputa de estado só uma transição vence |
| Integração | Fábricas e clientes externos, memória ou SQLite | Compor bibliotecas, trocar backend e iniciar o cliente | Serviço usa a instância injetada, marca e armazenamento escolhidos, símbolos públicos corretos |
| Aceitação | Mecânico identificado e formulário preenchido | Abrir e reiniciar com o mesmo arquivo | Gerente encontra ABC1D23. A ordem pendente identifica o mecânico 7 e o cliente 42 |
| Aceitação | Ordem pendente na fila | Almoxarife 5 tenta prazo zero, depois peças de R$ 30 e três dias | Mensagem de dados inválidos, sem orçamento ou evento indevido. Após correção, fila vazia, autor e prazo gravados, cliente 42 vê a ordem e cliente 99 não |
| Aceitação | Ordem aguardando orçamento | Cancelar e depois confirmar recusa | Cancelamento preserva fila e histórico vazio. Confirmação grava recusa sem orçamento e um único evento |
| Aceitação | Clientes e mecânicos com ordens distintas | Buscar por número, abrir detalhes e consultar recusas | Restrição por vínculo, erro em português, histórico correto e acesso do gerente às recusas |

Os CT-01 a CT-04 continuam em BDD com `GIVEN`, `WHEN` e `THEN`. As tags
Catch2 como `[cu02]`, `[sqlite]`, `[composite]` e `[handle-body]` permitem
filtrar dentro de um executável. A [matriz](Requisitos.md) associa os
critérios aos arquivos.

## Revisão de classificação

A base de comparação aqui é a cópia de entrega anterior. As pastas
`unit`, `funcional` e `integration` foram preservadas sob `test/`.
O antigo rótulo transversal `gui` foi distribuído por objetivo.

| Origem | Destino sob test/ | Justificativa |
| --- | --- | --- |
| Integração de widgets | `acceptance/gui_widgets/test_acceptance_identification.cpp` | Identificação válida, autoria e troca de perfil |
| Integração de widgets | `acceptance/gui_widgets/test_acceptance_mechanic_stockroom.cpp` | Abertura, pendências, envio e recusa |
| Integração de widgets | `acceptance/gui_widgets/test_acceptance_query_manager.cpp` | Visibilidade, histórico, mensagens e recusas |
| Integração de widgets | `acceptance/gui_widgets/test_acceptance_search_by_id.cpp` | Busca válida, inexistente, inválida e proibida |
| GUI por IoC, arquivo de persistência | `acceptance/test_gui_persistence.cpp` e `acceptance/test_gui_restart.cmake` | Reabertura, orçamento, recusa e leitura em outro processo |
| Mesmo arquivo de persistência | `integration/gui_ioc/test_gui_backends.cpp` | Intercâmbio de repositórios pela fábrica, sem jornada completa |
| Integração de serviço e repositório | `funcional/test_order_journeys.cpp` | Dois fluxos de orçamento e recusa pelos contratos. Cinco verificações da colaboração permanecem em `integration/test_service_repository.cpp` |
| Integração de permissões | `funcional/test_permissions.cpp` e `unit/test_policy.cpp` | Oito regras por perfil e um caso isolado das políticas estáticas |
| Unidade de SQLite | `integration/test_SqliteRepository.cpp` | Cinco casos usam conexão e arquivo reais. A bateria complementar de transações continua em `integration/test_sqlite_repository.cpp` |
| Suporte unitário de diretórios | `TemporaryTestDirectory.h` | Agora usado por serialização e SQLite |

Os quatro arquivos de widgets usam um banco temporário por contexto. A
sessão pública fica em `GuiSession.h`, a busca por controles em
`GuiLookup.h` e as interações compartilhadas em `GuiInteraction.h`.
As duas etapas ocultas `[restart-write]` e `[restart-read]` compõem um único
teste. Execute `ctest --test-dir build -V -R 'SQLite após reinício'` para
inspecionar a saída de cada processo. As capturas históricas estão em
`docs/evidencias/74/`.

## Seleções de entrega e relatórios

- `just teste all`, `just teste develop` e merge requests executam os 251 casos.
- `just teste staging` executa 121 casos, incluindo funcionais, integração, aceitação e a política obrigatória.
- `just teste main` executa 96 casos, incluindo integração, aceitação, a política e as dez verificações funcionais antes exigidas como integração.
- `just test-docker` executa a suíte completa no volume de build do contêiner.
- `just test-sanitizers` e `just test-docker-sanitizers` instrumentam todas as suítes. O [guia de integração](Integracao.md) inclui a compilação independente da lógica.

A seleção por branch preserva a matriz anterior usando `policy_tests` e
`workflow_tests` como dependências específicas. O agrupamento por categoria
usa o rótulo, mesmo quando o título histórico começa com “Integracao”.
O CTest escreve o JUnit consolidado em `build/reports/<seleção>.xml` com
os roteiros CMake. Catch2 escreve arquivos por caso nas subpastas de cada
categoria. Não some os dois níveis. Para listar apenas o inventário use
`ctest --test-dir build --show-only=json-v1` após a compilação completa.

O arquivo `docs/evidencias/entrega/inventario-ctest.csv` registra números,
rótulos e identificadores completos antes e depois. A comparação removeu
somente o prefixo entre colchetes do executável e o espaço de separação.
Na revisão anterior, os 248 títulos são únicos nas duas versões. Mudaram 42 prefixos. Nenhum
cenário foi removido, duplicado, dividido ou acrescentado. A separação de
arquivos preserva os títulos e reforça as asserções de CU-02.

## Aceitação em janela reduzida

Execute `just teste acceptance` ou, após compilar, `QT_QPA_PLATFORM=offscreen bin/acceptance_tests '[compact]'`.
Os três cenários BDD em `test/acceptance/gui_widgets/test_acceptance_mechanic_stockroom.cpp`
exercitam identificação, abertura e cancelamento de recusa. QTest percorre os
controles e verifica foco, recorte pelos ancestrais, dimensões e persistência
em SQLite temporário. São jornadas de usuário. As suítes unitária, funcional
e de integração mantêm sua classificação. Veja também a matriz de resoluções
no relatório de usabilidade.
