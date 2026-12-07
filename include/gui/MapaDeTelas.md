@page gui_contrato Contrato da GUI: mapa de telas por perfil e navegação

@brief Mapa operação → tela → perfil, fluxo de navegação, interface `OrderGateway` e regra de exibição de erros.

> **Status:** em revisão (issues #64 e #73), aguardando aprovação do grupo.
> Este documento não contém código Qt. A identidade visual (tema escuro com o laranja da logo)
> está em `include/gui/Theme.h`; os nomes de telas, perfis e as regras de menu seguem
> `include/gui/NavigationMap.h` e `src/gui/NavigationMap.cpp`.

@section gui_escopo 1. Escopo

A GUI conhece apenas a interface abstrata `OrderGateway` (`include/gui/OrderGateway.h`), cujas
assinaturas espelham as 7 operações de `ServiceOrderService` (`include/ServiceOrderService.h`);
a sobrecarga `checkSO(user, id)` é equivalente a `checkSOById` e não é repetida. A adaptação
para o serviço concreto fica fora do módulo `gui`: hoje o único adaptador
(`ServiceOrderGatewayAdapter`) existe apenas em `tests/`, e não há adaptador de produção até a
integração (issue #75).
Só existem telas com operação correspondente. Ficam **fora** do escopo, por não haver operação no serviço:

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

| Operação (`OrderGateway`) | Tela | Perfil que acessa |
|---|---|---|
| (nenhuma; escolhe o `User` passado ao serviço) | T0 Identificação do usuário e perfil | Todos |
| `openSO` | T1 Abrir ordem de serviço | Mecânico |
| `searchNewSO` | T2 OS pendentes de orçamento | Almoxarife |
| `sendBudget` | T3 Enviar orçamento (a partir de T2) | Almoxarife |
| `rejectDueLackOfStock` | Ação "Recusar por falta de estoque" em T2, com confirmação | Almoxarife |
| `checkSO` | T4 Ordens de serviço (listagem) | Mecânico, Cliente, Gerente |
| `checkSOById` | T5 Detalhe da OS (dados, orçamento, histórico). Chamada internamente ao abrir a OS selecionada em T4 ou T6; na versão atual a tela não tem campo de busca (ver 5.1) | Mecânico, Cliente, Gerente |
| `listRejectedDueLackOfStock` | T6 OS recusadas por falta de estoque | Gerente |

Observações:

- O Almoxarife não acessa T4/T5: o serviço devolve `AcessDenied` para ele em `checkSO`.
  A GUI não exibe a entrada de menu, mas **a decisão de acesso continua sendo do serviço**.
- A visibilidade das OS em T4/T5 (Gerente: todas; Cliente: próprias não recusadas;
  Mecânico: as que abriu) é aplicada pelo serviço. A GUI apenas exibe o resultado.
- T5 exibe o `StatusHistory` (estado anterior, novo, responsável, instante).

@section gui_menu 4. Telas por perfil: menu lateral e navegação

O menu lateral de cada perfil é definido por `menuFor` e as telas permitidas por `isAllowed`
(`include/gui/NavigationMap.h`). T3 e T5 são permitidas, mas **não aparecem no menu**: só são
alcançadas a partir de outra tela.

| Perfil | No menu lateral | Permitidas, alcançadas por navegação |
|---|---|---|
| Mecânico   | T1, T4 | T5 (a partir de T4) |
| Almoxarife | T2     | T3 (a partir de T2) |
| Cliente    | T4     | T5 (a partir de T4) |
| Gerente    | T4, T6 | T5 (a partir de T4 ou T6) |

Ao escolher o usuário em T0, a primeira tela do menu do perfil é aberta.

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
  T2 -> T3 [label="selecionar"]; T3 -> T2 [label="enviado / cancelar"];
  T4 -> T5 [label="ver detalhes"]; T6 -> T5 [label="ver detalhes"];
  T5 -> T4 [label="voltar (origem T4)", style=dashed];
  T5 -> T6 [label="voltar (origem T6)", style=dashed];
}
@enddot

Regras:

1. Sem usuário escolhido em T0, não há navegação.
2. O `User` escolhido em T0 é o argumento de **todas** as chamadas ao serviço.
3. Trocar de usuário em qualquer tela (botão "Trocar usuário" do menu lateral) volta a T0 e
   remonta a navegação do novo perfil.
4. As telas do menu lateral (seção 4) são abertas pelo próprio menu, em qualquer ordem.
   T1 não leva automaticamente a outra tela: após abrir a OS, a tela de abertura permanece e
   uma mensagem de sucesso aparece na barra de status.

@subsection gui_t5 5.1 Comportamento da T5 (Detalhe da OS)

- A T5 recebe uma OS **já selecionada** em T4 ou T6, por "Ver detalhes" ou duplo clique na linha.
  A janela principal registra a tela de origem e a abre em seguida.
- Ao abrir, a tela chama `checkSOById` com o usuário atual e o identificador da OS selecionada.
  Essa chamada é interna: na versão atual **não existe campo para digitar ou pesquisar um número
  de OS** na T5 nem na T4. O serviço permite a consulta por identificador (`checkSOById`); incluir
  ou não essa busca na interface é uma decisão ainda em aberto (issue #71).
- A T5 não consta do menu lateral de nenhum perfil e é somente leitura.
- Sem usuário definido, a tela mostra o erro `AcessDenied`; se o serviço devolver erro, o
  conteúdo anterior é limpo e a mensagem correspondente é exibida (seção 7).
- "Voltar" devolve o usuário à tela de origem (T4 ou T6).

@section gui_gateway 6. Interface `OrderGateway`

Interface abstrata entre as telas e o serviço, definida em `include/gui/OrderGateway.h`. Cada
operação devolve `std::expected` com `OrderError` em caso de falha; quem decide permissões e
validade dos dados é o serviço, e a GUI só apresenta o resultado.

| Operação | Efeito | Perfil |
|---|---|---|
| `openSO(user, data)` | abre uma OS e devolve o identificador | Mecânico |
| `searchNewSO(user)` | lista as OS pendentes de orçamento | Almoxarife |
| `sendBudget(user, soId, budget)` | envia o orçamento de uma OS | Almoxarife |
| `rejectDueLackOfStock(user, soId)` | recusa uma OS por falta de estoque | Almoxarife |
| `checkSO(user)` | lista as OS visíveis ao perfil | Mecânico, Cliente, Gerente |
| `checkSOById(user, soId)` | consulta uma OS, respeitando a visibilidade do perfil | Mecânico, Cliente, Gerente |
| `listRejectedDueLackOfStock(user)` | lista as OS recusadas por falta de estoque | Gerente |

A porta é provisória: quando a interface pública `IServiceOrderService` (issue #43) existir na
`develop`, ela a substitui, com as mesmas operações e tipos (ver issue #75).

A GUI **não** implementa regra de negócio nem acessa persistência.

@section gui_erros 7. Regra de exibição de erros

Um único componente, `ErrorPresenter` (`include/gui/ErrorPresenter.h`), exibe o erro na barra de
status da janela, sem diálogo modal. O texto de cada `OrderError` vem de `errorMessage`
(`src/gui/ErrorMessages.cpp`). Nenhuma tela monta mensagem por conta própria. Mensagens de
sucesso usam `ErrorPresenter::showInfo`. Textos em vigor (a validar pelo grupo):

| `OrderError` | Mensagem |
|---|---|
| `AcessDenied` | Você não tem permissão para executar esta operação. |
| `InvalidData` | Os dados informados são inválidos ou estão incompletos. |
| `ServiceOrderNotFound` | Nenhuma ordem de serviço encontrada com esse número. |
| `InvalidTransition` | Esta ordem não pode mudar para o estado solicitado. |

A validação de campos obrigatórios antes da chamada é permitida na GUI (campos vazios), mas
ainda não está implementada: hoje os campos vazios seguem para o serviço, que continua sendo a
autoridade. O `InvalidData` retornado por ele é sempre exibido.

@section gui_aprov 8. Aprovação

- [ ] O mapa cobre todas as operações públicas do serviço e nenhuma tela sem respaldo.
- [ ] Cada tela indica o perfil que a acessa.
- [ ] O grupo aprovou o mapa.
