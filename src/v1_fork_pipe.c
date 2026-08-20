/*
 * V1 - Multiplos PROCESSOS (fork) + comunicacao via PIPE
 *
 * Divide o trabalho entre NUM_PROCESSES processos filhos. Cada filho
 * tem seu PROPRIO espaco de enderecamento (copia do processo pai via
 * copy-on-write) - por isso nao existe uma "variavel global
 * compartilhada" natural entre eles.
 *
 * Para comunicar o resultado parcial de cada filho de volta ao pai,
 * usamos um PIPE por filho: o filho escreve seu resultado, o pai le.
 *
 * Ponto pedagogico central: processos exigem um mecanismo de IPC
 * explicito para trocar dados - diferente de threads, que veremos
 * a seguir.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>

#define TOTAL_POINTS 400000000L
#define NUM_PROCESSES 4

double now_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

long count_inside(long n_points, unsigned int seed) {
    long inside = 0;
    for (long i = 0; i < n_points; i++) {
        double x = (double)rand_r(&seed) / RAND_MAX * 2.0 - 1.0;
        double y = (double)rand_r(&seed) / RAND_MAX * 2.0 - 1.0;
        if (x * x + y * y <= 1.0) {
            inside++;
        }
    }
    return inside;
}

int main(void) {
    long points_per_process = TOTAL_POINTS / NUM_PROCESSES;
    int pipes[NUM_PROCESSES][2];

    double start = now_seconds();

    /* Cria todos os pipes ANTES do fork - assim tanto o pai quanto
     * cada filho herdam os descritores de arquivo corretos. */
    for (int i = 0; i < NUM_PROCESSES; i++) {
        if (pipe(pipes[i]) == -1) {
            perror("pipe");
            exit(1);
        }
    }

    for (int i = 0; i < NUM_PROCESSES; i++) {
        pid_t pid = fork();

        if (pid < 0) {
            perror("fork");
            exit(1);
        }

        if (pid == 0) {
            /* ---- codigo do PROCESSO FILHO ---- */
            close(pipes[i][0]); /* filho so escreve, fecha leitura */

            /* Seed DETERMINISTICA (depende so do indice do worker, nao
             * do tempo/PID) - assim o total correto e sempre o MESMO
             * numero em V1/V2/V3b, o que permite comparar diretamente
             * com o resultado quebrado da V3a. */
            unsigned int seed = 1000003u * (unsigned int)(i + 1);
            long inside = count_inside(points_per_process, seed);

            ssize_t written = write(pipes[i][1], &inside, sizeof(inside));
            if (written != sizeof(inside)) {
                perror("write");
            }
            close(pipes[i][1]);
            _exit(0);
        } else {
            /* ---- codigo do PROCESSO PAI ---- */
            close(pipes[i][1]); /* pai so le, fecha escrita */
        }
    }

    long total_inside = 0;
    for (int i = 0; i < NUM_PROCESSES; i++) {
        long partial = 0;
        ssize_t bytes_read = read(pipes[i][0], &partial, sizeof(partial));
        if (bytes_read != sizeof(partial)) {
            perror("read");
        }
        close(pipes[i][0]);
        total_inside += partial;
    }

    /* Espera todos os filhos terminarem (evita processos zumbis). */
    for (int i = 0; i < NUM_PROCESSES; i++) {
        wait(NULL);
    }

    double elapsed = now_seconds() - start;

    long total_points = points_per_process * NUM_PROCESSES;
    double pi_estimate = 4.0 * (double)total_inside / (double)total_points;

    printf("=== V1 - Processos (fork + pipe) ===\n");
    printf("Processos filhos: %d\n", NUM_PROCESSES);
    printf("Pontos totais: %ld\n", total_points);
    printf("Pontos dentro do circulo: %ld\n", total_inside);
    printf("Estimativa de pi: %f\n", pi_estimate);
    printf("Tempo decorrido: %.3f segundos\n", elapsed);

    return 0;
}
