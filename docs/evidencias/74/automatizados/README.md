# Validacao automatizada complementar

Data: 10/12/2026
Responsavel: Ana Gabriela Gomes
Commit integrado validado: 83a402a
Ambiente: Docker, Qt6 offscreen, Catch2 e SQLite.

## Resultados

- Compilacao concluida com sucesso.
- CTest: 172 de 172 testes aprovados.
- Unitarios: 92 testes e 511 assertions.
- Funcionais: 43 testes e 997 assertions.
- Integracao: 32 testes.
- GUI: 5 testes.
- Tempo do CTest: 7,30 segundos.
- Codigo de saida: 0.
- Seis pipelines aprovados na consulta ao GitLab.

## Cobertura

- Abertura de OS e valores decimais.
- Conversao de unidades de prazo.
- Envio de orcamento e recusa de OS.
- Consultas por numero e por perfil.
- Tratamento de entradas invalidas.
- Restricoes de acesso.
- Limpeza da busca ao trocar de usuario.
- Persistencia SQLite e repositorio Memory.
- Integracao da GUI com IoC.

## Evidencias

- validacao-completa.txt: log da compilacao e dos testes.
- resultados.xml: resultados JUnit.
- status-mrs.csv: consulta dos pipelines.

## Validacao manual complementar

A abertura de OS com mao de obra de R$ 150,50,
a conversao de duas semanas para 14 dias e o envio
de orcamento de R$ 400,00 foram confirmados pela executora.

Essas confirmacoes nao possuem novas capturas anexadas.
As sete capturas anteriores permanecem preservadas.

Os testes automatizados complementam, mas nao substituem
integralmente, a validacao manual prevista no roteiro.