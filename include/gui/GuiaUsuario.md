@page gui_guia_usuario Guia de utilização da interface gráfica

@section guia_identificacao 1. Identificação

Informe o código, o nome e o perfil do usuário.
Clique em Entrar para acessar as operações disponíveis.

A identificação seleciona o usuário e seu perfil.
Não representa autenticação por senha.

@section guia_mecanico 2. Mecânico

- Acesse Abrir ordem de serviço.
- Informe os dados do cliente, veículo e diagnóstico.
- Adicione as peças necessárias e suas quantidades.
- Informe o valor estimado da mão de obra e o prazo.
- Clique em Abrir ordem de serviço.
- Consulte as ordens abertas pelo próprio mecânico em Ordens de serviço.

@section guia_almoxarife 3. Almoxarife

- Acesse OS pendentes de orçamento.
- Selecione uma ordem de serviço.
- Clique em Enviar orçamento.
- Informe os valores das peças, mão de obra e prazo.
- Confira o total calculado e confirme o envio.
- Caso não haja estoque, utilize Recusar por falta de estoque.
- Confirme a recusa ou utilize Cancelar para manter a ordem pendente.

@section guia_cliente 4. Cliente

- Acesse Ordens de serviço.
- Consulte suas próprias ordens não recusadas.
- Selecione uma ordem e clique em Ver detalhes.
- Confira os dados, orçamento, estado atual e histórico.

A consulta é somente leitura.

@section guia_gerente 5. Gerente

- Acesse Ordens de serviço para consultar todas as ordens.
- Utilize a busca por número ou selecione uma ordem na tabela.
- Clique em Ver detalhes para consultar informações e histórico.
- Acesse Recusadas por falta de estoque para consultar as recusas.

@section guia_prazos 6. Unidades de prazo

Os formulários de abertura de OS e envio de orçamento permitem
informar o prazo em diferentes unidades.

| Unidade | Conversão para dias |
|---|---|
| Horas | Divisão por 24, arredondada para cima |
| Dias | Sem conversão |
| Semanas | Multiplicação por 7 |
| Meses | Multiplicação por 30 |
| Anos | Multiplicação por 365 |

A interface apresenta o prazo convertido antes da confirmação.

O contrato da lógica de negócio e a persistência utilizam dias
inteiros. Meses e anos possuem duração convencional, sem cálculo
de calendário. Horas inferiores a um dia são arredondadas.

O limite original de 3650 dias é preservado. Ao trocar a unidade,
a quantidade pode ser limitada ao máximo permitido.

Ordens existentes apresentam o prazo armazenado em dias.

@section guia_visual 7. Identidade visual

A interface utiliza tema escuro, logotipo da Mecânica360,
botões de ação em laranja e destaque visual dos estados.

- Azul: aguardando aceite do cliente.
- Amarelo: aguardando orçamento.
- Vermelho: recusada por falta de estoque.

Os valores monetários utilizam o formato brasileiro, com vírgula
como separador decimal.

@section guia_teclado 8. Navegação por teclado

- Tab: avançar entre os controles.
- Shift+Tab: retornar ao controle anterior.
- Setas: ajustar campos numéricos e navegar em seletores.
- Enter no campo de busca: consultar a ordem informada.

O controle em foco recebe destaque visual.

@section guia_erros 9. Mensagens e troca de usuário

As mensagens de erro e sucesso são apresentadas na barra de status.

O botão Trocar usuário retorna à identificação e permite selecionar
outro perfil. A navegação é reconstruída conforme suas permissões.

As regras de acesso e validação permanecem sob responsabilidade
da lógica de negócio.

@section guia_janela 10. Trabalhar em uma janela pequena

Na abertura, use a barra à direita do formulário ou Tab para chegar às peças.
Limpar e Abrir ordem de serviço ficam no rodapé. Inclua pelo menos uma peça com
descrição e quantidade. Para excluir uma linha, selecione-a e use Remover peça.
Espaço aciona o botão em foco. Se faltar o código do cliente, a placa, o modelo
ou o diagnóstico, o foco volta ao primeiro desses campos incompletos.

Use as setas nas tabelas e a barra inferior para ver outras colunas.
No detalhe, role até o histórico e Voltar. Esc cancela a confirmação de recusa.
Limpar e Trocar usuário descartam os dados da abertura sem pedir confirmação.
