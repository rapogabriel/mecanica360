# Dependências e integração técnica

O documento local da Sprint 6 contém dois diagramas. O primeiro usa
`ServiceOrderService`, `ServiceOrderRepository`, `OpeningData` e `ServiceOrder`
com semântica de valor. O segundo introduz Assembler com registro e carregamento
de DLLs, interfaces de domínio clonáveis, quatro portas de serviço e uma DLL
por serviço. A integração em três bibliotecas solicitada para #83 usa a API
de valor atual. A migração para o segundo desenho exige mudança coordenada nos
contratos de serviço, persistência e GUI.

| Tarefa da equipe | Dependência local | Ponto compartilhado e encaminhamento |
| --- | --- | --- |
| S6-E1-01 | #44, #54, #80 | `IServiceOrderService.h` é a interface única usada hoje. A referência `origin/feat/declarar-service` declara sete operações em uma classe concreta com parâmetros por valor. A implementação consolidada usa referências constantes e conserva os sete casos, com uma sobrecarga adicional para consulta por ID já presente no domínio. Implementações precisam recompilar com o cabeçalho atual. |
| S8-E2-01 e S8-E3-01 | #44, #54, #60, #80 | Pontos de mudança em `OpeningData`, `ServiceOrder`, interfaces do serviço e Data Mapper. SQLite já tem um Body privado de posse exclusiva. A migração do domínio para Handle-Body deve preservar cópia independente, reconstrução e histórico. Nenhum template correspondente foi localizado nas referências Git disponíveis. |
| S9-E3-01 | #60 | Composite pode acrescentar itens hierárquicos ao domínio e ao Mapper. Uma futura migração versionada pode representar ordem, nó pai, posição e tipo de cada nó, validar referências e ciclos e preservar a leitura dos dados da versão 1. Manter as peças existentes e migrar somente após definição da relação delas com o Composite. Nenhuma implementação correspondente foi localizada nas referências disponíveis. |
| S10-E3-03 (#62) | #54, #80, #82, #84 | `IServiceFactory::create(repository)` permite injetar outro serviço ou decorar o padrão. Validadores de abertura e orçamento tratam validade de entrada. Política de acesso trata permissão e visibilidade. Templates podem selecionar políticas na compilação. A escolha de fábrica pelo cliente ocorre em execução e `runApplication` controla montagem e ciclo de vida. |
| GUI oficial e testes de aceitação | #54, #55, #80, #83, #84 | `OrderGateway` traduz os casos de uso em `QtViewFactory.cpp`. A apresentação recebe `IServiceOrderService`. Adaptações de testes devem trocar a construção concreta por fábricas e manter asserções. |
| S10-E3-08 | #56, #61, #80, #82, #84 | A composição convencional explicita criação e injeção em `src/main.cpp`. O cliente do framework pode incluir `ServiceOrderApi.h`, configurar `ApplicationSettings` e chamar `runApplication` com uma fábrica de vista. Para Qt, criar `QApplication` na thread gráfica e fornecer `qtViewFactory()`. |
| Suítes e documentação da equipe | #44, #54, #60, #80, #83 | Funcionais usam os contratos públicos. Unitários podem usar cabeçalhos privados. Os repositórios externos e dublês devem implementar `updateIfState` atomicamente e recompilar pela alteração na ABI. |

A cadeia principal é #44 → #54 → #55 → #56. #60 implementa a porta
de #54. #61 fornece a configuração que alimenta #82. #80 publica os contratos
compostos por #82 e #84, com #83 definindo a fronteira de ligação que a GUI
oficial e o cliente de S10-E3-08 usam.

Os principais pontos de conflito são as assinaturas do serviço, a representação
de `OpeningData` e `ServiceOrder`, a atomicidade das transições, a composição
de `main.cpp`, o CMake e as fixtures da GUI. O contrato compilável encontra-se
em `include/`. [Arquitetura e API](Arquitetura.md) descreve a configuração e
a persistência.
