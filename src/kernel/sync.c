#include "amni_core/sync.h"
void amni_mutex_init(amni_mutex_t* m) { m->locked = 0; }
int amni_mutex_trylock(amni_mutex_t* m) { return m->locked ? 0 : (m->locked = 1, 1); }
void amni_mutex_lock(amni_mutex_t* m) { while (!amni_mutex_trylock(m)); }
void amni_mutex_unlock(amni_mutex_t* m) { m->locked = 0; }
int amni_mutex_is_locked(const amni_mutex_t* m) { return (int)m->locked; }
void amni_sem_init(amni_semaphore_t* s, int32_t initial, uint32_t max) { s->count = initial; s->max = max; }
int amni_sem_trywait(amni_semaphore_t* s) { return s->count > 0 ? (s->count--, 1) : 0; }
void amni_sem_wait(amni_semaphore_t* s) { while (!amni_sem_trywait(s)); }
void amni_sem_post(amni_semaphore_t* s) { if ((uint32_t)s->count < s->max) s->count++; }
int32_t amni_sem_value(const amni_semaphore_t* s) { return s->count; }
void amni_barrier_init(amni_barrier_t* b, uint32_t target) { b->target = target; b->arrived = 0; b->generation = 0; }
void amni_barrier_arrive(amni_barrier_t* b) { if (b->arrived < b->target) b->arrived++; }
int amni_barrier_done(const amni_barrier_t* b) { return b->arrived >= b->target; }
void amni_barrier_reset(amni_barrier_t* b) { b->arrived = 0; b->generation++; }
uint32_t amni_barrier_generation(const amni_barrier_t* b) { return b->generation; }
void amni_rwlock_init(amni_rwlock_t* rw) { rw->readers = 0; rw->writer = 0; }
void amni_rwlock_rlock(amni_rwlock_t* rw) { while (rw->writer) {} rw->readers++; }
void amni_rwlock_runlock(amni_rwlock_t* rw) { if (rw->readers) rw->readers--; }
void amni_rwlock_wlock(amni_rwlock_t* rw) { while (rw->writer || rw->readers) {} rw->writer = 1; }
void amni_rwlock_wunlock(amni_rwlock_t* rw) { rw->writer = 0; }
void amni_condvar_init(amni_condvar_t* cv) { cv->signaled = 0; cv->waiters = 0; }
int amni_condvar_wait(amni_condvar_t* cv, amni_mutex_t* m) {
    cv->waiters++;
    amni_mutex_unlock(m);
    while (!cv->signaled) {}
    cv->signaled = 0;
    cv->waiters--;
    amni_mutex_lock(m);
    return 1;
}
void amni_condvar_signal(amni_condvar_t* cv) { if (cv->waiters > 0) cv->signaled = 1; }
void amni_condvar_broadcast(amni_condvar_t* cv) { if (cv->waiters > 0) cv->signaled = 1; }
uint32_t amni_condvar_waiters(const amni_condvar_t* cv) { return cv->waiters; }
