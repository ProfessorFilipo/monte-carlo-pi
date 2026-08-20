# Plano de Aula — Processos e Threads (Sistemas Operacionais)

**Duração:** 1h
**Formato:** professor com acesso ao computador (projeção); parte
teórica curta + parte prática de live coding em C (CLion, macOS).
**Aplicação usada na parte prática:** estimativa de π pelo método de
Monte Carlo (ver `README.md` para detalhes técnicos e calibração).

## Objetivos da aula

- Conceito de processo e de thread
- Diferenças entre processos e threads
- Limitações de processos e de threads
- Comunicação entre processos (IPC)
- Comunicação entre threads

## Distribuição do tempo

| # | Bloco | Duração | Acumulado |
|---|---|---|---|
| 1 | Teoria: processos, threads, diferenças, limitações, IPC | 12 min | 0:12 |
| 2 | Apresentação do problema (Monte Carlo) + tour rápido do esqueleto no CLion | 3 min | 0:15 |
| 3 | V0 — versão serial (live coding) | 10 min | 0:25 |
| 4 | V1 — processos com `fork()` + `pipe` (live coding) | 13 min | 0:38 |
| 5 | Ponte teórica: outros mecanismos de IPC (sem codar) | 2 min | 0:40 |
| 6 | V2 — threads com slots privados (live coding) | 12 min | 0:52 |
| 7 | V3 — condição de corrida e correção com mutex | 5 min | 0:57 |
| 8 | Fechamento: tabela-resumo e perguntas | 3 min | 1:00 |

## Bloco 1 — Teoria (12 min)

### Processo
- Unidade de execução com **espaço de endereçamento próprio**.
- Possui um PCB (Process Control Block): PID, estado, registradores,
  tabela de páginas, arquivos abertos etc.
- Estados típicos: novo → pronto → executando → (bloqueado) →
  terminado.

### Thread
- Fluxo de execução **dentro** de um processo.
- Compartilha o espaço de endereçamento do processo (código, dados,
  heap) com as demais threads do mesmo processo.
- Tem pilha (stack) e registradores próprios.

### Diferenças-chave

| Aspecto | Processos | Threads |
|---|---|---|
| Memória | Isolada (cada um a sua) | Compartilhada (mesmo processo) |
| Criação | Mais cara (`fork`, cópia/COW da memória) | Mais barata |
| Comunicação | Precisa de IPC explícito | Acesso direto à memória compartilhada |
| Falha | Isolada — um processo cair não derruba outro | Uma thread com bug pode corromper o processo inteiro |
| Troca de contexto | Mais cara (troca de espaço de endereçamento) | Mais barata |

### Limitações

**Processos:**
- Overhead de criação, mesmo com copy-on-write.
- Comunicação exige mecanismo explícito (não há "variável global"
  compartilhada entre processos por padrão).
- Sincronização entre processos é mais cara que entre threads.

**Threads:**
- Condições de corrida (race conditions) quando múltiplas threads
  acessam a mesma memória sem sincronização.
- Deadlocks quando a sincronização é malfeita.
- Debugging mais difícil (bugs não determinísticos).
- Falta de isolamento: uma thread instável pode comprometer todo o
  processo.

### Comunicação entre processos (IPC) — visão geral
- Pipes (anônimos) e FIFOs (nomeados)
- Memória compartilhada (`shmget`/`mmap` com `MAP_SHARED`)
- Sockets (inclusive locais, `AF_UNIX`)
- Filas de mensagens
- Sinais (para notificação simples, não para transferir dados)

*(Na aula só codificamos pipe — os demais mecanismos entram na "ponte
teórica" do bloco 5, como panorama.)*

### Comunicação entre threads — visão geral
- Memória compartilhada direta (é o padrão)
- Mutexes (exclusão mútua)
- Variáveis de condição (`pthread_cond_t`)
- Semáforos
- Operações atômicas

## Bloco 2 — Apresentando o problema (3 min)

Estimar π por Monte Carlo: gerar pontos aleatórios em um quadrado
[-1,1]×[-1,1] e contar quantos caem dentro do círculo unitário
inscrito. π ≈ 4 × (pontos dentro / pontos totais).

Por que esse problema: é "embaraçosamente paralelo" (cada ponto é
independente dos demais), então dá pra ir **incrementando** a solução
— serial → processos → threads — sem reescrever a lógica central a
cada passo, só a forma de distribuir e agregar o trabalho.

Mostrar rapidamente o `CMakeLists.txt` já pronto com os 5 targets, para
a turma entender a estrutura antes do código começar a aparecer.

## Bloco 3 — V0: versão serial (10 min)

Arquivo: `src/v0_serial.c`.

Codar ao vivo:
1. Laço gerando N pontos aleatórios com `rand_r`.
2. Teste `x*x + y*y <= 1.0`.
3. Contador `inside`.
4. Medição de tempo com `clock_gettime(CLOCK_MONOTONIC, ...)`
   (destacar: **tempo de parede**, não tempo de CPU — importante para
   comparar de forma justa com as próximas versões).

Rodar, anotar o tempo — esse é o **baseline**.

## Bloco 4 — V1: processos com `fork()` + `pipe` (13 min)

Arquivo: `src/v1_fork_pipe.c`.

Roteiro de código:
1. Dividir `TOTAL_POINTS` em `NUM_PROCESSES` fatias iguais.
2. Criar um pipe por processo filho **antes** do `fork` (destacar:
   os descritores são herdados pelos filhos).
3. `fork()` em laço; no filho, fechar a ponta de leitura do pipe,
   calcular a fatia, escrever o resultado no pipe e sair.
4. No pai, fechar a ponta de escrita, ler de cada pipe, somar, e usar
   `wait()` para evitar processos zumbis.

**Discussão em aula:** por que não dá pra simplesmente somar direto
numa variável global como se fosse uma thread? Porque cada filho tem
sua **própria cópia** da memória do processo (copy-on-write) — o pai
nunca vê as mudanças que o filho faz na "sua" cópia de uma variável.
Daí a necessidade do pipe.

Rodar, comparar o tempo com V0.

## Bloco 5 — Ponte teórica: outras formas de IPC (2 min)

Sem codar — só mencionar: memória compartilhada (`shmget`/`mmap`),
sockets, filas de mensagem, sinais. Pipe foi só a mais simples de
caber no tempo da aula.

## Bloco 6 — V2: threads com slots privados (12 min)

Arquivo: `src/v2_threads.c`.

Roteiro de código:
1. Array global `results[NUM_THREADS]`.
2. `pthread_create` para cada thread, passando um índice.
3. Cada thread calcula sua fatia e escreve em `results[índice]` — uma
   posição só dela.
4. `pthread_join` em todas, depois somar o array.

**Discussão em aula:** por que não precisou de pipe aqui? Porque
threads do mesmo processo **compartilham memória automaticamente** —
o array já é visível para todas. E por que não precisou de mutex,
mesmo compartilhando memória? Porque cada thread escreve numa posição
**diferente** do array — não há disputa pelo mesmo endereço.

Rodar, comparar tempo com V1 (criação de thread costuma ser bem mais
barata que `fork`).

## Bloco 7 — V3: condição de corrida e correção (5 min)

### V3a — `src/v3a_race_condition.c`
Mudança em relação à V2: em vez de escrever em slots privados, todas
as threads incrementam **diretamente** a mesma variável global
`total_inside`, sem proteção.

Rodar `v3b_mutex_fixed` primeiro (ver ordem sugerida no
`README.md`) para ter um número "verdade" anotado, depois rodar
`v3a_race_condition` de 3 a 5 vezes seguidas — em algum momento o
resultado virá menor que o número correto. Isso é a condição de
corrida: `total_inside++` não é atômico (é ler, somar, escrever), e
duas threads podem "pisar" uma na atualização da outra.

### V3b — `src/v3b_mutex_fixed.c`
Correção: cada thread volta a acumular localmente (`local_inside`,
como na V2) e só entra em uma seção crítica protegida por
`pthread_mutex_lock/unlock` **uma vez**, no final, para somar seu
resultado parcial na variável global.

**Discussão em aula:** por que não colocar o lock dentro do laço, a
cada incremento? Funcionaria (seria correto), mas a disputa constante
pelo mutex tornaria a versão tão lenta quanto — ou mais lenta que — a
serial, anulando o ganho do paralelismo. Lock com granularidade fina
demais é uma limitação prática de threads tão real quanto a própria
race condition.

## Bloco 8 — Fechamento (3 min)

Tabela-resumo para reforçar (pode ser reaproveitada da parte teórica):

| Aspecto | Processos | Threads |
|---|---|---|
| Memória | Isolada | Compartilhada |
| Criação | Mais cara | Mais barata |
| Comunicação | IPC explícito (pipe, memória compartilhada, sockets...) | Direta, via memória compartilhada |
| Sincronização | Mais cara, menos frequente | Mutex/semáforo/condvar, mais frequente |
| Robustez | Falha isolada | Falha pode derrubar o processo todo |
| Risco típico | Overhead, deadlock entre processos | Race condition, deadlock entre threads |

Recapitular os tempos anotados ao longo da aula (V0 → V1 → V2) para
reforçar visualmente o ganho de paralelismo, e os valores anotados no
bloco 7 (V3b vs. V3a) para reforçar visualmente a corrida.

Abrir para perguntas.
