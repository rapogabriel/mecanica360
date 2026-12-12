# Evidências da validação visual da GUI

Data: 10/12/2026.

Responsável: Ana Gabriela Gomes.

## Ambiente

- Windows com WSL Ubuntu 24.04.
- Qt 6 e SQLite.
- Aplicação gráfica executada com banco de dados real.

## Capturas das telas

| Tela | Evidência | Resultado visual |
|---|---|---|
| T0 - Identificação | [Captura](T0-identificacao.png) | OK |
| T1 - Abertura de OS | [Captura](T1-abertura-os.png) | OK |
| T2 - OS pendentes | [Captura](T2-os-pendentes.png) | OK |
| T3 - Enviar orçamento | [Captura](T3-enviar-orcamento.png) | OK |
| T4 - Listagem de OS | [Captura](T4-listagem-os.png) | OK |
| T5 - Detalhes e histórico | [Captura](T5-detalhes-historico.png) | OK |
| T6 - OS recusadas | [Captura](T6-os-recusadas.png) | OK |

## Resultados complementares

- 172 testes automatizados aprovados na branch de validação.
- Nenhuma falha nos testes automatizados.
- Doxygen executado com código de saída 0.
- Guia de utilização por perfil gerado.
- Verificação estática sem includes concretos de serviço
  ou repositório nas pastas da GUI.

## Observações

As capturas comprovam a revisão visual das sete telas.

A OS 5 demonstrou a conversão de duas semanas para 14 dias
e a transição para o estado Aguardando aceite do cliente.

O orçamento registrado na OS 5 foi de R$ 280,00, com valor
das peças igual a zero.

A validação manual complementar permanece pendente.
As capturas não substituem integralmente o roteiro S10-CP4.