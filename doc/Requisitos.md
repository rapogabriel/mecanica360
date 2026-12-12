# Rastreamento de requisitos {#m360_requisitos}

A matriz usa as issues acadêmicas consultadas pela API do GitLab e o documento
`Mecanica360_Sprint6 (4).docx`. Os identificadores CT correspondem aos cenários
implementados para CU-01 a CU-04. O texto integral da ERS-M360-1.4.1, o
enunciado original do TP, as listas do professor e o template oficial
Handle-Body não foram localizados no material consultado. A versão da Sprint 6
registra o escopo adotado e uma proposta arquitetural posterior.

| Requisito | Implementação | Arquivo | Teste | Evidência | Situação |
| --- | --- | --- | --- | --- | --- |
| A. CU-01, abertura por Mecânico | Validação e geração de ID no repositório | `ServiceOrderService.cpp`, `RepositoryFactory.cpp` | `test_cu01_open_so.cpp`, CT-01.1 a CT-01.3 | IDs distintos, valores e estado inicial preservados | Verificado nos backends ativos |
| A. CU-02, orçamento por Almoxarife | Seleção de pendentes, validação, orçamento, mudança atômica | `ServiceOrderService.cpp` | `test_cu02_budget.cpp`, CT-02.1 a CT-02.6 | Valor, prazo, perfil, erros e histórico | Verificado nos backends ativos |
| A. CU-03, falta de estoque | Registra recusa e autor da transição | `ServiceOrderService.cpp` | `test_cu03_reject.cpp`, CT-03.1 a CT-03.4 | Erros de permissão, inexistência e estado, mais recusa válida | Verificado nos backends ativos |
| A. CU-04, consulta e histórico | Filtros por usuário e estado, busca por número | `ServiceOrderService.cpp` | `test_cu04_check.cpp`, CT-04.1 a CT-04.11 | Snapshot de consulta, permissões, histórico e recusas | Verificado nos backends ativos |
| A/B. Catch2, BDD e documentação | Funcionais só por contratos e casos unitários por classe | `test/funcional`, `test/unit`, `Doxyfile` | `unit`, `funcional` | CT-01 a CT-04, relatórios Catch2 e páginas Doxygen | Execução local. Aceite de dois integrantes e pipeline oficial pendentes |
| B. Forma canônica | Valores e OS copiáveis. SQLite não copiável. Serviço preserva o repositório injetado | `ValueClasses.h`, `ServiceOrder.h`, `ServiceOrderService.h`, `SqliteRepository.h` | `test_ServiceOrder.cpp`, suites de valor, repositório e serviço | Cópia independente e reuso após movimento da OS | Implementado |
| B. Uso de `friend` para inspeção interna | Testes existentes exercitam a interface de cada classe concreta. O mapper reidrata pela API pública `ServiceOrder::fromSnapshot` | `test/unit`, `ServiceOrder.h` | Casos de domínio e Data Mapper | A #48 restringe como acessar atributos privados. A Sprint 6 também descreve um formato de funções amigas por método | Formato original do professor indisponível. Conforme a #48 quanto à ausência de acesso direto indevido |
| C. Injeção convencional e camadas | Console monta repositório e serviço e injeta o contrato na apresentação | `ConsoleMain.cpp`, `Console.cpp`, `docker/CMakeLists.txt` | `test_app.cmake`, `M360_BUSINESS_ONLY` | Console em processo separado, negócio sem SQLite/Qt | Arquitetura atual verificada. Aprovação anterior à frameworkização depende de ata ou aceite |
| C/F. Três DLLs, símbolos, IoC, cliente | Fábricas por subsistema e `runApplication` | `src/main.cpp`, `Application.cpp`, `include/*Factory.h` | `check_exports.cmake`, `gui_api_tests`, `public_api_tests`, `doc/exemplos` | Bibliotecas Linux, consumidor externo, marcas e backends intercambiáveis | Linux verificado. DLLs Windows e pipeline oficial pendentes |
| C. Customização em compilação e execução | Política estática completa ou regras estáticas independentes, mais injeção de regras/fábricas em execução | `ServiceRules.h`, `IServiceFactory.h` | `test_service_construction.cpp`, `test_public_api.cpp`, cliente externo Qt | Políticas produzem resultados distintos com a mesma biblioteca | Implementado |
| C. Assembler, nomes e DLL por serviço | A versão 2 da Sprint 6 descreve registro e carga dinâmica. A #86 pede três DLLs. A árvore usa ligação tipada | `docker/CMakeLists.txt`, `Application.cpp` | `check_exports.cmake` | Dependências ELF demonstram a ligação efetiva | Divergência registrada. Obrigatoriedade do desenho da Sprint 6 depende do enunciado/aceite |
| D. Template Handle-Body | Template local de posse exclusiva e cópia profunda | `include/HandleBody.h` | `test_HandleBody.cpp` | Cópia, autoatribuição, movimento e exceção na cópia | Alternativa técnica validada. Template oficial pendente |
| D. Aplicação do padrão | Corpos opacos na OS, serviço e repositório SQLite | `ServiceOrder.cpp`, `ServiceOrderService.cpp`, `SqliteRepository.cpp` | Suites de valores, serviço, SQLite e regressão da OS movida | Reidratação, histórico, estado e regras preservados | Implementado nos tipos ativos |
| E. Composite em três níveis | Folha e pacote pela mesma interface, somas recursivas e orçamento consolidado | `ServiceItems.h`, `ServiceItems.cpp` | `test_ServiceItems.cpp`, CU-02, `test_sqlite_repository.cpp` | Custos, prazos, remoção, ciclos, cópia e reabertura | Implementado. Falta confirmar subitens na ERS |
| F. Repository, Data Mapper, Singleton | SQLite com mapeamento e transações, FakeRepository em memória e instantâneos de AppConfig | `SqliteRepository.cpp`, `FakeRepository.cpp`, `AppConfig.cpp` | Casos SQLite, concorrência, AppConfig | Rollback, concorrência, chaves e versão de esquema | Backends atuais verificados. As referências históricas a FileRepository precisam de atualização formal nas issues |
| F. GUI Qt e persistência | GUI por fábricas e serviço público, reinício real em processos separados | `QtViewFactory.cpp`, `test_gui_restart.cmake` | `acceptance_tests`, `acceptance_api_tests`, rótulo `acceptance` | Mecânico escreve, Gerente lê, Almoxarife atualiza e Cliente consulta | Validação local. Aceite de dois integrantes e pipeline oficial pendentes |
| F. Doxygen e evidências | Referência gerada, README e comandos de reprodução | `Doxyfile`, `doc/Integracao.md`, `docs/evidencias/entrega` | Doxygen com warnings fatais | Geração local e roteiro de persistência | Publicação depende da integração oficial |
| Opcional. Sanitizers | CMake e Just instrumentam a aplicação e os testes no Linux | `docker/CMakeLists.txt`, `Justfile` | Catch2 e QTest completos com ASan, LSan e UBSan | Histórico e validação atual separados no inventário | LSan pendente nesta execução |

Os critérios de CP3 e CP5 ainda citam o backend binário. A retirada foi
integrada na !38, e os roteiros atuais validam SQLite em disco e memória nos
casos aplicáveis. A redação anterior permanece no GitLab até revisão da equipe.
Factory Method, Abstract Factory, MVC e a arquitetura da Sprint 6 são
discutidos no documento de arquitetura, com limites explícitos da evidência.

## Matriz de aceitação da Sprint 6

A evidência funcional vem das interfaces de serviço. A evidência de aceitação
usa GUI e SQLite em disco. Caminhos abaixo são relativos a `test/acceptance/`.

| Requisito | Cenários funcionais | Evidência de aceitação | Critério observado |
| --- | --- | --- | --- |
| Identificação e perfis, #66 | `test_permissions.cpp` | `gui_widgets/test_acceptance_identification.cpp` | Nome vazio bloqueado, autoria correta após troca de usuário |
| CU-01 | CT-01 | `gui_widgets/test_acceptance_mechanic_stockroom.cpp` | Cadastro pelo mecânico, dados e pendência |
| CU-02 | CT-02 | Mesmo arquivo e `test_gui_persistence.cpp` | Orçamento válido muda estado e fila, prazo inválido preserva a ordem |
| CU-03 | CT-03 | `test_gui_persistence.cpp` | Cancelamento sem alteração, confirmação com um evento e sem orçamento |
| CU-04, #71 e #77 | CT-04 | `gui_widgets/test_acceptance_query_manager.cpp`, `gui_widgets/test_acceptance_search_by_id.cpp` | Filtros, detalhe, recusas e mensagens por perfil |
| Persistência, #75 | CU-01 e CU-04 | `test_gui_restart.cmake` e `test_gui_persistence.cpp` | A placa gravada pelo mecânico aparece ao gerente em outro processo |

O [guia de testes](Testes.md) detalha dados, resultados e reprodução.

## Critérios de usabilidade da GUI

Em janela reduzida, o mecânico deve alcançar os campos e as ações com mouse
ou teclado, mantendo os dados após redimensionar. O rodapé de abertura deve
permanecer visível. A identificação deve permitir entrar por teclado. Na
confirmação de recusa, Esc deve manter a ordem pendente. A lista pode rolar
horizontalmente dentro da tabela. Consulte os cenários compactos em [Testes](Testes.md).
