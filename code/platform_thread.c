#include "platform_thread.h"

#ifdef _WIN32

int pt_thread_create(pt_thread_t *thread, pt_start_routine_t start_routine, void *arg) {
    if (!thread || !start_routine) return -1;
    HANDLE h = CreateThread(
        NULL,                   /* atributos de segurança padrão */
        0,                      /* tamanho de pilha padrão */
        start_routine,          /* função da thread */
        arg,                    /* argumento */
        0,                      /* inicia imediatamente */
        NULL                    /* thread id opcional */
    );
    if (h == NULL) return -1;
    thread->handle = h;
    return 0;
}

int pt_thread_join(pt_thread_t *thread) {
    if (!thread || thread->handle == NULL) return -1;
    DWORD wait_res = WaitForSingleObject(thread->handle, INFINITE);
    if (wait_res != WAIT_OBJECT_0) return -1;
    CloseHandle(thread->handle);
    thread->handle = NULL;
    return 0;
}

int pt_mutex_init(pt_mutex_t *mutex) {
    if (!mutex) return -1;
    InitializeCriticalSection(&mutex->cs);
    return 0;
}

int pt_mutex_destroy(pt_mutex_t *mutex) {
    if (!mutex) return -1;
    DeleteCriticalSection(&mutex->cs);
    return 0;
}

int pt_mutex_lock(pt_mutex_t *mutex) {
    if (!mutex) return -1;
    EnterCriticalSection(&mutex->cs);
    return 0;
}

int pt_mutex_unlock(pt_mutex_t *mutex) {
    if (!mutex) return -1;
    LeaveCriticalSection(&mutex->cs);
    return 0;
}

int pt_spin_init(pt_spinlock_t *spin) {
    if (!spin) return -1;
    InterlockedExchange(&spin->locked, 0);
    return 0;
}

int pt_spin_destroy(pt_spinlock_t *spin) {
    if (!spin) return -1;
    InterlockedExchange(&spin->locked, 0);
    return 0;
}

int pt_spin_lock(pt_spinlock_t *spin) {
    if (!spin) return -1;
    while (InterlockedExchange(&spin->locked, 1) != 0) {
        while (spin->locked != 0) {
            YieldProcessor(); /* dica para CPU em busy-wait (pause no x86) */
        }
    }
    MemoryBarrier();
    return 0;
}

int pt_spin_unlock(pt_spinlock_t *spin) {
    if (!spin) return -1;
    MemoryBarrier();
    InterlockedExchange(&spin->locked, 0);
    return 0;
}

#else /* Linux / POSIX */

int pt_thread_create(pt_thread_t *thread, pt_start_routine_t start_routine, void *arg) {
    if (!thread || !start_routine) return -1;
    return pthread_create(&thread->handle, NULL, start_routine, arg);
}

int pt_thread_join(pt_thread_t *thread) {
    if (!thread) return -1;
    return pthread_join(thread->handle, NULL);
}

int pt_mutex_init(pt_mutex_t *mutex) {
    if (!mutex) return -1;
    return pthread_mutex_init(&mutex->mtx, NULL);
}

int pt_mutex_destroy(pt_mutex_t *mutex) {
    if (!mutex) return -1;
    return pthread_mutex_destroy(&mutex->mtx);
}

int pt_mutex_lock(pt_mutex_t *mutex) {
    if (!mutex) return -1;
    return pthread_mutex_lock(&mutex->mtx);
}

int pt_mutex_unlock(pt_mutex_t *mutex) {
    if (!mutex) return -1;
    return pthread_mutex_unlock(&mutex->mtx);
}

int pt_spin_init(pt_spinlock_t *spin) {
    if (!spin) return -1;
    atomic_flag_clear_explicit(&spin->flag, memory_order_release);
    return 0;
}

int pt_spin_destroy(pt_spinlock_t *spin) {
    if (!spin) return -1;
    atomic_flag_clear_explicit(&spin->flag, memory_order_release);
    return 0;
}

int pt_spin_lock(pt_spinlock_t *spin) {
    if (!spin) return -1;
    while (atomic_flag_test_and_set_explicit(&spin->flag, memory_order_acquire)) {
        /* espera ocupada */
    }
    return 0;
}

int pt_spin_unlock(pt_spinlock_t *spin) {
    if (!spin) return -1;
    atomic_flag_clear_explicit(&spin->flag, memory_order_release);
    return 0;
}

#endif