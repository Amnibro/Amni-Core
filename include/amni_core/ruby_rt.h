#ifndef AMNI_CORE_RUBY_RT_H
#define AMNI_CORE_RUBY_RT_H
#include <stdint.h>
#define AMNI_RBRT_GEM_MAX 16
#define AMNI_RBRT_FIBER_MAX 16
#define AMNI_RBRT_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    char name[AMNI_RBRT_NAME_MAX];
}amni_rbrt_gem_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t alive;
    uint64_t resumes;
}amni_rbrt_fiber_t;
typedef struct{
    amni_rbrt_gem_t gems[AMNI_RBRT_GEM_MAX];
    amni_rbrt_fiber_t fibers[AMNI_RBRT_FIBER_MAX];
    uint32_t next_id;
    uint64_t gem_loads;
    uint64_t spawns;
    uint64_t resumes;
    uint64_t terminates;
    uint64_t rejected_dup_gem;
    uint64_t rejected_unknown;
    uint64_t rejected_dead;
    uint64_t rejected_full;
}amni_rbrt_ctx_t;
void amni_rbrt_init(amni_rbrt_ctx_t* ctx);
int amni_rbrt_load_gem(amni_rbrt_ctx_t* ctx, const char* gem);
uint32_t amni_rbrt_spawn(amni_rbrt_ctx_t* ctx);
int amni_rbrt_resume(amni_rbrt_ctx_t* ctx, uint32_t id);
int amni_rbrt_terminate(amni_rbrt_ctx_t* ctx, uint32_t id);
#endif
