#ifndef AMNI_CORE_NINJA_H
#define AMNI_CORE_NINJA_H
#include <stdint.h>
#define AMNI_NINJA_TGT_MAX 32
#define AMNI_NINJA_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    char name[AMNI_NINJA_NAME_MAX];
    uint32_t dep_idx;
    uint32_t has_dep;
    uint32_t built;
    uint64_t build_count;
}amni_ninja_tgt_t;
typedef struct{
    amni_ninja_tgt_t targets[AMNI_NINJA_TGT_MAX];
    uint64_t target_adds;
    uint64_t builds;
    uint64_t cleans;
    uint64_t rejected_dup_tgt;
    uint64_t rejected_no_tgt;
    uint64_t rejected_no_dep;
    uint64_t rejected_dep_unbuilt;
    uint64_t rejected_full;
}amni_ninja_ctx_t;
void amni_ninja_init(amni_ninja_ctx_t* ctx);
int amni_ninja_add_target(amni_ninja_ctx_t* ctx, const char* name, const char* dep);
int amni_ninja_build(amni_ninja_ctx_t* ctx, const char* name);
int amni_ninja_clean(amni_ninja_ctx_t* ctx);
#endif
