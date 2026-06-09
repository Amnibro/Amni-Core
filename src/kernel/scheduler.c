#include <string.h>
#include "amni_core/scheduler.h"
void amni_sched_init(amni_scheduler_t* s, amni_proc_table_t* ptable, uint32_t quantum_ticks) {
    memset(s, 0, sizeof(*s));
    s->ptable = ptable;
    s->quantum_ticks = quantum_ticks > 0 ? quantum_ticks : AMNI_SCHED_DEFAULT_QUANTUM;
}
uint32_t amni_sched_next(amni_scheduler_t* s) {
    uint32_t best_pid = 0;
    uint32_t best_prio = 0;
    uint64_t best_age = 0;
    for (uint32_t i = 0; i < AMNI_MAX_PROCS; i++) {
        amni_pcb_t* p = &s->ptable->procs[i];
        if (p->state != AMNI_PROC_READY || p->pid == s->current_pid) continue;
        uint64_t age = s->global_tick - p->ticks;
        int better = (best_pid == 0)
            || (p->priority > best_prio)
            || (p->priority == best_prio && age > best_age);
        if (!better) continue;
        best_pid = p->pid;
        best_prio = p->priority;
        best_age = age;
    }
    if (!best_pid) {
        for (uint32_t i = 0; i < AMNI_MAX_PROCS; i++) {
            amni_pcb_t* p = &s->ptable->procs[i];
            if (p->state == AMNI_PROC_READY && p->pid == s->current_pid) { best_pid = p->pid; break; }
        }
    }
    if (best_pid && best_pid != s->current_pid) {
        if (s->current_pid) amni_proc_set_state(s->ptable, s->current_pid, AMNI_PROC_READY);
        amni_proc_set_state(s->ptable, best_pid, AMNI_PROC_RUNNING);
        s->current_pid = best_pid;
        s->ticks_this_slice = 0;
        s->ctx_switches++;
    }
    return s->current_pid;
}
void amni_sched_yield(amni_scheduler_t* s) {
    if (s->current_pid) amni_proc_set_state(s->ptable, s->current_pid, AMNI_PROC_READY);
    uint32_t prev = s->current_pid;
    s->current_pid = 0;
    amni_sched_next(s);
    if (s->current_pid != prev) s->ctx_switches++;
}
void amni_sched_tick(amni_scheduler_t* s) {
    amni_pcb_t* p = amni_proc_get(s->ptable, s->current_pid);
    if (p) p->ticks++;
    s->global_tick++;
    s->ticks_this_slice++;
    if (s->ticks_this_slice >= s->quantum_ticks) amni_sched_yield(s);
}
void amni_sched_block_current(amni_scheduler_t* s) {
    if (!s->current_pid) return;
    amni_proc_block(s->ptable, s->current_pid);
    s->current_pid = 0;
    amni_sched_next(s);
}
void amni_sched_unblock(amni_scheduler_t* s, uint32_t pid) {
    amni_proc_unblock(s->ptable, pid);
}
uint32_t amni_sched_current(const amni_scheduler_t* s) { return s->current_pid; }
uint32_t amni_sched_ctx_switches(const amni_scheduler_t* s) { return s->ctx_switches; }
uint64_t amni_sched_global_tick(const amni_scheduler_t* s) { return s->global_tick; }
