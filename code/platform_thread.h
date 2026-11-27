#ifndef PLATFORM_THREAD_H
#define PLATFORM_THREAD_H

#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>

    typedef struct {
        HANDLE handle;
    } pt_thread_t;

    typedef struct {
        CRITICAL_SECTION cs;
    } pt_mutex_t;

    typedef struct {
        volatile LONG locked; /* 0 = livre, 1 = ocupado */
    } pt_spinlock_t;

    typedef DWORD pt_thread_ret_t;
    #define PT_THREAD_CALL WINAPI

#else
    #include <pthread.h>
    #include <stdatomic.h>

    typedef struct {
        pthread_t handle;
    } pt_thread_t;

    typedef struct {
        pthread_mutex_t mtx;
    } pt_mutex_t;

    typedef struct {
        atomic_flag flag;
    } pt_spinlock_t;

    typedef void* pt_thread_ret_t;
    #define PT_THREAD_CALL
#endif

typedef pt_thread_ret_t (PT_THREAD_CALL *pt_start_routine_t)(void *arg);

/* Gerenciamento de threads */
int pt_thread_create(pt_thread_t *thread, pt_start_routine_t start_routine, void *arg);
int pt_thread_join(pt_thread_t *thread);

/* Mutex */
int pt_mutex_init(pt_mutex_t *mutex);
int pt_mutex_destroy(pt_mutex_t *mutex);
int pt_mutex_lock(pt_mutex_t *mutex);
int pt_mutex_unlock(pt_mutex_t *mutex);

/* Spinlock */
int pt_spin_init(pt_spinlock_t *spin);
int pt_spin_destroy(pt_spinlock_t *spin);
int pt_spin_lock(pt_spinlock_t *spin);
int pt_spin_unlock(pt_spinlock_t *spin);

#endif /* PLATFORM_THREAD_H */