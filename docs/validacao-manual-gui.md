# Roteiro de validação manual da GUI (issue #74)

Este roteiro cobre o checkpoint S10-CP4. Os testes automatizados (Catch2 + Qt offscreen) já
cobrem a lógica das telas; o que só uma pessoa vendo a janela confirma é aparência,
legibilidade, navegação por teclado e o fluxo completo com um banco real.

**Estado deste documento:** validação manual parcialmente executada. A revisão visual das sete telas foi concluída. As verificações funcionais restantes ainda estão pendentes.
Consulte as evidências e os resultados registrados em [Evidências da GUI](evidencias/74/README.md).

## 1. Preparação

- Executar em máquina com ambiente gráfico (não offscreen), com Qt6, CMake, Ninja e `just`.
- Branch: precisa conter o alvo `app_gui` (MR !43) e a correção da busca ao trocar de usuário
  (MR !40). Enquanto elas não estiverem na `develop`, usar uma branch que reúna as duas.
  Anotar o commit usado: `________________`.
- Construir e abrir, com um banco novo:

```
just build-gui
rm -f validacao.db
just run-gui --sqlite validacao.db --company "Oficina Validação"
```

- Os perfis usam estes usuários (o código é o que se digita na tela de identificação):

| Perfil | Código | Nome |
|---|---|---|
| Mecânico | 7 | Carlos |
| Mecânico (outro) | 8 | Outro |
| Almoxarife | 3 | Ana |
| Cliente | 10 | Cliente Dez |
| Cliente (outro) | 11 | Cliente Onze |
| Gerente | 1 | Gerente |

- Capturas: salvar em `docs/evidencias/74/` com o nome indicado (`S01`, `S02`, ...), em PNG,
  com a janela inteira e o título visível.
- Os testes devem ser feitos na ordem: os fluxos posteriores usam as OS criadas nos anteriores.

## 2. Roteiro por perfil

Resultado: marcar **OK** ou **FALHA** (e anotar o que aconteceu). "Captura" é a imagem a anexar.

### 2.1 Identificação (todos os perfis)

| ID | Perfil | Ação | Resultado esperado | Captura | Resultado |
|---|---|---|---|---|---|
| T0-1 | nenhum | Abrir o aplicativo. | O título da janela é "Oficina Validação". Não há menu de navegação. | S01 | |
| T0-2 | nenhum | Informar código 7 e nome em branco; confirmar. | A navegação continua indisponível. | S02 | |
| T0-3 | Mecânico | Informar 7, "Carlos", perfil Mecânico; confirmar. | Menu com "Abrir ordem de serviço" e "Ordens de serviço"; a primeira tela abre. | S03 | |

### 2.2 Mecânico (código 7)

| ID | Ação | Resultado esperado | Captura | Resultado |
|---|---|---|---|---|
| M-1 | Em "Abrir ordem de serviço", preencher código do cliente 10, placa AAA1A11, modelo Fiat Uno, ano 2015, diagnóstico "Freio com ruído", mão de obra estimada 100 e prazo estimado 3. Clicar em "Adicionar peça", editar o nome da peça na tabela (Pastilha de freio) e ajustar a quantidade para 2. Clicar em "Abrir ordem de serviço". | Barra de status: "Ordem de serviço #N aberta com sucesso." O formulário é limpo. Anotar o N: ____. | S04 | |
| M-2 | Repetir com código do cliente 11, placa BBB2B22 (mesmos demais dados, inclusive a peça). | Mensagem de sucesso com novo número. Anotar: ____. | | |
| M-3 | Com o formulário preenchido e a peça informada, apagar a placa e clicar em "Abrir ordem de serviço". | Mensagem: "Os dados informados são inválidos ou estão incompletos." Nenhuma OS criada. | S05 | |
| M-4 | Preencher todos os campos, sem nenhuma peça na tabela, e clicar em "Abrir ordem de serviço". | A mesma mensagem de dados inválidos; formulário mantido. | | |
| M-5 | Abrir "Ordens de serviço". | Lista só as OS abertas pelo código 7 (M-1 e M-2), com estado "Aguardando orçamento". | S06 | |
| M-6 | Selecionar a OS de M-1 e clicar em "Ver detalhes". | Detalhe com veículo, diagnóstico, peças, "Orçamento: ainda não enviado" e histórico vazio. | S07 | |
| M-7 | Voltar; no campo "Número da OS", digitar o número de M-1 e clicar em "Buscar OS". | Abre o detalhe da OS. | | |
| M-8 | Buscar 999. | Mensagem: "Nenhuma ordem de serviço encontrada com esse número." Permanece na lista. | S08 | |
| M-9 | Buscar "abc", depois campo vazio, depois 0. | Mensagem de dados inválidos nos três casos. | | |
| M-10 | Digitar um número no campo de busca e clicar em "Trocar usuário"; escolher o Mecânico 8 e abrir "Ordens de serviço". | O campo de busca está vazio. A lista do usuário 8 não mostra as OS do 7. | S09 | |
| M-11 | Em "Abrir ordem de serviço", preencher alguns campos e adicionar duas peças; selecionar uma peça e clicar em "Remover peça"; depois clicar em "Limpar". | A peça selecionada some e a outra permanece; "Limpar" zera todos os campos e a tabela de peças. | | |

### 2.3 Almoxarife (código 3)

| ID | Ação | Resultado esperado | Captura | Resultado |
|---|---|---|---|---|
| A-1 | Identificar-se como Almoxarife (3, Ana). | Menu só com "OS pendentes de orçamento"; as OS de M-1 e M-2 aparecem. | S10 | |
| A-2 | Selecionar a OS de M-1 e clicar em "Enviar orçamento". | Tela de orçamento com mão de obra e prazo preenchidos e total calculado. | S11 | |
| A-3 | Informar "Valor das peças" 250,50 e "Prazo" 0; clicar em "Enviar orçamento". | Mensagem de dados inválidos; permanece na tela; a OS continua pendente. | S12 | |
| A-4 | Informar "Valor das peças" 250,50 e "Prazo" 5; clicar em "Enviar orçamento". | Total R$ 350,50. Volta à lista de pendentes sem a OS de M-1 e mostra "Orçamento da OS #N enviado com sucesso." | S13 | |
| A-5 | Selecionar a OS de M-2 e clicar em "Recusar por falta de estoque"; no diálogo "Confirmar", escolher o botão de negação (Yes/No ou Sim/Não, conforme o idioma do sistema): "Não". | Nada muda; a OS continua na lista. | | |
| A-6 | Repetir e, no diálogo "Confirmar", escolher "Sim". | A OS sai da lista de pendentes. | S14 | |
| A-7 | Tentar chegar às telas de consulta de OS. | O menu não oferece essas telas. | | |
| A-8 | Na lista de pendentes, clicar em "Atualizar lista". | A lista é recarregada sem erro e mantém as OS ainda pendentes. | | |

### 2.4 Cliente (código 10 e 11)

| ID | Ação | Resultado esperado | Captura | Resultado |
|---|---|---|---|---|
| C-1 | Identificar-se como Cliente 10. | Menu só com "Ordens de serviço"; aparece a OS de M-1 com estado "Aguardando aceite do cliente". | S15 | |
| C-2 | Abrir o detalhe dessa OS. | Mostra orçamento (total 350,50, prazo 5 dias) e o histórico com a transição do Almoxarife. | S16 | |
| C-3 | Trocar para o Cliente 11. | Não aparece a OS recusada em A-6 (de M-2) nem as do cliente 10; lista vazia com a mensagem de lista vazia. | S17 | |
| C-4 | Como Cliente 11, buscar o número da OS de M-1. | Mensagem de acesso negado: "Você não tem permissão para executar esta operação." | | |

### 2.5 Gerente (código 1)

| ID | Ação | Resultado esperado | Captura | Resultado |
|---|---|---|---|---|
| G-1 | Identificar-se como Gerente. | Menu com "Ordens de serviço" e "Recusadas por falta de estoque". A lista traz as duas OS: uma "Aguardando aceite do cliente" e uma "Recusada por falta de estoque". | S18 | |
| G-2 | Abrir "Recusadas por falta de estoque". | Só a OS de M-2. | S19 | |
| G-3 | Abrir o detalhe dela e clicar em voltar. | Detalhe mostra a recusa no histórico; voltar retorna à lista de recusadas. | S20 | |
| G-4 | Buscar por número na lista de ordens. | Abre o detalhe de qualquer OS existente. | | |

### 2.6 Persistência e configuração

| ID | Ação | Resultado esperado | Captura | Resultado |
|---|---|---|---|---|
| P-1 | Fechar o aplicativo e abri-lo de novo com o mesmo `validacao.db`; entrar como Gerente. | As mesmas OS, estados e históricos continuam presentes. | S21 | |
| P-2 | Abrir com `just run-gui --memory`; criar uma OS como Mecânico; fechar e abrir de novo. | Nada foi mantido (repositório volátil). | | |
| P-3 | Abrir com `--company "Outra Marca"`. | O título e o nome na lateral mudam sem recompilar. | S22 | |

### 2.7 Teclado e padrão visual (issue #73)

| ID | Ação | Resultado esperado | Resultado |
|---|---|---|---|
| K-1 | Em cada tela principal, navegar só com Tab/Shift+Tab. | A ordem de foco segue a ordem visual e todos os controles são alcançáveis. | |
| K-2 | No campo "Número da OS", digitar e apertar Enter. | Executa a busca. | |
| K-3 | Comparar textos e botões entre as telas. | Mesmo padrão de grafia e de nomes de botões. | |

## 3. Verificação estática (critério 3 da #74)

Na raiz do repositório, o comando abaixo deve **não retornar nada**:

```
grep -rnE '#include *"(ServiceOrderService|SqliteRepository|FakeRepository|RepositoryFactory)' src/gui include/gui
```

Resultado: ________________

## 4. Fechamento

- Ambiente: SO ____, Qt ____, commit ________, data ________.
- Executado por: ________________. Conferido por (segunda pessoa): ________________.
- Defeitos encontrados (se houver), com o ID do teste: ________________.
- Critérios da #74: todas as operações do mapa executadas pela GUI (seções 2.2 a 2.5);
  perfis sem acesso não veem a tela e os erros aparecem (A-7, C-4, M-3, M-8); busca por
  includes concretos sem resultado (seção 3).

## Verificação humana complementar em tela física

Registrar sistema, resolução, escala, área útil e tecnologia assistiva. Repetir
em 1024 × 600, 1280 × 720, 1366 × 768, 1600 × 900 e 1920 × 1080, nas escalas
100%, 125% e 150% disponíveis. A [matriz automatizada](../doc/Usabilidade.md)
não preenche os resultados manuais.

| Ação | Resultado esperado | Resultado humano |
|---|---|---|
| Identificar-se com Tab, Shift+Tab e Espaço | Rótulos anunciados e Entrar alcançável | Pendente |
| Preencher a abertura, adicionar 13 peças e maximizar/restaurar | Dados preservados e rodapé visível | Pendente |
| Rolar no formulário e na tabela com mouse e touchpad | É possível alcançar a última peça e removê-la | Pendente |
| Recusar e pressionar Esc, depois enviar orçamento válido | Cancelamento mantém a pendência até o envio | Pendente |
| Consultar pelo número, ler texto longo e histórico, voltar | Estados legíveis e colunas acessíveis | Pendente |
| Trocar usuário e fechar a janela | Perfil correto e encerramento sem travar | Pendente |
