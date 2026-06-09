#ifndef AMNI_CORE_GO_RT_H
#define AMNI_CORE_GO_RT_H
#include <stdint.h>
#define AMNI_GORT_PKG_MAX 16
#define AMNI_GORT_GR_MAX 32
#define AMNI_GORT_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    char name[AMNI_GORT_NAME_MAX];
}amni_gort_pkg_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t pkg_idx;
    uint32_t running;
}amni_gort_gr_t;
typedef struct{
    amni_gort_pkg_t pkgs[AMNI_GORT_PKG_MAX];
    amni_gort_gr_t goroutines[AMNI_GORT_GR_MAX];
    uint32_t next_id;
    uint64_t pkg_registers;
    uint64_t spawns;
    uint64_t dones;
    uint64_t gc_cycles;
    uint64_t rejected_dup_pkg;
    uint64_t rejected_no_pkg;
    uint64_t rejected_unknown;
    uint64_t rejected_done;
    uint64_t rejected_full;
}amni_gort_ctx_t;
void amni_gort_init(amni_gort_ctx_t* ctx);
int amni_gort_register_pkg(amni_gort_ctx_t* ctx, const char* pkg);
uint32_t amni_gort_spawn(amni_gort_ctx_t* ctx, const char* pkg);
int amni_gort_done(amni_gort_ctx_t* ctx, uint32_t id);
int amni_gort_gc(amni_gort_ctx_t* ctx);
#endif
