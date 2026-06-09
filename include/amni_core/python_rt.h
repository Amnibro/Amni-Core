#ifndef AMNI_CORE_PYTHON_RT_H
#define AMNI_CORE_PYTHON_RT_H
#include <stdint.h>
#define AMNI_PYRT_MOD_MAX 16
#define AMNI_PYRT_INTERP_MAX 16
#define AMNI_PYRT_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    char name[AMNI_PYRT_NAME_MAX];
}amni_pyrt_mod_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t running;
    uint64_t execs;
}amni_pyrt_interp_t;
typedef struct{
    amni_pyrt_mod_t mods[AMNI_PYRT_MOD_MAX];
    amni_pyrt_interp_t interps[AMNI_PYRT_INTERP_MAX];
    uint32_t next_id;
    uint64_t imports;
    uint64_t starts;
    uint64_t execs;
    uint64_t stops;
    uint64_t rejected_dup_mod;
    uint64_t rejected_unknown;
    uint64_t rejected_not_running;
    uint64_t rejected_full;
}amni_pyrt_ctx_t;
void amni_pyrt_init(amni_pyrt_ctx_t* ctx);
int amni_pyrt_import(amni_pyrt_ctx_t* ctx, const char* mod);
uint32_t amni_pyrt_start(amni_pyrt_ctx_t* ctx);
int amni_pyrt_exec(amni_pyrt_ctx_t* ctx, uint32_t id);
int amni_pyrt_stop(amni_pyrt_ctx_t* ctx, uint32_t id);
#endif
