#ifndef AMNI_CORE_CGROUPS_H
#define AMNI_CORE_CGROUPS_H
#include <stdint.h>
#define AMNI_CG_MAX 16u
#define AMNI_CG_PIDS_MAX 32u
#define AMNI_CG_NAME_MAX 32u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t parent_id;
    char name[AMNI_CG_NAME_MAX];
    uint64_t mem_min;
    uint64_t mem_low;
    uint64_t mem_high;
    uint64_t mem_max;
    uint64_t mem_used;
    uint32_t cpu_weight;
    uint32_t io_weight;
    uint32_t pids[AMNI_CG_PIDS_MAX];
    uint32_t pid_count;
}amni_cg_t;
typedef struct{
    amni_cg_t cg[AMNI_CG_MAX];
    uint32_t next_id;
    uint64_t creates;
    uint64_t rejected_full;
    uint64_t rejected_bad_mem_order;
    uint64_t rejected_bad_cpu_weight;
    uint64_t rejected_oom;
}amni_cg_ctx_t;
void amni_cg_init(amni_cg_ctx_t* ctx);
uint32_t amni_cg_create(amni_cg_ctx_t* ctx, uint32_t parent_id, const char* name);
amni_cg_t* amni_cg_find(amni_cg_ctx_t* ctx, uint32_t id);
int amni_cg_set_mem(amni_cg_ctx_t* ctx, uint32_t id, uint64_t mn, uint64_t lo, uint64_t hi, uint64_t mx);
int amni_cg_set_cpu_weight(amni_cg_ctx_t* ctx, uint32_t id, uint32_t w);
int amni_cg_set_io_weight(amni_cg_ctx_t* ctx, uint32_t id, uint32_t w);
int amni_cg_attach(amni_cg_ctx_t* ctx, uint32_t id, uint32_t pid);
int amni_cg_detach(amni_cg_ctx_t* ctx, uint32_t id, uint32_t pid);
int amni_cg_charge(amni_cg_ctx_t* ctx, uint32_t id, uint64_t bytes);
int amni_cg_uncharge(amni_cg_ctx_t* ctx, uint32_t id, uint64_t bytes);
uint32_t amni_cg_count(const amni_cg_ctx_t* ctx);
#endif
