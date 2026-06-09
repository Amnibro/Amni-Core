#ifndef AMNI_CORE_BUILDBOT_H
#define AMNI_CORE_BUILDBOT_H
#include <stdint.h>
#define AMNI_BB_BUILDER_MAX 16
#define AMNI_BB_WORKER_MAX 16
#define AMNI_BB_BUILD_MAX 32
#define AMNI_BB_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    char name[AMNI_BB_NAME_MAX];
}amni_bb_builder_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t busy;
}amni_bb_worker_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t builder_idx;
    uint32_t worker_id;
    uint32_t done;
    uint32_t ok;
}amni_bb_build_t;
typedef struct{
    amni_bb_builder_t builders[AMNI_BB_BUILDER_MAX];
    amni_bb_worker_t workers[AMNI_BB_WORKER_MAX];
    amni_bb_build_t builds[AMNI_BB_BUILD_MAX];
    uint32_t next_id;
    uint64_t builder_adds;
    uint64_t worker_joins;
    uint64_t dispatches;
    uint64_t successes;
    uint64_t failures;
    uint64_t rejected_dup_builder;
    uint64_t rejected_no_builder;
    uint64_t rejected_no_worker;
    uint64_t rejected_unknown_build;
    uint64_t rejected_already_done;
    uint64_t rejected_full;
}amni_bb_ctx_t;
void amni_bb_init(amni_bb_ctx_t* ctx);
int amni_bb_add_builder(amni_bb_ctx_t* ctx, const char* name);
uint32_t amni_bb_worker_join(amni_bb_ctx_t* ctx);
uint32_t amni_bb_dispatch(amni_bb_ctx_t* ctx, const char* builder);
int amni_bb_complete(amni_bb_ctx_t* ctx, uint32_t build_id, uint32_t ok);
#endif
