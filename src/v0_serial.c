/*
 * V0 - Versao SERIAL
 *
 * Estima pi gerando pontos aleatorios em um quadrado [-1,1] x [-1,1]
 * e contando quantos caem dentro do circulo unitario inscrito.
 *
 * pi ~= 4 * (pontos_dentro / pontos_totais)
 *
 * Esta e a versao de referencia (baseline) para comparar com as
 * versoes paralelas (processos e threads) que virao a seguir.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* Ajuste este valor ANTES da aula para que a versao serial leve
 * entre 5 e 10 segundos na maquina que sera usada na projecao. */
#define TOTAL_POINTS 200000000L

/* Mede tempo de parede (wall clock), nao apenas tempo de CPU do
 * processo - importante para comparar de forma justa com as
 * versoes que usam multiplos processos/threads. */
double now_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

int main(void) {
    unsigned int seed = 42;
    long inside = 0;

    double start = now_seconds();

    for (long i = 0; i < TOTAL_POINTS; i++) {
        double x = (double)rand_r(&seed) / RAND_MAX * 2.0 - 1.0;
        double y = (double)rand_r(&seed) / RAND_MAX * 2.0 - 1.0;

        if (x * x + y * y <= 1.0) {
            inside++;
        }
    }

    double elapsed = now_seconds() - start;

    double pi_estimate = 4.0 * (double)inside / (double)TOTAL_POINTS;

    printf("=== V0 - Serial ===\n");
    printf("Pontos totais: %ld\n", TOTAL_POINTS);
    printf("Pontos dentro do circulo: %ld\n", inside);
    printf("Estimativa de pi: %f\n", pi_estimate);
    printf("Tempo decorrido: %.3f segundos\n", elapsed);

    return 0;
}
