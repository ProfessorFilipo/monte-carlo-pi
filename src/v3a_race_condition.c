/*
 * V3a - CONDICAO DE CORRIDA (race condition) - de proposito, SEM protecao
 *
 * Agora, em vez de cada thread acumular em um slot proprio, todas as
 * threads incrementam DIRETAMENTE a mesma variavel global
 * `total_inside`. O incremento (total_inside++) NAO e uma operacao
 * atomica: internamente e ler o valor, somar 1, escrever de volta.
 * Se duas threads fizerem isso "ao mesmo tempo", uma atualizacao
 * pode ser perdida.
 *
 * Resultado esperado em aula: numero de pontos "dentro" menor do que
 * deveria, e DIFERENTE a cada execucao. Rode o programa varias vezes
 * seguidas para a turma ver os valores mudando.
 *
 * Nota tecnica para o professor: este arquivo e compilado
 * propositalmente com -O0 (ver CMakeLists.txt) para manter o foco no
 * problema de INTERCALACAO entre threads. Em otimizacoes mais
 * agressivas o compilador pode manter a variavel em um registrador
 * durante o laco, o que e outra faceta (comportamento indefinido em
 * C por causa da race) do mesmo problema - bom gancho para uma
 * pergunta avancada, se surgir.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>

#define TOTAL_POINTS 200000000L
#define NUM_THREADS 4

long total_inside = 0; /* variavel global compartilhada, SEM protecao */

double now_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

typedef struct {
    int thread_index;
    long n_points;
} thread_arg_t;

void *worker(void *arg) {
    thread_arg_t *targ = (thread_arg_t *)arg;
    /* Mesma seed deterministica usada em V1/V2/V3b. Se nao houvesse
     * race condition, o total aqui seria SEMPRE identico ao da V2/V3b
     * - qualquer numero menor revela incrementos perdidos. */
    unsigned int seed = 1000003u * (unsigned int)(targ->thread_index + 1);

    for (long i = 0; i < targ->n_points; i++) {
        double x = (double)rand_r(&seed) / RAND_MAX * 2.0 - 1.0;
        double y = (double)rand_r(&seed) / RAND_MAX * 2.0 - 1.0;
        if (x * x + y * y <= 1.0) {
            total_inside++; /* RACE CONDITION: leitura+escrita nao atomica */
        }
    }

    return NULL;
}

int main(void) {
    pthread_t threads[NUM_THREADS];
    thread_arg_t args[NUM_THREADS];
    long points_per_thread = TOTAL_POINTS / NUM_THREADS;

    double start = now_seconds();

    for (int i = 0; i < NUM_THREADS; i++) {
        args[i].thread_index = i;
        args[i].n_points = points_per_thread;
        pthread_create(&threads[i], NULL, worker, &args[i]);
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    double elapsed = now_seconds() - start;

    long total_points = points_per_thread * NUM_THREADS;
    double pi_estimate = 4.0 * (double)total_inside / (double)total_points;

    printf("=== V3a - Threads SEM protecao (race condition) ===\n");
    printf("Threads: %d\n", NUM_THREADS);
    printf("Pontos totais: %ld\n", total_points);
    printf("Pontos dentro do circulo (provavelmente incorreto): %ld\n", total_inside);
    printf("Estimativa de pi (provavelmente incorreta): %f\n", pi_estimate);
    printf("Tempo decorrido: %.3f segundos\n", elapsed);
    printf(">>> Rode de novo e compare o resultado com a execucao anterior <<<\n");

    return 0;
}
