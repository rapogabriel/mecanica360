# Auditoria final de integração

A tentativa mais recente de atualizar as referências falhou na resolução de
`gitlab.com`. A revisão abaixo identifica a referência local. O [inventário
da entrega](IntegracaoEntrega.md) separa os resultados desta execução dos
registros históricos.

## Revisões e contribuições

Na auditoria anterior, o `git fetch origin --prune` confirmou `origin/develop` em
`6d637670358150b94095bde3b3719b84fefee1a3`. Essa também é a base da
entrega. Naquela consulta não havia commits posteriores a essa revisão na develop nem merge
requests abertos na consulta ao GitLab de 11 de dezembro de 2026. A branch
do Checkpoint 2 (`7feae63`) e a branch de forma canônica (`08fc0d8`) já
estão contidas na base. As divergências das branches de backup e
continuidade representam baselines e documentação anteriores. A revisão
`e432586` da branch histórica do repositório e as linhas de promoção
`main` e `staging` não são atualizações da develop.

Os MRs recentes preservados são !53, !51, !50, !49, !48 e !47, de André
Luiz, com infraestrutura, catálogo de testes e contratos funcionais.
O !52, de Gabriel/Raposo, acrescentou a documentação dos testes de
widgets; os !45, !44 e !43, de Ana Gabriela, entregaram aceitação, roteiro
manual e cliente Qt. A política completa de André Luiz no !42 e a
persistência SQLite de Rayssa no !38 continuaram em uso.

## Fontes recuperadas

Foram comparados `feat/pendencias-mecanica360` em `c44d5db`, as branches
de segurança em `35ae4d6` e `fe38dc6`, os três stashes
(`8a99267`, `ba96ae6`, `440e65f`), o backup local e os arquivos fonte
de `mecanica360.zip` e `files(1).zip`. O worktree temporário continua
ausente. Seu índice Git existe e não difere da árvore de `c44d5db`
quando comparado com `git diff --cached`. O ZIP contém cópias
idênticas do índice e do HEAD, mas não contém os arquivos de trabalho
daquele diretório em uma árvore separada. A inspeção dos objetos Git
inalcançáveis e dos reflogs não localizou outra implementação de
`fromSnapshot`, Handle-Body ou Composite, além das fontes já consolidadas
na entrega. Alterações que nunca entraram no índice nem foram arquivadas
continuam indisponíveis.

Os stashes e o backup contêm versões anteriores de regras de abertura,
orçamento, recusa, consulta, domínio e repositório em memória, além de
receitas e documentação. Os casos atuais têm a cobertura desses fluxos.
A comparação dos nomes de testes mostrou a reorganização de
`test_FakeRepository.cpp`, `test_ServiceOrder.cpp` e das classes de
valor na develop. Os dois cenários de políticas por operação, por outro
lado, estavam efetivamente ausentes e foram recuperados.

## Divergências corrigidas

| Conflito | Evidência | Correção |
| --- | --- | --- |
| Contrato de compilação incompleto | O exemplo e os dois cenários de `56d589a` e `bfbed51` não compilavam com a versão anterior da entrega. | A sobrecarga por regra e os cenários originais de Rayssa Rodrigues voltaram. A política completa de André Luiz e a injeção em execução continuam disponíveis. O cliente de auditoria do Gerente voltou ao exemplo Qt. |
| Nomes de executáveis divergentes | A develop e o roteiro !43 executam `app_gui`. A entrega anterior oferecia ali apenas um alvo auxiliar e tinha trocado o comportamento de `app`. | `app_gui` volta a ser o cliente Qt em `src/main.cpp`. `app` e `app_conventional` executam o console. CTest verifica os dois contratos de console e o cliente Qt. |
| Cobertura local omitida ao mover a suíte | `fc7f056` verificava somente leitura na listagem e no histórico. As telas aplicavam a configuração, mas as duas asserções estavam ausentes. | As asserções foram reaplicadas à suíte Qt reorganizada, preservando o código de tela. |
| Acoplamento entre Data Mapper e agregado | A reidratação usava `restore` privado e amizade, com um símbolo de implementação entre as duas bibliotecas. A API de snapshot não existia nas fontes recuperadas. | `ServiceOrder::fromSnapshot` permite reidratação pelo contrato público. O SQLite preserva ID, orçamento, estado, ordem dos eventos e timestamp. O teste de símbolos verifica a nova função e exige que o antigo `restore` esteja ausente. |

Não foi necessário resolver sobreposição textual com commits posteriores à
base. As sobreposições entre a branch antiga e a árvore final foram
resolvidas por adaptação seletiva dos testes, documentação e exemplos.
`ServiceOrder` continua com o mesmo layout Handle-Body da primeira
entrega. Os métodos usados por consumidores e plugins permanecem
disponíveis, e o mapper usa a API de reidratação em vez de compartilhar
representação privada. A migração a partir da develop ainda exige
recompilar bibliotecas e extensões. Nenhuma alteração foi feita no esquema
SQLite. Composite, concorrência, Repository, Singleton, IoC e GUI oficial
continuam cobertos pelas suítes existentes.

O [relatório das 12 tarefas](RelatorioEntrega.md) registra o estado
atualizado. A [matriz](Requisitos.md) explica os limites acadêmicos e o
[inventário](IntegracaoEntrega.md) lista as ações por arquivo. As
execuções, os símbolos e o JUnit ficam em `docs/evidencias/entrega/`.
