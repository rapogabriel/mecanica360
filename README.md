# 🔧 Mecânica360

**Sistema de gerenciamento para oficinas mecânicas**

Projeto acadêmico desenvolvido na disciplina **Engenharia de Software 1**, do curso de Ciência da Computação da Universidade Federal de Ouro Preto (UFOP).

## 📌 Sobre o projeto

O **Mecânica360** é um sistema de informação voltado ao gerenciamento de oficinas mecânicas. Seu objetivo é otimizar a rotina do estabelecimento, centralizando informações e facilitando o controle das operações, desde a abertura de uma ordem de serviço até o acompanhamento dos resultados da oficina.

A solução busca organizar os atendimentos, coordenar a disponibilidade de mecânicos e recursos, acompanhar orçamentos e autorizações e fornecer indicadores para apoiar a tomada de decisões.

## 🎯 Objetivos

- Organizar os atendimentos e as ordens de serviço.
- Coordenar a disponibilidade de mecânicos, peças e ferramentas.
- Registrar diagnósticos, prazos e custos dos serviços.
- Gerenciar orçamentos, revisões e autorizações dos clientes.
- Controlar o estoque e a utilização de recursos.
- Acompanhar impedimentos e reduzir atrasos evitáveis.
- Disponibilizar indicadores operacionais e financeiros para a gestão.

## ✨ Funcionalidades previstas nos requisitos

### 📝 Organização de atendimentos e ordens de serviço

- Abertura e acompanhamento de ordens de serviço (OS).
- Registro de diagnósticos, serviços necessários e estimativas de prazo.
- Acompanhamento do estado de cada item de serviço.
- Registro de atrasos, tempos de espera e impedimentos.
- Encerramento e cancelamento de ordens de serviço.

### 💰 Orçamentos e autorizações

- Elaboração e envio de orçamentos aos clientes.
- Registro de aprovação ou recusa de serviços.
- Solicitação e acompanhamento de revisões de orçamento.
- Registro de alterações de custos e prazos.

### 📦 Gestão de estoque e recursos

- Cadastro e consulta de peças e ferramentas.
- Controle de entradas, saídas e disponibilidade.
- Acompanhamento dos níveis de estoque.
- Reserva e liberação de recursos para os serviços.
- Registro de necessidades de reposição.

### 👨‍🔧 Gestão da equipe

- Cadastro de mecânicos e suas especialidades.
- Registro de horários, ausências e disponibilidade.
- Coordenação da alocação de profissionais.
- Reorganização de atividades diante de impedimentos operacionais.

### 📊 Indicadores operacionais e financeiros

- Acompanhamento do tempo médio de espera por item de serviço.
- Monitoramento da ociosidade dos mecânicos por impedimentos.
- Análise do tempo gasto pelo gerente com reorganizações.
- Acompanhamento do percentual de ordens concluídas em atraso.
- Análise financeira e acompanhamento do lucro líquido.

### 🔐 Administração e segurança

- Autenticação de usuários.
- Gerenciamento de contas, perfis e permissões.
- Atualização dos dados de perfil.
- Registro de falhas e ocorrências.
- Gerenciamento de backups e recuperação de dados.

## 👥 Perfis previstos nos requisitos

O sistema contempla cinco perfis principais:

| Perfil | Responsabilidades |
|---|---|
| **Cliente** | Acompanhar suas ordens de serviço e autorizar ou recusar orçamentos. |
| **Mecânico** | Registrar diagnósticos, abrir ordens de serviço e informar a execução e os impedimentos. |
| **Almoxarifado** | Controlar peças e ferramentas, verificar disponibilidades e elaborar orçamentos. |
| **Gerente** | Definir prioridades, alocar profissionais, acompanhar prazos e analisar indicadores. |
| **Administrador** | Gerenciar usuários, permissões, manutenção técnica e backups. |

Cada perfil possui responsabilidades e permissões específicas.

## Organização da implementação atual

O núcleo implementa abertura de ordem de serviço, orçamento, recusa por falta
de estoque e acompanhamento. O console reconhece os perfis `mechanic`,
`stockroom`, `customer` e `manager`. O código está organizado em
`logicaNegocio`, `dataAccess` e apresentação. A GUI Qt oficial está em `src/gui`. Veja [arquitetura, padrões e persistência](doc/Arquitetura.md).

## 🤝 Colaboração entre grupos — BCC322

No contexto acadêmico, o Mecânica360 e o Azimute participam de uma relação de cliente e fornecedor, com papéis que se invertem conforme o projeto.

| Projeto | Cliente | Fornecedor |
|---|---|---|
| **Mecânica360** | Grupo Azul | Grupo Laranja — Azimute |
| **Azimute** | Grupo Laranja — Azimute | Grupo Azul — Mecânica360 |

No desenvolvimento do Mecânica360, o Grupo Azul atua como cliente e o Grupo Laranja como fornecedor. Já no Azimute, o Grupo Laranja assume o papel de cliente e o Grupo Azul, de fornecedor.

Essa colaboração envolve o alinhamento de responsabilidades, requisitos, entregas e critérios de aceitação entre as equipes.

## Compilação rápida

Com C++23, CMake 3.25+, Ninja, SQLite 3.37+, Qt 6 e Catch2 3 disponíveis, execute na
raiz da branch de trabalho.

```sh
cmake -S docker -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
bin/app --help
bin/app_gui --help
```

A aplicação gráfica é `bin/app_gui`. Para abrir um banco existente, use
`just run-gui --sqlite oficina.db`. A opção `--memory` é útil em demonstrações
com dados descartáveis. O console da develop continua disponível como
`bin/app`. O exemplo de composição convencional também é gerado em
`bin/app_conventional`, com atalhos `just build-console` e `just run-console`.

### Testes

As [quatro suítes](doc/Testes.md) ficam em `test/`. Para compilar e executar
somente as jornadas de aceitação com Qt offscreen e SQLite, rode
`just teste acceptance`. O relatório consolidado fica em
`build/reports/acceptance.xml`. A sequência equivalente sem Just é

```sh
cmake -S docker -B build -G Ninja -DBUILD_TESTING=ON
cmake --build build --target acceptance_tests
ctest --test-dir build -L '^acceptance$' --output-on-failure --no-tests=error --output-junit reports/acceptance.xml
```

Para validar as suítes Catch2 e QTest, execute `just teste all` ou
`just test-docker`. Os sanitizers podem ser ativados em uma compilação
separada com `just test-sanitizers` ou `just test-docker-sanitizers`.

### Clientes externos

A API pública permite montar clientes externos com as bibliotecas
`dataAccess`, `logicaNegocio` e `gui`. O exemplo Qt seleciona uma política
de autorização e visibilidade por tipo no próprio cliente. A API também aceita implementações de regras
injetadas em execução, sem alterar as transições de estado. Para ativar a
política alternativa na compilação da biblioteca, use
`-DM360_SERVICE_POLICY=example` em um build dedicado de demonstração.

## Documentação técnica

| Documento | Conteúdo |
| --- | --- |
| [API e migração](doc/API.md) | Assinaturas antes e depois de `f723cf0`, contratos, extensões e mudanças de compatibilidade. |
| [Dependências](doc/Dependencias.md) | Versões mínimas e verificadas, pacotes Ubuntu e diferenças no Docker e no CI. |
| [Arquitetura e persistência](doc/Arquitetura.md) | Dependências entre módulos, padrões, seleção do backend, esquema SQLite e concorrência. |
| [Guia de integração](doc/Integracao.md) | Build por branch, exemplos compiláveis e pontos de integração para as issues da equipe. |
| [Requisitos e rastreabilidade](doc/Requisitos.md) | Critérios acadêmicos, casos de uso, cobertura e aceites. |
| [Histórico e evidências](doc/Historico.md) | As dez issues, commits, arquivos e resultados verificados. |

O documento acadêmico **ERS-M360-1.4.1 — Especificação de Requisitos**,
de 13 de outubro de 2026, registra o escopo e o backlog. Os guias técnicos
descrevem a implementação disponível nas revisões locais.

## 👩‍💻 Equipe

Projeto desenvolvido por estudantes de Ciência da Computação da **Universidade Federal de Ouro Preto (UFOP)**:

- Ana Gabriela
- André Luiz
- Gabriel
- Rayssa

---

*Mecânica360 — organização, acompanhamento e informação para uma gestão mais eficiente de oficinas mecânicas.*

## Interface em janelas pequenas

Na abertura da ordem, o formulário rola acima dos botões Limpar e Abrir ordem de serviço.
Consulte o [guia de teclado](include/gui/GuiaUsuario.md), a [revisão de usabilidade](doc/Usabilidade.md)
e as [capturas offscreen](docs/evidencias/usabilidade/).
