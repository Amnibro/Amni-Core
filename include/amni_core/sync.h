#ifndef AMNI_CORE_SYNC_H
#define AMNI_CORE_SYNC_H
#include <stdint.h>
typedef struct { volatile uint32_t locked; } amni_mutex_t;
typedef struct { volatile int32_t count; uint32_t max; } amni_semaphore_t;
typedef struct { uint32_t target; volatile uint32_t arrived; volatile uint32_t generation; } amni_barrier_t;
typedef struct { volatile uint32_t readers; volatile uint32_t writer; } amni_rwlock_t;
typedef struct { volatile uint32_t signaled; volatile uint32_t waiters; } amni_condvar_t;
void amni_mutex_init(amni_mutex_t* m);
int amni_mutex_trylock(amni_mutex_t* m);
void amni_mutex_lock(amni_mutex_t* m);
void amni_mutex_unlock(amni_mutex_t* m);
int amni_mutex_is_locked(const amni_mutex_t* m);
void amni_sem_init(amni_semaphore_t* s, int32_t initial, uint32_t max);
int amni_sem_trywait(amni_semaphore_t* s);
void amni_sem_wait(amni_semaphore_t* s);
void amni_sem_post(amni_semaphore_t* s);
int32_t amni_sem_value(const amni_semaphore_t* s);
void amni_barrier_init(amni_barrier_t* b, uint32_t target);
void amni_barrier_arrive(amni_barrier_t* b);
int amni_barrier_done(const amni_barrier_t* b);
void amni_barrier_reset(amni_barrier_t* b);
uint32_t amni_barrier_generation(const amni_barrier_t* b);
void amni_rwlock_init(amni_rwlock_t* rw);
void amni_rwlock_rlock(amni_rwlock_t* rw);
void amni_rwlock_runlock(amni_rwlock_t* rw);
void amni_rwlock_wlock(amni_rwlock_t* rw);
void amni_rwlock_wunlock(amni_rwlock_t* rw);
void amni_condvar_init(amni_condvar_t* cv);
int amni_condvar_wait(amni_condvar_t* cv, amni_mutex_t* m);
void amni_condvar_signal(amni_condvar_t* cv);
void amni_condvar_broadcast(amni_condvar_t* cv);
uint32_t amni_condvar_waiters(const amni_condvar_t* cv);
#endif
