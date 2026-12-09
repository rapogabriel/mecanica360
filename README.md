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
`logicaNegocio`, `dataAccess` e apresentação. A GUI Qt oficial está no worktree
de integração. Veja [arquitetura, padrões e persistência](doc/Arquitetura.md).

## 🤝 Colaboração entre grupos — BCC322

No contexto acadêmico, o Mecânica360 e o Azimute participam de uma relação de cliente e fornecedor, com papéis que se invertem conforme o projeto.

| Projeto | Cliente | Fornecedor |
|---|---|---|
| **Mecânica360** | Grupo Azul | Grupo Laranja — Azimute |
| **Azimute** | Grupo Laranja — Azimute | Grupo Azul — Mecânica360 |

No desenvolvimento do Mecânica360, o Grupo Azul atua como cliente e o Grupo Laranja como fornecedor. Já no Azimute, o Grupo Laranja assume o papel de cliente e o Grupo Azul, de fornecedor.

Essa colaboração envolve o alinhamento de responsabilidades, requisitos, entregas e critérios de aceitação entre as equipes.

## Compilação rápida

Com C++23, CMake 3.25+, Ninja, SQLite 3.37+ e Catch2 3 disponíveis, execute na
raiz da branch de trabalho.

```sh
cmake -S docker -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
build/bin/app --help
```

As regras do serviço são selecionadas na compilação com
`-DM360_SERVICE_POLICY=default` (padrão) ou
`-DM360_SERVICE_POLICY=example`. A política padrão preserva permissões por
perfil e validação atual. A política `example` permite acesso e aceita os
dados sem validação, apenas para demonstrar como um cliente pode substituir
as regras; não a use como configuração de produção. O contrato
`ServicePolicy` em `include/ServiceRules.h` define os quatro métodos exigidos
para uma política própria. A seleção vale para a biblioteca `logicaNegocio`,
portanto reconfigure e recompile-a ao trocar a opção:

```sh
cmake -S docker -B build-cliente -G Ninja -DM360_SERVICE_POLICY=example
cmake --build build-cliente --target app
```

O console usa SQLite e cria `mecanica360.db` no diretório de execução.
Para trocar o caminho, adicione `--sqlite CAMINHO` antes do comando.
Clientes C++ também podem selecionar o backend em memória.
O `FileRepository` foi aposentado após a definição acadêmica de usar um
banco de dados. A integração com a GUI exige Qt6. Consulte os comandos
completos, inclusive para Just, Docker, Doxygen e sanitizers, no guia abaixo.

## Documentação técnica

| Documento | Conteúdo |
| --- | --- |
| [API e migração](doc/API.md) | Assinaturas antes e depois de `f723cf0`, contratos, extensões e mudanças de compatibilidade. |
| [Dependências](doc/Dependencias.md) | Versões mínimas e verificadas, pacotes Ubuntu e diferenças no Docker e no CI. |
| [Arquitetura e persistência](doc/Arquitetura.md) | Dependências entre módulos, padrões, seleção do backend, esquema SQLite e concorrência. |
| [Guia de integração](doc/Integracao.md) | Build por branch, exemplos compiláveis e pontos de integração para as issues da equipe. |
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
