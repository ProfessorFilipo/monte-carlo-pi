# Monte Carlo Pi — Processos x Threads

Projeto de apoio para a aula prática de Sistemas Operacionais sobre
**processos, threads, comunicação entre processos (IPC) e comunicação
entre threads**. Veja `LESSON_PLAN.md` para o roteiro completo da aula
(teoria, tempos, roteiro de cada versão).

O problema usado é a estimativa de π pelo método de Monte Carlo:
gerar pontos aleatórios em um quadrado e contar quantos caem dentro do
círculo inscrito (π ≈ 4 × pontos_dentro / pontos_totais). É um problema
"embaraçosamente paralelo" — cada fatia de pontos é independente — o
que o torna ideal para demonstrar, de forma incremental, diferentes
estratégias de paralelismo.

## Estrutura

```
monte-carlo-pi/
├── CMakeLists.txt
├── README.md
├── LESSON_PLAN.md
└── src/
    ├── v0_serial.c            # baseline serial
    ├── v1_fork_pipe.c         # processos (fork) + pipe
    ├── v2_threads.c           # threads, slots privados (sem lock)
    ├── v3a_race_condition.c   # threads SEM protecao (demo de bug)
    └── v3b_mutex_fixed.c      # threads COM mutex (corrigida)
```

Cada arquivo é standalone e comentado — foi pensado para ser lido e
codado ao vivo, incremento por incremento, na ordem acima.

## Abrindo no CLion

1. Clone o repositório.
2. No CLion: `File > Open...` e selecione a pasta `monte-carlo-pi`
   (o CLion detecta o `CMakeLists.txt` automaticamente).
3. Cada versão é um **target/executável separado**
   (`v0_serial`, `v1_fork_pipe`, `v2_threads`, `v3a_race_condition`,
   `v3b_mutex_fixed`) — no seletor de configuração de execução do
   CLion dá para trocar entre elas em um clique, sem precisar mexer
   no CMake durante a aula.

## Calibração ANTES da aula (importante)

Todos os arquivos usam `#define TOTAL_POINTS 200000000L` como ponto de
partida. Teste na máquina que será usada na projeção e ajuste esse
número para que a **versão serial (V0)** leve entre 5 e 10 segundos —
tempo suficiente para a turma perceber visualmente a demora, mas sem
travar a aula. Como o valor está definido nos 5 arquivos, ajuste em
todos ao mesmo tempo (busca e substitui `200000000L`).

Máquinas Apple Silicon tendem a ser rápidas; pode ser necessário
subir para 300–500 milhões de pontos para um efeito visual claro.

## Roteiro de execução em aula

1. `v0_serial` — rodar, anotar o tempo.
2. `v1_fork_pipe` — rodar, comparar tempo com V0.
3. `v2_threads` — rodar, comparar tempo com V1 (criação de thread é
   mais barata que `fork`).
4. `v3b_mutex_fixed` — rodar **antes** da v3a, e **anotar o valor
   exato** de "Pontos dentro do círculo". Esse número é
   determinístico (as seeds são fixas por índice de worker) e deve
   ser **idêntico** ao que V1 e V2 produziram.
5. `v3a_race_condition` — rodar **várias vezes seguidas** (3 a 5×) e
   comparar cada resultado com o número anotado no passo 4. Em algum
   momento (nem sempre na primeira tentativa) o valor vai vir
   **menor** — isso é a condição de corrida derrubando incrementos.
   Isso foi validado durante a preparação: em execuções de teste, a
   V3a bateu com o valor correto em 2 das 3 tentativas e errou na
   3ª — é normal a corrida não aparecer sempre, é probabilística.

Essa ordem (rodar V3b antes de V3a) é proposital: dá à turma um
número "verdade" para comparar visualmente contra os resultados
instáveis da V3a, em vez de pedir para acreditarem que "está errado".

## Observação técnica sobre `v3a_race_condition.c`

Esse arquivo é compilado com `-O0` (ver `CMakeLists.txt`) de propósito,
para manter a demonstração focada no problema de **intercalação entre
threads**. Em otimizações mais agressivas o compilador pode manter a
variável global em um registrador durante parte do laço — outra faceta
do mesmo problema (a race torna o comportamento indefinido em C), útil
como pergunta avançada se a turma perguntar "por que só esse arquivo
está em -O0?".
