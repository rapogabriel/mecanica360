/**
@page gui_contrato Contrato da GUI: mapa de telas por perfil e navegação

@brief Mapa operação → tela → perfil, fluxo de navegação, contrato `IServiceOrderView` e regra de exibição de erros.

> **Status:** rascunho para aprovação do grupo (issue #64, S10-E1-03).
> Este documento não contém código Qt e não define identidade visual
> (cores, tipografia, layout), que é decidida à parte.

@section gui_escopo 1. Escopo

A GUI consome apenas a API pública de `ServiceOrderService`
(`include/ServiceOrderService.h`). Só existem telas com operação
correspondente. Ficam **fora** do escopo, por não haver operação no serviço:

- login/senha ou qualquer autenticação;
- edição de ordem de serviço;
- aprovação ou recusa do orçamento pelo cliente;
- perfil Administrador (citado no README, inexistente em `Role`).

@section gui_perfis 2. Perfis

| Perfil (`Role`) | Nome na interface |
|---|---|
| `Mechanic`  | Mecânico   |
| `Stockroom` | Almoxarife |
| `Customer`  | Cliente    |
| `Manager`   | Gerente    |

@section gui_mapa 3. Mapa operação → tela → perfil

| Operação do serviço | Tela | Perfil que acessa |
|---|---|---|
| (nenhuma; escolhe o `User` passado ao serviço) | T0 Identificação do usuário e perfil | Todos |
| `openSO` | T1 Abrir ordem de serviço | Mecânico |
| `searchNewSO` | T2 OS pendentes de orçamento | Almoxarife |
| `sendBudget` | T3 Enviar orçamento (a partir de T2) | Almoxarife |
| `rejectDueLackOfStock` | Ação "Recusar por falta de estoque" em T2, com confirmação | Almoxarife |
| `checkSO(user)` | T4 Minhas ordens de serviço (listagem) | Mecânico, Cliente, Gerente |
| `checkSO(user, id)` / `checkSOById` | T5 Detalhe da OS (dados, orçamento, histórico) e busca por id | Mecânico, Cliente, Gerente |
| `listRejectedDueLackOfStock` | T6 OS recusadas por falta de estoque | Gerente |

Observações:

- O Almoxarife não acessa T4/T5: o serviço devolve `AcessDenied` para ele em `checkSO`.
  A GUI não exibe a entrada de menu, mas **a decisão de acesso continua sendo do serviço**.
- A visibilidade das OS em T4/T5 (Gerente: todas; Cliente: próprias não recusadas;
  Mecânico: as que abriu) é aplicada pelo serviço. A GUI apenas exibe o resultado.
- T5 exibe o `StatusHistory` (estado anterior, novo, responsável, instante).

@section gui_menu 4. Telas visíveis por perfil

| Perfil | Telas |
|---|---|
| Mecânico   | T1, T4, T5 |
| Almoxarife | T2, T3 |
| Cliente    | T4, T5 |
| Gerente    | T4, T5, T6 |

@section gui_nav 5. Fluxo de navegação

@dot
digraph nav {
  rankdir=LR; node [shape=box, fontname=Helvetica]; edge [fontname=Helvetica];
  T0 [label="T0 Identificação"];
  T1 [label="T1 Abrir OS"];
  T2 [label="T2 OS pendentes"];
  T3 [label="T3 Enviar orçamento"];
  T4 [label="T4 Listagem de OS"];
  T5 [label="T5 Detalhe da OS"];
  T6 [label="T6 Recusadas (Gerente)"];
  T0 -> T1 [label="Mecânico"];
  T0 -> T2 [label="Almoxarife"];
  T0 -> T4 [label="Cliente / Gerente"];
  T1 -> T4; T2 -> T3 [label="selecionar"]; T3 -> T2 [label="enviado"];
  T4 -> T5 [label="abrir"]; T4 -> T6 [label="Gerente"]; T6 -> T5 [label="abrir"];
  T1 -> T0 [style=dashed, label="trocar usuário"];
}
@enddot

Regras:

1. Sem usuário escolhido em T0, não há navegação.
2. O `User` escolhido em T0 é o argumento de **todas** as chamadas ao serviço.
3. Trocar de usuário em qualquer tela volta a T0 e remonta a navegação do novo perfil.

@section gui_view 6. Contrato `IServiceOrderView`

Interface (abstrata) entre a lógica de apresentação e os widgets Qt, para permitir
testar o comportamento sem janela. Contrato proposto (assinaturas definitivas serão
fixadas na implementação da issue #65, sem incluir cabeçalhos concretos de negócio ou dados):

| Responsabilidade | Entrada | Saída/efeito |
|---|---|---|
| Exibir lista de OS | vetor de `ServiceOrder` | tabela preenchida |
| Exibir detalhe da OS | `ServiceOrder` | dados, orçamento (se houver) e histórico |
| Ler dados de abertura | — | `OpeningData` preenchido pelo usuário |
| Ler orçamento | — | `Budget` preenchido pelo usuário |
| Informar OS selecionada | — | id da OS |
| Confirmar ação destrutiva | texto | sim/não |
| Exibir erro | `OrderError` | mensagem (ver seção 7) |
| Exibir sucesso | texto | confirmação (ex.: id da OS criada) |

A GUI **não** implementa regra de negócio nem acessa persistência; ela só chama
`ServiceOrderService` e converte o resultado em exibição.

@section gui_erros 7. Regra de exibição de erros

Um único componente converte `OrderError` em mensagem em português e a exibe
(diálogo ou barra de status). Nenhuma tela monta mensagem por conta própria.
Proposta de textos (a validar pelo grupo):

| `OrderError` | Mensagem |
|---|---|
| `AcessDenied` | Você não tem permissão para executar esta operação. |
| `InvalidData` | Os dados informados são inválidos ou estão incompletos. |
| `ServiceOrderNotFound` | Nenhuma ordem de serviço encontrada com esse número. |
| `InvalidTransition` | Esta ordem não pode mudar para o estado solicitado. |

Validação de campos obrigatórios antes da chamada é permitida na GUI (campos vazios),
mas o serviço continua sendo a autoridade: `InvalidData` retornado por ele é sempre exibido.

@section gui_aprov 8. Aprovação

- [ ] O mapa cobre todas as operações públicas do serviço e nenhuma tela sem respaldo.
- [ ] Cada tela indica o perfil que a acessa.
- [ ] O grupo aprovou o mapa.
*/
