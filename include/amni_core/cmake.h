#ifndef AMNI_CORE_CMAKE_H
#define AMNI_CORE_CMAKE_H
#include <stdint.h>
#define AMNI_CMAKE_PROJ_MAX 16
#define AMNI_CMAKE_TGT_MAX 32
#define AMNI_CMAKE_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    char name[AMNI_CMAKE_NAME_MAX];
    uint32_t configured;
    uint32_t generated;
}amni_cmake_proj_t;
typedef struct{
    uint32_t in_use;
    uint32_t proj_idx;
    char name[AMNI_CMAKE_NAME_MAX];
    uint64_t builds;
}amni_cmake_tgt_t;
typedef struct{
    amni_cmake_proj_t projs[AMNI_CMAKE_PROJ_MAX];
    amni_cmake_tgt_t targets[AMNI_CMAKE_TGT_MAX];
    uint64_t configures;
    uint64_t generates;
    uint64_t builds;
    uint64_t rejected_dup_proj;
    uint64_t rejected_no_proj;
    uint64_t rejected_not_configured;
    uint64_t rejected_not_generated;
    uint64_t rejected_full;
}amni_cmake_ctx_t;
void amni_cmake_init(amni_cmake_ctx_t* ctx);
int amni_cmake_configure(amni_cmake_ctx_t* ctx, const char* proj);
int amni_cmake_generate(amni_cmake_ctx_t* ctx, const char* proj);
int amni_cmake_add_target(amni_cmake_ctx_t* ctx, const char* proj, const char* tgt);
int amni_cmake_build(amni_cmake_ctx_t* ctx, const char* proj, const char* tgt);
#endif
