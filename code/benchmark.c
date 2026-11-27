#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "platform_thread.h"

#ifdef _WIN32
    #define OS_NAME "Windows"
#else
    #include <time.h>
    #define OS_NAME "Linux"
#endif

#define REPETITIONS 30

typedef enum {
    PRIM_MUTEX = 0,
    PRIM_SPIN  = 1
} primitive_t;

typedef struct {
    primitive_t prim;
    pt_mutex_t *mutex;
    pt_spinlock_t *spin;
    volatile long long *shared_counter;
    long long ops_for_this_thread;
    double crit_duration_sec;
} thread_work_t;

/* Relógio monotônico em segundos de alta resolução */
static double now_seconds(void) {
#ifdef _WIN32
    static LARGE_INTEGER freq = {0};
    LARGE_INTEGER counter;
    if (freq.QuadPart == 0) {
        QueryPerformanceFrequency(&freq);
    }
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
#endif
}

/* Trabalho dentro da seção crítica */
static inline void do_critical_work(volatile long long *counter, double duration_sec) {
    (*counter)++;
    if (duration_sec > 0.0) {
        double start = now_seconds();
        while ((now_seconds() - start) < duration_sec) {
            /* Busy-work controlado dentro da seção crítica */
        }
    }
}

static pt_thread_ret_t PT_THREAD_CALL bench_worker(void *arg) {
    thread_work_t *w = (thread_work_t *)arg;
    long long ops = w->ops_for_this_thread;
    double dur = w->crit_duration_sec;
    volatile long long *cnt = w->shared_counter;

    if (w->prim == PRIM_MUTEX) {
        pt_mutex_t *mtx = w->mutex;
        for (long long i = 0; i < ops; i++) {
            pt_mutex_lock(mtx);
            do_critical_work(cnt, dur);
            pt_mutex_unlock(mtx);
        }
    } else {
        pt_spinlock_t *spn = w->spin;
        for (long long i = 0; i < ops; i++) {
            pt_spin_lock(spn);
            do_critical_work(cnt, dur);
            pt_spin_unlock(spn);
        }
    }

#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}

static double run_single_trial(primitive_t prim, int num_threads, long long total_ops, double crit_sec) {
    pt_thread_t *threads = (pt_thread_t *)malloc(sizeof(pt_thread_t) * (size_t)num_threads);
    thread_work_t *works = (thread_work_t *)malloc(sizeof(thread_work_t) * (size_t)num_threads);
    if (!threads || !works) {
        fprintf(stderr, "Falha de alocacao de memoria.\n");
        exit(1);
    }

    volatile long long shared_counter = 0;
    pt_mutex_t mutex;
    pt_spinlock_t spin;

    pt_mutex_init(&mutex);
    pt_spin_init(&spin);

    long long base_ops = total_ops / num_threads;
    long long rem_ops  = total_ops % num_threads;

    double t_start = now_seconds();

    for (int i = 0; i < num_threads; i++) {
        works[i].prim = prim;
        works[i].mutex = &mutex;
        works[i].spin = &spin;
        works[i].shared_counter = &shared_counter;
        works[i].ops_for_this_thread = base_ops + (i < rem_ops ? 1 : 0);
        works[i].crit_duration_sec = crit_sec;

        if (pt_thread_create(&threads[i], bench_worker, &works[i]) != 0) {
            fprintf(stderr, "Erro ao criar thread %d\n", i);
            exit(1);
        }
    }

    for (int i = 0; i < num_threads; i++) {
        if (pt_thread_join(&threads[i]) != 0) {
            fprintf(stderr, "Erro no join da thread %d\n", i);
            exit(1);
        }
    }

    double t_end = now_seconds();

    pt_mutex_destroy(&mutex);
    pt_spin_destroy(&spin);

    if (shared_counter != total_ops) {
        fprintf(stderr, "ERRO DE INTEGRIDADE: esperado %lld, obtido %lld\n", total_ops, shared_counter);
        exit(1);
    }

    free(threads);
    free(works);

    return t_end - t_start;
}

// gcc benchmark.c platform_thread.c -o benchmark -pthread
// ./benchmark
int main(int argc, char **argv) {
    const char *out_path = (argc > 1) ? argv[1] : "resultados.csv";

    FILE *fp = fopen(out_path, "w");
    if (!fp) {
        perror("Erro ao abrir arquivo CSV de saida");
        return 1;
    }

    /* Cabeçalho do CSV bruto */
    fprintf(fp, "os,primitive,threads,crit_label,crit_us,total_ops,rep,elapsed_sec,throughput_ops_sec\n");
    fflush(fp);

    const int thread_counts[] = {1, 2, 4, 8, 16};
    const int num_thread_configs = 5;

    const char *crit_labels[] = {"curta", "media", "longa"};
    const double crit_us[]    = {0.0, 1.0, 100.0};
    const long long ops_by_crit[] = {1600000LL, 160000LL, 16000LL};
    const int num_crit_configs = 3;

    const primitive_t prims[] = {PRIM_MUTEX, PRIM_SPIN};
    const char *prim_names[]  = {"mutex", "spinlock"};

    printf("Iniciando benchmark no SO: %s | Saida: %s\n", OS_NAME, out_path);

    for (int c = 0; c < num_crit_configs; c++) {
        double crit_sec = crit_us[c] * 1e-6;
        long long total_ops = ops_by_crit[c];

        for (int p = 0; p < 2; p++) {
            for (int t = 0; t < num_thread_configs; t++) {
                int n_threads = thread_counts[t];

                /* 1 execucao de aquecimento (warm-up) descartada */
                (void)run_single_trial(prims[p], n_threads, total_ops, crit_sec);

                printf("Rodando: prim=%-8s | crit=%-5s (%5.1f us) | threads=%2d | %d reps...\n",
                       prim_names[p], crit_labels[c], crit_us[c], n_threads, REPETITIONS);
                fflush(stdout);

                for (int r = 1; r <= REPETITIONS; r++) {
                    double elapsed = run_single_trial(prims[p], n_threads, total_ops, crit_sec);
                    double throughput = (double)total_ops / elapsed;

                    fprintf(fp, "%s,%s,%d,%s,%.1f,%lld,%d,%.9f,%.2f\n",
                            OS_NAME,
                            prim_names[p],
                            n_threads,
                            crit_labels[c],
                            crit_us[c],
                            total_ops,
                            r,
                            elapsed,
                            throughput);
                }
                fflush(fp);
            }
        }
    }

    fclose(fp);
    printf("Benchmark concluido! Dados brutos salvos em: %s\n", out_path);
    return 0;
}