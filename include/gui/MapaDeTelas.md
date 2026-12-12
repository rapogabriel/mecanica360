@page gui_contrato Contrato da GUI: mapa de telas por perfil e navegação

@brief Mapa operação → tela → perfil, fluxo de navegação, interface `OrderGateway`, `IServiceOrderView` e regra de exibição de erros.

> **Status:** mapa aprovado pelo grupo; melhorias de usabilidade implementadas (issue #73), com validação final em andamento.
> Este documento não contém código Qt. A identidade visual (tema escuro com o laranja da logo)
> está em `include/gui/Theme.h`; os nomes de telas, perfis e as regras de menu seguem
> `include/gui/NavigationMap.h` e `src/gui/NavigationMap.cpp`.
>
> **Decisão de implementação:** a busca direta por número da OS na T4 (`checkSOById`) foi
> decidida e implementada pela responsável pela GUI. A validação coletiva dessa decisão foi
> concluída pelo grupo.

@section gui_escopo 1. Escopo

A GUI conhece apenas a interface abstrata `OrderGateway` (`include/gui/OrderGateway.h`), cujas
assinaturas espelham as 7 operações da interface pública `IServiceOrderService`
(`include/IServiceOrderService.h`); a sobrecarga `checkSO(user, id)` dessa interface é
equivalente a `checkSOById` e não é repetida no `OrderGateway`. A adaptação para o serviço fica
fora do módulo `gui`: em produção, `OrderGatewayAdapter` (`src/presentation/QtViewFactory.cpp`)
delega cada operação a `IServiceOrderService`; nos testes de aceitação,
`ServiceOrderGatewayAdapter` (`tests/`) liga as telas ao serviço real.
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
| `checkSOById` | T4 (campo "Número da OS" e botão "Buscar OS", ver 5.2) e T5 Detalhe da OS (dados, orçamento, histórico). Também chamada ao abrir a OS selecionada em T4 ou T6 | Mecânico, Cliente, Gerente |
| `listRejectedDueLackOfStock` | T6 OS recusadas por falta de estoque | Gerente |

Observações:

- O Almoxarife não acessa T4/T5: o serviço devolve `AcessDenied` para ele em `checkSO`.
  A GUI não exibe a entrada de menu, mas **a decisão de acesso continua sendo do serviço**.
- A visibilidade das OS em T4/T5 (Gerente: todas; Cliente: próprias não recusadas;
  Mecânico: as que abriu) é aplicada pelo serviço. A GUI apenas exibe o resultado.
- A busca por número na T4 também respeita a visibilidade: `AcessDenied` e `ServiceOrderNotFound`
  são devolvidos pelo serviço e apenas apresentados.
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
  T4 -> T5 [label="ver detalhes / buscar por número"]; T6 -> T5 [label="ver detalhes"];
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

- A T5 recebe uma OS já localizada: selecionada em T4 ou T6, por "Ver detalhes" ou duplo clique
  na linha, ou encontrada pela busca por número da T4 (5.2). A janela principal registra a tela
  de origem e a abre em seguida.
- Ao abrir, a tela chama `checkSOById` com o usuário atual e o identificador da OS.
- A T5 não consta do menu lateral de nenhum perfil e é somente leitura.
- Sem usuário definido, a tela mostra o erro `AcessDenied`; se o serviço devolver erro, o
  conteúdo anterior é limpo e a mensagem correspondente é exibida (seção 7).
- "Voltar" devolve o usuário à tela de origem (T4 ou T6).

@subsection gui_t4_busca 5.2 Busca por número da OS na T4

A T4 tem o campo "Número da OS" e o botão "Buscar OS" (a tecla Enter no campo faz o mesmo).

1. A entrada é validada antes de chamar o serviço: campo vazio, espaços em branco, texto não
   numérico, zero, negativo ou fora do intervalo de `int` mostram `InvalidData`; o serviço não
   é chamado.
2. Com entrada válida, a tela chama `checkSOById` com o usuário atual.
3. Se a OS for localizada, a T4 emite o mesmo pedido de detalhe usado pelo botão "Ver detalhes"
   e a T5 mostra estado e histórico (o fluxo de detalhe não é duplicado).
4. Se o serviço devolver `AcessDenied` ou `ServiceOrderNotFound` (ou outro erro do contrato), a
   mensagem é exibida, a tela permanece na T4, nenhuma linha fica selecionada e a listagem
   original continua funcional.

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

`IServiceOrderService` (`include/IServiceOrderService.h`) já existe na `develop`, e
`OrderGatewayAdapter` (`src/presentation/QtViewFactory.cpp`) adapta uma à outra, com as mesmas
operações e tipos. O cabeçalho `OrderGateway.h` ainda prevê a substituição da porta pela
interface pública; manter a porta ou removê-la é decisão do grupo.

A GUI **não** implementa regra de negócio nem acessa persistência.

@subsection gui_view 6.1 Contrato `IServiceOrderView`

`IServiceOrderView` (`include/IServiceOrderView.h`) existe na `develop`, mas é a fronteira entre a
apresentação e o ponto de composição, não uma interface de exibição por tela. Seu único método,
`run(service, settings)`, executa a apresentação até o encerramento e devolve o código de saída.

- `qtViewFactory()` (`src/presentation/QtViewFactory.cpp`) entrega a implementação Qt, que
  exige uma `QApplication` na thread atual, cria a `MainWindow`, liga o `OrderGatewayAdapter` e
  entra no loop de eventos.
- `runApplication` (`include/Application.h`) compõe repositório, serviço e vista.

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

A GUI faz uma validação mínima antes de chamar o serviço, só de campos obrigatórios ou mal
formados: na abertura de OS (T1: código do cliente, placa, modelo e diagnóstico) e no número
digitado na busca da T4 (5.2). Nesses casos exibe `InvalidData` sem chamar o serviço. O serviço
continua sendo a autoridade: o `InvalidData` e os demais erros que ele devolver são sempre
exibidos.

@section gui_aprov 8. Aprovação

- [x] O mapa cobre todas as operações públicas do serviço e nenhuma tela sem respaldo.
- [x] Cada tela indica o perfil que a acessa.
- [x] O grupo aprovou o mapa.

## Área visível e foco

Cada perfil entra na primeira opção de seu menu. A abertura mantém Limpar e
Abrir ordem de serviço fora da região rolável. A tabela e os controles de peças
rolam com o formulário. Nas demais telas, a página pode rolar até as ações.
Busca, histórico e confirmação de recusa continuam dentro dos fluxos já descritos.
O botão Trocar usuário pertence à barra lateral.
