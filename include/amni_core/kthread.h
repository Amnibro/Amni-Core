#ifndef AMNI_CORE_KTHREAD_H
#define AMNI_CORE_KTHREAD_H
#include <stdint.h>
#define AMNI_KTHREAD_MAX 64u
#define AMNI_KTHREAD_NAME_MAX 32u
#define AMNI_KTHREAD_STATE_READY    1u
#define AMNI_KTHREAD_STATE_RUNNING  2u
#define AMNI_KTHREAD_STATE_SLEEPING 3u
#define AMNI_KTHREAD_STATE_EXITED   4u
#define AMNI_KTHREAD_PRIO_IDLE   0u
#define AMNI_KTHREAD_PRIO_LOW    1u
#define AMNI_KTHREAD_PRIO_NORMAL 2u
#define AMNI_KTHREAD_PRIO_HIGH   3u
typedef int(*amni_kthread_fn)(void* arg);
typedef struct{
    uint32_t id;
    uint32_t in_use;
    uint32_t state;
    uint32_t prio;
    uint32_t cpu_affinity;
    uint64_t wake_at_ms;
    uint64_t runs;
    uint64_t yields;
    int last_result;
    amni_kthread_fn entry;
    void* arg;
    char name[AMNI_KTHREAD_NAME_MAX];
}amni_kthread_t;
typedef struct{
    amni_kthread_t threads[AMNI_KTHREAD_MAX];
    uint32_t next_id;
    uint32_t current;
    uint64_t now_ms;
    uint64_t switches;
    uint64_t idle_ticks;
}amni_kthread_sched_t;
void amni_kthread_init(amni_kthread_sched_t* s);
uint32_t amni_kthread_spawn(amni_kthread_sched_t* s, const char* name, amni_kthread_fn fn, void* arg, uint32_t prio);
int amni_kthread_sleep(amni_kthread_sched_t* s, uint32_t id, uint64_t ms);
int amni_kthread_wake(amni_kthread_sched_t* s, uint32_t id);
int amni_kthread_exit(amni_kthread_sched_t* s, uint32_t id, int result);
void amni_kthread_advance(amni_kthread_sched_t* s, uint64_t delta_ms);
int amni_kthread_run_one(amni_kthread_sched_t* s);
uint32_t amni_kthread_ready_count(const amni_kthread_sched_t* s);
amni_kthread_t* amni_kthread_find(amni_kthread_sched_t* s, uint32_t id);
#endif
