/*
 * V2 - Multiplas THREADS, cada uma com seu SLOT PROPRIO
 *
 * Diferente de processos, threads do MESMO processo compartilham o
 * espaco de enderecamento automaticamente. Nao precisamos de pipe,
 * socket ou qualquer IPC - basta um array global visivel para todas.
 *
 * Aqui cada thread escreve seu resultado parcial em results[i], uma
 * posicao SO DELA. Como threads diferentes escrevem em enderecos de
 * memoria diferentes, NAO ha necessidade de mutex nesta versao.
 *
 * Ponto pedagogico central: criar threads e MUITO mais barato que
 * fork() e a comunicacao e trivial - mas isso tem um preco, que
 * veremos nas proximas versoes (V3).
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>

#define TOTAL_POINTS 400000000L
#define NUM_THREADS 4

long results[NUM_THREADS];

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
    /* Seed DETERMINISTICA (depende so do indice da thread) - assim o
     * total correto e sempre o MESMO numero em V1/V2/V3b, permitindo
     * comparar diretamente com o resultado quebrado da V3a. */
    unsigned int seed = 1000003u * (unsigned int)(targ->thread_index + 1);

    long inside = 0;
    for (long i = 0; i < targ->n_points; i++) {
        double x = (double)rand_r(&seed) / RAND_MAX * 2.0 - 1.0;
        double y = (double)rand_r(&seed) / RAND_MAX * 2.0 - 1.0;
        if (x * x + y * y <= 1.0) {
            inside++;
        }
    }

    results[targ->thread_index] = inside; /* slot proprio - sem lock */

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

    long total_inside = 0;
    for (int i = 0; i < NUM_THREADS; i++) {
        total_inside += results[i];
    }

    double elapsed = now_seconds() - start;

    long total_points = points_per_thread * NUM_THREADS;
    double pi_estimate = 4.0 * (double)total_inside / (double)total_points;

    printf("=== V2 - Threads (slots privados) ===\n");
    printf("Threads: %d\n", NUM_THREADS);
    printf("Pontos totais: %ld\n", total_points);
    printf("Pontos dentro do circulo: %ld\n", total_inside);
    printf("Estimativa de pi: %f\n", pi_estimate);
    printf("Tempo decorrido: %.3f segundos\n", elapsed);

    return 0;
}
