#ifndef AMNI_CORE_CONTAINERD_H
#define AMNI_CORE_CONTAINERD_H
#include <stdint.h>
#define AMNI_CTRD_TASK_MAX 16
#define AMNI_CTRD_NAME_MAX 32
#define AMNI_CTRD_PHASE_CREATED 0u
#define AMNI_CTRD_PHASE_RUNNING 1u
#define AMNI_CTRD_PHASE_STOPPED 2u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_CTRD_NAME_MAX];
    uint32_t phase;
    uint64_t cpu_ns;
}amni_ctrd_task_t;
typedef struct{
    amni_ctrd_task_t tasks[AMNI_CTRD_TASK_MAX];
    uint32_t next_id;
    uint64_t creates;
    uint64_t starts;
    uint64_t kills;
    uint64_t removes;
    uint64_t rejected_dup_name;
    uint64_t rejected_not_running;
    uint64_t rejected_already_running;
    uint64_t rejected_unknown;
    uint64_t rejected_full;
}amni_ctrd_ctx_t;
void amni_ctrd_init(amni_ctrd_ctx_t* ctx);
uint32_t amni_ctrd_create(amni_ctrd_ctx_t* ctx, const char* name);
int amni_ctrd_start(amni_ctrd_ctx_t* ctx, uint32_t id);
int amni_ctrd_kill(amni_ctrd_ctx_t* ctx, uint32_t id);
int amni_ctrd_delete(amni_ctrd_ctx_t* ctx, uint32_t id);
#endif
