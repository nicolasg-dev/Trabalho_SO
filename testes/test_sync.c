#include <stdio.h>
#include <stdlib.h>
#include "platform_thread.h"

#define NUM_THREADS 8
#define ITERS_PER_THREAD 100000

typedef enum {
    MODE_MUTEX = 0,
    MODE_SPIN  = 1
} sync_mode_t;

typedef struct {
    sync_mode_t mode;
    pt_mutex_t *mutex;
    pt_spinlock_t *spin;
    volatile long long *counter;
    int iterations;
} worker_arg_t;

static pt_thread_ret_t PT_THREAD_CALL worker_func(void *arg) {
    worker_arg_t *w = (worker_arg_t *)arg;

    for (int i = 0; i < w->iterations; i++) {
        if (w->mode == MODE_MUTEX) {
            pt_mutex_lock(w->mutex);
            (*w->counter)++;
            pt_mutex_unlock(w->mutex);
        } else {
            pt_spin_lock(w->spin);
            (*w->counter)++;
            pt_spin_unlock(w->spin);
        }
    }

#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}

static int run_test(sync_mode_t mode, const char *label) {
    pt_thread_t threads[NUM_THREADS];
    worker_arg_t args[NUM_THREADS];
    volatile long long counter = 0;
    long long expected = (long long)NUM_THREADS * ITERS_PER_THREAD;

    pt_mutex_t mutex;
    pt_spinlock_t spin;

    pt_mutex_init(&mutex);
    pt_spin_init(&spin);

    for (int i = 0; i < NUM_THREADS; i++) {
        args[i].mode = mode;
        args[i].mutex = &mutex;
        args[i].spin = &spin;
        args[i].counter = &counter;
        args[i].iterations = ITERS_PER_THREAD;

        if (pt_thread_create(&threads[i], worker_func, &args[i]) != 0) {
            fprintf(stderr, "Erro ao criar thread %d\n", i);
            return -1;
        }
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        if (pt_thread_join(&threads[i]) != 0) {
            fprintf(stderr, "Erro ao aguardar thread %d\n", i);
            return -1;
        }
    }

    pt_mutex_destroy(&mutex);
    pt_spin_destroy(&spin);

    printf("[%s] Esperado: %lld | Obtido: %lld | %s\n",
           label, expected, counter,
           (counter == expected) ? "OK" : "FALHA (RACE CONDITION)");

    return (counter == expected) ? 0 : 1;
}

// # Linux / macOS
// gcc -I../code test_sync.c ../code/platform_thread.c -o test_sync -pthread
// ./test_sync

// # Windows (MinGW)
// gcc -I../code test_sync.c ../code/platform_thread.c -o test-sync.exe
// ./test_sync

int main(void) {
    int r1 = run_test(MODE_MUTEX, "MUTEX");
    int r2 = run_test(MODE_SPIN,  "SPINLOCK");
    return (r1 == 0 && r2 == 0) ? 0 : 1;
}