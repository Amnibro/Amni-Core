#ifndef AMNI_CORE_NODEJS_RT_H
#define AMNI_CORE_NODEJS_RT_H
#include <stdint.h>
#define AMNI_NODERT_MOD_MAX 16
#define AMNI_NODERT_WORKER_MAX 16
#define AMNI_NODERT_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    char name[AMNI_NODERT_NAME_MAX];
}amni_nodert_mod_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t running;
    uint64_t tasks;
}amni_nodert_worker_t;
typedef struct{
    amni_nodert_mod_t mods[AMNI_NODERT_MOD_MAX];
    amni_nodert_worker_t workers[AMNI_NODERT_WORKER_MAX];
    uint32_t next_id;
    uint64_t requires;
    uint64_t spawns;
    uint64_t tasks;
    uint64_t terminates;
    uint64_t rejected_dup_mod;
    uint64_t rejected_unknown;
    uint64_t rejected_not_running;
    uint64_t rejected_full;
}amni_nodert_ctx_t;
void amni_nodert_init(amni_nodert_ctx_t* ctx);
int amni_nodert_require(amni_nodert_ctx_t* ctx, const char* mod);
uint32_t amni_nodert_spawn(amni_nodert_ctx_t* ctx);
int amni_nodert_task(amni_nodert_ctx_t* ctx, uint32_t id);
int amni_nodert_terminate(amni_nodert_ctx_t* ctx, uint32_t id);
#endif
