# Usabilidade e acessibilidade do Mecânica360

Revisão de 12/12/2026 sobre a entrega local. A consulta ao GitLab confirmou
`6d637670358150b94095bde3b3719b84fefee1a3` em develop. A entrega contém
mudanças locais em relação a essa referência. Foram preservadas na revisão.

## Resultado e reprodução

Sete telas no mapa Qt, quatro perfis e nove problemas corrigidos. O histórico
integra o detalhe, a busca integra a lista e a tela inicial é a primeira opção
autorizada. A recusa usa um diálogo. Trocar usuário encerra a sessão e volta à
identificação. O fechamento da janela encerra a interface. Não existe uma tela
independente para cada um desses passos.

No Qt 6.12 offscreen, a janela original com o perfil Mecânico solicitada em
1024 × 600 passou a 1024 × 856. A soma dos mínimos do layout e a pilha de
páginas impunham dimensões maiores que a área disponível. A imagem
[anterior](../docs/evidencias/usabilidade/antes.png) é uma captura dos primeiros
1024 × 600 pixels da janela efetiva. Compare com a [abertura corrigida](../docs/evidencias/usabilidade/abertura.png)
e o [fim do formulário](../docs/evidencias/usabilidade/pecas.png) na mesma área.
A rolagem pertence ao conteúdo e os dois botões principais permanecem fora dele.

## Registro de problemas

Gravidade de 0 a 4. Zero indica ausência de problema, 1 cosmético, 2 menor,
3 importante e 4 impeditivo. H corresponde às heurísticas abaixo. Os arquivos
de produção da tabela ficam em `src/gui/`. A, I e P são os cenários de aceitação
de abertura reduzida, identificação baixa e cancelamento de recusa. M é a matriz
offscreen. Os nomes das imagens são relativos à [pasta de evidências](../docs/evidencias/usabilidade/).

| Tela | Problema e impacto | Gravidade | Heurística | Correção | Arquivos | Teste | Evidência e resultado |
|---|---|---:|---|---|---|---|---|
| Abertura | Rodapé fora da área útil impede confirmar ou limpar | 4 | H3, H7 | Formulário rolável, rodapé fixo e foco acompanhado | OpenOrderScreen.cpp, ScrollablePage.h | A, M | pecas.png, aprovado |
| Identificação | Cartão rígido e altura mínima dificultam entrar | 3 | H7, H8 | Largura máxima, rolagem, rótulos associados | IdentificationScreen.cpp, MainWindow.cpp | I, M | login.png, aprovado |
| Janela e menu | A pilha conserva restrições de outras páginas e o menu ocupa 280 px mesmo com pouco espaço | 3 | H4, H8 | Tamanho inicial limitado à área útil, menu proporcional e páginas roláveis | MainWindow.cpp, ScrollablePage.h | A, I, M | abertura.png, aprovado |
| Abertura | Erro genérico deixa o usuário procurando o campo incompleto | 2 | H5, H9 | Foco no primeiro campo obrigatório ausente na validação existente | OpenOrderScreen.cpp | A | erro.png, aprovado |
| Peças | Remover sem linha atual não dá retorno | 2 | H1, H9 | Orientação textual e nome acessível para quantidade | OpenOrderScreen.cpp | A | pecas.png e asserção da mensagem, aprovado |
| Pendentes | Três ações na mesma linha exigem largura excessiva | 3 | H3, H8 | Atualizar acima da lista, ações da seleção embaixo | PendingOrdersScreen.cpp, Theme.cpp | P, M | pendentes.png e confirmacao.png, aprovado |
| Orçamento e prazo | Resumo, controles e total competem por espaço e dificultam chegar ao envio | 3 | H6, H7 | Quebra de linhas, rolagem e nomes da quantidade e unidade do prazo | SendBudgetScreen.cpp, DeadlineInput.h, MainWindow.cpp | M e envio existente | enviar.png, aprovado |
| Listas, recusadas e detalhe | Colunas de estado e diagnóstico comprimidas prejudicam consulta | 2 | H1, H6 | Estados ajustados ao conteúdo, diagnóstico redimensionável, rolagem por pixel e foco na tabela | OrderListScreen.cpp, PendingOrdersScreen.cpp, RejectedOrdersScreen.cpp, OrderDetailScreen.cpp | P, M e consultas existentes | lista.png, recusadas.png, historico.png, aprovado |
| Detalhe | Histórico vazio sem explicação parece falha de carga | 2 | H1, H10 | Texto explícito quando não há transições | OrderDetailScreen.cpp | Cenário de OS sem orçamento ampliado | sem-historico.png, aprovado |

A sobreposição entre diagnóstico e mão de obra observada em uma versão
intermediária foi corrigida e coberta em A. Não foi contada como defeito da equipe.

## Dez heurísticas de Nielsen

1. **Visibilidade do estado.** Foram conferidos retorno de abertura, envio, recusa, resultados de busca, estados por extenso, atualização e listas vazias. O histórico vazio ganhou mensagem.
2. **Vocabulário da oficina.** Foram mantidos valores em reais, unidades de prazo com prévia em dias e mensagens de domínio em português. Não foram introduzidos textos de exceção.
3. **Controle e liberdade.** Voltar, troca de perfil, limpeza e cancelamento foram exercitados. Esc e Cancelar preservam a pendência. Limpar e trocar usuário continuam descartando a abertura sem confirmação. O guia avisa esse comportamento.
4. **Consistência.** Tema escuro, laranja, ações principais, botões de perigo, nomes de objetos e padrão de formulário foram preservados.
5. **Prevenção de erros.** Código, placa, modelo e diagnóstico orientam o foco. O serviço continua validando peças, valores, prazos, permissões e transições. A abertura válida limpa o formulário e o envio bem-sucedido descarta a referência ao orçamento.
6. **Reconhecimento.** Rótulos associados na identificação e busca, títulos de tabela e nomes acessíveis de prazo e quantidade. Perfil visível no menu.
7. **Eficiência.** Tab e Shift+Tab, Espaço, busca com Enter, setas nas tabelas e rolagem até o foco. O usuário não precisa aumentar a janela para enviar.
8. **Minimalismo.** Margens menores nas listas e formulários, barra lateral flexível, botões de peças mais curtos e rolagem local nas tabelas.
9. **Recuperação.** A tentativa inválida preserva a entrada e não cria registro. A remoção sem seleção indica a próxima ação. A mensagem geral do serviço permanece genérica quando ele não identifica um campo específico.
10. **Ajuda.** Guia, mapa e roteiro de verificação explicam rolagem, cancelamento e perda de dados ao limpar.

## Acessibilidade e limites

Contraste calculado por luminância relativa sRGB, como referência para WCAG
1.4.3 e 1.4.11. Texto principal sobre fundo 15,38:1, secundário sobre painel
5,87:1, texto escuro sobre laranja 5,53:1 e erro sobre painel 5,57:1. O puxador
da barra sobre o fundo passou de 1,70:1 a 6,74:1. O menu ganhou indicação de
foco que não é anulada pela regra geral. Os rótulos mantêm o texto dos estados
mesmo sem cor. Foram mantidos corpo de 14 px e títulos de 26 px em unidades
lógicas Qt. Os controles desabilitados continuam usando o estilo do tema.

Sem falhas reproduzidas de permissão, gravação indevida após cancelamento ou
perda dos dados da abertura por redimensionamento. Nenhum dos nove itens ficou
aberto nos cenários medidos. Permanecem pendentes avaliação com usuários,
leitor de tela, touchpad, gerenciador de janelas real, escala nativa por monitor,
fontes personalizadas e contraste de todas as combinações e estados. Não há
declaração de conformidade integral com WCAG. Ações imediatas de limpeza e
troca ainda representam risco de descarte acidental.

## Execução e evidências

O executável oficial app_gui foi iniciado offscreen e exercitado também por
seus testes de inicialização. Os fluxos e imagens usam os mesmos widgets Qt
de produção em MainWindow com serviço real, dados fictícios e SQLite temporário.
As capturas são de widgets, sem moldura do sistema. Não houve teste humano.
A matriz foi executada por um cenário temporário separado da contagem CTest.
Para repetir, configure o plugin offscreen com uma tela virtual de cada tamanho,
DPI base e lógico 96, DPR 1 e QT_SCALE_FACTOR de 1, 1.25 ou 1.5 em processos
separados. Consulte [as dimensões lógicas e asserções](../docs/evidencias/usabilidade/matriz.csv).

| Tela virtual | 100% | 125% | 150% |
|---|---|---|---|
| 1024 × 600 | Passou | Passou | Passou |
| 1280 × 720 | Passou | Passou | Passou |
| 1366 × 768 | Passou | Passou | Passou |
| 1600 × 900 | Passou | Passou | Passou |
| 1920 × 1080 | Passou | Passou | Passou |

Em cada combinação foram verificados tamanho lógico, maximizar e restaurar
no plugin, ausência de rolagem horizontal na página, alcance de ações e troca
de perfis. O plugin exigiu reativar a janela após fechar o diálogo. Foram usadas
67 ordens, das quais 66 visíveis ao cliente, 13 peças no formulário e diagnóstico
com frase repetida 25 vezes. As tabelas podem rolar horizontalmente.
A imagem pecas-150.png usa a escala de 150%. As demais usam 100%.
A comparação visual foi amostral. Os três cenários permanentes usam também
680 × 380 e 400 × 360 e verificam recorte efetivo, geometria, foco e dados.
Consulte [Testes](Testes.md) e [Integração](IntegracaoEntrega.md).
