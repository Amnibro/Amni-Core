#ifndef AMNI_CORE_MESON_H
#define AMNI_CORE_MESON_H
#include <stdint.h>
#define AMNI_MESON_PROJ_MAX 16
#define AMNI_MESON_TGT_MAX 32
#define AMNI_MESON_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    char name[AMNI_MESON_NAME_MAX];
    uint32_t setup;
}amni_meson_proj_t;
typedef struct{
    uint32_t in_use;
    uint32_t proj_idx;
    char name[AMNI_MESON_NAME_MAX];
    uint32_t compiled;
    uint32_t installed;
}amni_meson_tgt_t;
typedef struct{
    amni_meson_proj_t projs[AMNI_MESON_PROJ_MAX];
    amni_meson_tgt_t targets[AMNI_MESON_TGT_MAX];
    uint64_t setups;
    uint64_t tgt_adds;
    uint64_t compiles;
    uint64_t installs;
    uint64_t rejected_dup_proj;
    uint64_t rejected_no_proj;
    uint64_t rejected_not_setup;
    uint64_t rejected_not_compiled;
    uint64_t rejected_no_tgt;
    uint64_t rejected_full;
}amni_meson_ctx_t;
void amni_meson_init(amni_meson_ctx_t* ctx);
int amni_meson_setup(amni_meson_ctx_t* ctx, const char* proj);
int amni_meson_add_target(amni_meson_ctx_t* ctx, const char* proj, const char* tgt);
int amni_meson_compile(amni_meson_ctx_t* ctx, const char* proj, const char* tgt);
int amni_meson_install(amni_meson_ctx_t* ctx, const char* proj, const char* tgt);
#endif
