#ifndef AMNI_CORE_SCHEDULER_H
#define AMNI_CORE_SCHEDULER_H
#include <stdint.h>
#include "process.h"
#define AMNI_SCHED_DEFAULT_QUANTUM 10u
typedef struct {
    amni_proc_table_t* ptable;
    uint32_t current_pid;
    uint64_t global_tick;
    uint32_t quantum_ticks;
    uint32_t ticks_this_slice;
    uint32_t ctx_switches;
} amni_scheduler_t;
void amni_sched_init(amni_scheduler_t* s, amni_proc_table_t* ptable, uint32_t quantum_ticks);
uint32_t amni_sched_next(amni_scheduler_t* s);
void amni_sched_yield(amni_scheduler_t* s);
void amni_sched_tick(amni_scheduler_t* s);
void amni_sched_block_current(amni_scheduler_t* s);
void amni_sched_unblock(amni_scheduler_t* s, uint32_t pid);
uint32_t amni_sched_current(const amni_scheduler_t* s);
uint32_t amni_sched_ctx_switches(const amni_scheduler_t* s);
uint64_t amni_sched_global_tick(const amni_scheduler_t* s);
#endif
