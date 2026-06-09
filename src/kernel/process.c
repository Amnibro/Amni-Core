#include <string.h>
#include "amni_core/process.h"
void amni_proc_table_init(amni_proc_table_t* t) {
    memset(t, 0, sizeof(*t));
    t->next_pid = 1u;
}
uint32_t amni_proc_create(amni_proc_table_t* t, const char* name, uint32_t parent_pid, uint32_t vram_base, uint32_t vram_size, uint32_t priority) {
    for (uint32_t i = 0; i < AMNI_MAX_PROCS; i++) {
        amni_pcb_t* p = &t->procs[i];
        if (p->state != AMNI_PROC_FREE) continue;
        p->pid = t->next_pid++;
        p->parent_pid = parent_pid;
        p->state = AMNI_PROC_READY;
        p->vram_base = vram_base;
        p->vram_size = vram_size;
        p->priority = priority;
        p->ticks = 0;
        p->exit_code = 0;
        p->addr_space = 0;
        p->page_fault_count = 0;
        memset(p->ipc_handles, 0, sizeof(p->ipc_handles));
        p->ipc_handle_count = 0;
        p->signal_mask = 0;
        strncpy(p->name, name ? name : "unnamed", AMNI_PROC_NAME_LEN - 1);
        p->name[AMNI_PROC_NAME_LEN - 1] = '\0';
        t->count++;
        return p->pid;
    }
    return AMNI_PROC_INVALID_PID;
}
int amni_proc_terminate(amni_proc_table_t* t, uint32_t pid, uint32_t exit_code) {
    amni_pcb_t* p = amni_proc_get(t, pid);
    if (!p) return 0;
    p->state = AMNI_PROC_ZOMBIE;
    p->exit_code = exit_code;
    return 1;
}
amni_pcb_t* amni_proc_get(amni_proc_table_t* t, uint32_t pid) {
    for (uint32_t i = 0; i < AMNI_MAX_PROCS; i++) {
        amni_pcb_t* p = &t->procs[i];
        if (p->pid == pid && p->state != AMNI_PROC_FREE) return p;
    }
    return 0;
}
int amni_proc_set_state(amni_proc_table_t* t, uint32_t pid, amni_proc_state_t state) {
    amni_pcb_t* p = amni_proc_get(t, pid);
    return p ? (p->state = state, 1) : 0;
}
int amni_proc_block(amni_proc_table_t* t, uint32_t pid) {
    amni_pcb_t* p = amni_proc_get(t, pid);
    int blockable = p && (p->state == AMNI_PROC_RUNNING || p->state == AMNI_PROC_READY);
    return blockable ? (p->state = AMNI_PROC_BLOCKED, 1) : 0;
}
int amni_proc_unblock(amni_proc_table_t* t, uint32_t pid) {
    amni_pcb_t* p = amni_proc_get(t, pid);
    return (p && p->state == AMNI_PROC_BLOCKED) ? (p->state = AMNI_PROC_READY, 1) : 0;
}
uint32_t amni_proc_count(const amni_proc_table_t* t) { return t->count; }
void amni_proc_reap_zombies(amni_proc_table_t* t) {
    for (uint32_t i = 0; i < AMNI_MAX_PROCS; i++) {
        amni_pcb_t* p = &t->procs[i];
        if (p->state != AMNI_PROC_ZOMBIE) continue;
        p->state = AMNI_PROC_FREE;
        p->pid = 0;
        t->count = t->count > 0 ? t->count - 1 : 0;
    }
}
