# Relatório de entrega técnica do Mecânica360

Base `origin/develop` em `6d637670358150b94095bde3b3719b84fefee1a3`.
Data de validação local: 11 de dezembro de 2026. A versão entregue inclui
alterações em arquivos sobre essa base. Consulte [Histórico](Historico.md)
para autores, hashes e merge requests, [Requisitos](Requisitos.md) para a
matriz, [Auditoria de integração](AuditoriaIntegracao.md) para as correções
posteriores e [Integração da entrega](IntegracaoEntrega.md) para os arquivos.

## S10-E4-01 — Doxygen final, README e evidências de persistência

O Doxyfile, o tema e a publicação Pages já existiam e foram mantidos. A
documentação da GUI e as capturas de Ana Gabriela da !44 continuam
disponíveis. Foram atualizados README, API, arquitetura, dependências,
integração e histórico. Doxygen referencia a matriz e o guia de testes. O
roteiro em `test/acceptance/test_gui_restart.cmake`, recuperado de
`ab111ba`, registra escrita e leitura com 31 e 17 asserções, respectivamente.
Doxygen 1.9.8 gerou HTML com zero avisos. Publicação no GitLab Pages
permanece dependente da integração oficial.

## S10-CP8 — DLLs, API pública, IoC e cliente validados

A !38 já fornecia as fábricas tipadas e IoC. A !43 de Ana Gabriela criou o
cliente Qt. Em `src/main.cpp` ele permanece como ponto de entrada gráfico, gerado
como `app_gui` para preservar o contrato existente da develop. A configuração
da aplicação continua no consumidor. Em `docker/CMakeLists.txt`
os testes de API e de GUI pública ganharam alvos ligados exclusivamente
pelos componentes compartilhados. `test_public_api.cpp` e a suíte Qt
confirmam substituição de fábricas, marca e configuração. `doc/exemplos`
compila em um projeto CMake independente. A política por tipo do cliente
foi adaptada do trabalho local `bfbed51` em conjunto com a política de
André Luiz na !42. `gui.exports` restringe a exportação Linux da GUI à
fábrica, verificada em `check_exports.cmake`. O mapper usa a fábrica pública `ServiceOrder::fromSnapshot` e o teste
de símbolos exige o contrato novo e a ausência de `restore`. A inspeção Linux e os dois clientes foram
executados. Falta executar DLLs e consumidores nativamente no Windows,
confirmar o pipeline oficial e resolver a divergência do desenho da Sprint 6.

## S10-CP7 — Arquitetura validada antes da frameworkização

A evolução pode ser examinada em `f723cf0`, `8617fac` e `4993706`. A
separação local de Rayssa em `527b02b` e `2ecfc71` foi recuperada em
`ConsoleMain.cpp` e nas receitas do Just. O console compõe os contratos e
`test_app.cmake` executa seu fluxo de negócio. `M360_BUSINESS_ONLY` e o
teste de símbolos demonstram independência de Qt/SQLite e ausência de
dependências cíclicas na ligação atual. `Arquitetura.md` documenta a
diferença entre composição convencional e IoC. A data do aceite dos
contratos e do congelamento da API antes da frameworkização não foi
comprovada. Aprovação formal pendente.

## S10-CP6 — Documentação e requisitos acadêmicos verificados

Foi reaproveitado o levantamento local de `6d72710`, comparado aos
critérios oficiais consultados e à Sprint 6. `Requisitos.md` rastreia
cada conjunto de requisitos de A a F, com testes e limitações. As
descrições atuais distinguem o desenho proposto com Assembler da
implementação com três bibliotecas, que a #86 pede. A ERS-M360-1.4.1
completa, o enunciado original, o template Handle-Body do professor e
listas acadêmicas não estavam acessíveis. A conferência desses itens e a
aprovação da tabela pelo grupo seguem pendentes.

## S10-CP5 — Integração GUI, negócio e persistência validada

A aceitação e o tema de Ana Gabriela, além da documentação dos testes
unitários de GUI de Gabriel/Raposo, vieram da base. Foram preservados os
testes de widgets e acrescentada uma jornada pela API pública que usa QTest
para envio, seleção e consulta, com prazo inválido, estado imutável diante
da falha, visibilidade por perfil e recusa após confirmação. `test_gui_persistence.cpp` e o roteiro
CTest cobrem a reabertura real entre processos com SQLite. A prova de
reabertura veio do trabalho local em `ab111ba`, adaptado às fontes atuais.
Os testes locais foram aprovados. Faltam pipeline no GitLab e dois aceites.
O critério histórico de FileRepository precisa refletir oficialmente a !38.

## S10-CP3 — Funcionalidades de negócio validadas

A base já tinha casos CU-01 a CU-04 e os testes de SQLite e concorrência.
Os testes de André Luiz foram mantidos, inclusive uso de contratos públicos
e casos de repositório. Foram adicionados a elaboração por pacote e o round
trip do orçamento consolidado. `test_cu02_budget.cpp` executa em memória e
SQLite, `test_sqlite_repository.cpp` reabre o arquivo e compara estado,
prazo e histórico, e `test_service_construction.cpp` valida duas políticas.
AppConfig tem teste de instância única. Escopo ativo verificado localmente.
Faltam dois aceites, pipeline oficial e atualização formal do backend legado.

## S9-E3-01 — Composite de itens de serviço

O orçamento existente armazenava valores e prazo. `ServiceItems.h` e
`ServiceItems.cpp` introduzem a interface uniforme, folha, pacote e
cálculo recursivo com controle de ciclos, cópia profunda e checagem de faixa.
A integração reaproveita `Budget`, `sendBudget` e o Data Mapper da equipe.
`test_ServiceItems.cpp`, CU-02 e a reabertura SQLite cobrem três níveis e
preservação de valores. A hierarquia é usada ao elaborar o orçamento e o
SQLite mantém o resultado consolidado no esquema 1. Os critérios
executáveis da #59 passam. A confirmação de subitens na ERS está pendente.

## S8-E3-01 — Aplicar Handle-Body às classes concretas

O corpo privado do SQLite, da !38, preserva conexão e mutex. A OS e o
serviço passaram a encapsular seus corpos em `ServiceOrder.cpp` e
`ServiceOrderService.cpp`. A migração manteve assinaturas, cópia independente,
persistência e contratos. A origem movida da OS é consultável e volta ao
estado padrão, com regressão em `test_ServiceOrder.cpp`. O mapper usa
a operação pública de reidratação `ServiceOrder::fromSnapshot`. `Arquitetura.md` explica a representação
direta dos valores e das interfaces sem estado. Os três tipos ativos estão
cobertos. É necessário recompilar consumidores pela mudança de ABI da OS.

## S8-E2-01 — Integrar o template Handle-Body e testá-lo

As referências locais e remotas consultadas continham o Handle-Body
especializado de SQLite. Foi escrito `include/HandleBody.h`, com Doxygen,
cópia profunda e estado vazio após movimento. Em `test_HandleBody.cpp`,
Catch2 verifica posse, autoatribuição, cópia, garantia forte e movimento.
ASan, LSan e UBSan executaram os testes. O template oficial permanece
indisponível. A substituição local cobre o requisito funcional, mas o
critério de proveniência oficial continua pendente.

## S6-CP2 — Testes unitários e funcionais validados

As issues #43, #44 e #45 constavam fechadas no GitLab. O trabalho de André
Luiz preservado em !47, !49 e !50 cobre forma canônica e funcional por
contratos. Testes de widgets que incluem classes de tela permanecem
executáveis em `test/acceptance/gui_widgets/`. `test/funcional/*.cpp`
usa o contrato público, sem main próprio, e roda CT-01 a CT-04. Os testes
existentes foram mantidos. JUnit é gerado pelo CTest. Dois aceites e o
pipeline oficial dessa revisão seguem pendentes.

## S6-E4-01 — Documentar os testes unitários e funcionais

A !34 e a documentação de widgets adicionada por Gabriel/Raposo na !52 já
traziam descrições de testes. Cada cenário de negócio recebeu descrição
de entrada, operação e resultado em `test/funcional`. Os arquivos
unitários faltantes receberam blocos Doxygen e `doc/Testes.md` vincula as
suítes a CT, seleção e evidências. As tags existentes foram preservadas,
com o rótulo histórico de FileRepository corrigido para SQLite nos testes
que já usavam SQLite. Doxygen local gerado com avisos fatais e sem avisos.
Tarefa técnica concluída.

## Integrar Sanitizers

Os guias anteriores descreviam flags manuais. `M360_SANITIZERS`,
`just test-sanitizers` e `just test-docker-sanitizers` passam a oferecer
builds separados. `GuiTestLifecycle.cpp` encerra a QApplication controlada
por Catch2 e substitui a prática de manter a instância alocada. As
suítes foram executadas no Linux com ASan, detecção de vazamentos habilitada
e UBSan sem modo de recuperação. Tarefa técnica concluída no ambiente
suportado. O fluxo Pages permaneceu intacto.

## Resultado histórico anterior à separação da aceitação

Os resultados desta tabela pertencem à entrega anterior. Consulte [a nova auditoria](IntegracaoEntrega.md) para os resultados da árvore reorganizada.

| Verificação | Base | Entrega |
| --- | --- | --- |
| Docker, suíte completa | 230 aprovados | 248 aprovados, 0 reprovados e 0 ignorados no CTest |
| Negócio isolado | 80 aprovados | 92 aprovados, 0 reprovados e 0 ignorados |
| Just `teste develop` / `teste all` | Seleção já existente na base | 248 em cada seleção |
| ASan, LSan, UBSan | Flags manuais documentadas anteriormente | 248 aprovados no perfil Linux instrumentado |
| Consumidores externos | Exemplos CMake existentes | Console em memória e SQLite, Qt em offscreen |
| Doxygen 1.9.8 | Configuração Pages | HTML gerado com 0 avisos |
| Bibliotecas Linux | `dataAccess`, `logicaNegocio`, `gui` | Três arquivos `.so` ligados e inspecionados |

A contagem do CTest inclui o roteiro que invoca os dois estágios Catch2
ocultos de reinício. A diferença de 18 inclui novos casos de Handle-Body,
Composite, política estática, GUI pública, reabertura e regressão da OS.
Foram modificados os testes de forma canônica para mover objetos nomeados,
os nomes dos casos SQLite, o tempo de vida da aplicação nos testes Qt e
as descrições Doxygen. Nenhuma asserção existente foi removida para obter
aprovação.

O esquema SQLite permanece na versão 1 e os testes abrem bancos temporários
com esquema existente. Nenhuma alteração de dependência de produção foi
necessária. `ServiceItems.h` e a fábrica de políticas por tipo ampliam a API.
A ABI muda para consumidores de `ServiceOrder`. As dependências ELF são
`gui → logicaNegocio` e `dataAccess → logicaNegocio, SQLite`; o negócio
não liga Qt nem SQLite. A persistência fica atrás do Repository e a
composição dos módulos depende dos contratos. O mapper acessa a
operação pública de reidratação, e os testes de clientes públicos validam limites
de ligação.

O desenho com Assembler não foi introduzido. A #86 pede três bibliotecas,
enquanto a versão 2 da Sprint 6 descreve outra distribuição e seleção por
nome. A adoção desse desenho alteraria a ABI, o protocolo de registro, a
estrutura de serviços e os clientes. A confirmação de precedência depende
do enunciado indisponível ou de validação acadêmica. As capturas históricas
mostram a GUI oficial; os testes atuais usaram `offscreen`. Windows,
publicação no Pages, execução no CI oficial e aceites requerem os ambientes
e permissões correspondentes.
