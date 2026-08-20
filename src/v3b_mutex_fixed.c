/*
 * V3b - Versao CORRIGIDA com mutex, secao critica MINIMIZADA
 *
 * Cada thread volta a acumular seu resultado em uma variavel LOCAL
 * (local_inside) durante o laco - exatamente como na V2 - e so no
 * FINAL de seu trabalho entra numa secao critica protegida por
 * pthread_mutex_lock/unlock para somar o resultado parcial na
 * variavel global.
 *
 * Ponto pedagogico central: sincronizacao correta nao precisa ser
 * lenta. Se o lock fosse feito a cada incremento (dentro do laco),
 * o resultado tambem seria correto, mas a disputa (contencao) pelo
 * mutex tornaria a versao muito mais lenta que a serial - o
 * paralelismo seria anulado pela sincronizacao excessiva. Aqui,
 * como o lock e usado apenas uma vez por thread, o tempo fica
 * proximo ao da V2.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>

#define TOTAL_POINTS 400000000L
#define NUM_THREADS 4

long total_inside = 0;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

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
    /* Mesma seed deterministica usada em V1/V2/V3a - o total aqui
     * deve bater exatamente com o da V2 (e com o "correto" da V1),
     * confirmando que o mutex resolveu o problema da V3a. */
    unsigned int seed = 1000003u * (unsigned int)(targ->thread_index + 1);

    long local_inside = 0; /* acumulador LOCAL da thread */

    for (long i = 0; i < targ->n_points; i++) {
        double x = (double)rand_r(&seed) / RAND_MAX * 2.0 - 1.0;
        double y = (double)rand_r(&seed) / RAND_MAX * 2.0 - 1.0;
        if (x * x + y * y <= 1.0) {
            local_inside++;
        }
    }

    /* Unica secao critica por thread, executada UMA vez no final. */
    pthread_mutex_lock(&lock);
    total_inside += local_inside;
    pthread_mutex_unlock(&lock);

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

    pthread_mutex_destroy(&lock);

    printf("=== V3b - Threads COM mutex (secao critica minima) ===\n");
    printf("Threads: %d\n", NUM_THREADS);
    printf("Pontos totais: %ld\n", total_points);
    printf("Pontos dentro do circulo: %ld\n", total_inside);
    printf("Estimativa de pi: %f\n", pi_estimate);
    printf("Tempo decorrido: %.3f segundos\n", elapsed);

    return 0;
}
