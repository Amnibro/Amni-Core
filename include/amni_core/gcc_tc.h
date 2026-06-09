#ifndef AMNI_CORE_GCC_TC_H
#define AMNI_CORE_GCC_TC_H
#include <stdint.h>
#define AMNI_GCC_TU_MAX 16
#define AMNI_GCC_OBJ_MAX 16
#define AMNI_GCC_EXE_MAX 8
#define AMNI_GCC_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    char name[AMNI_GCC_NAME_MAX];
}amni_gcc_tu_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t tu_idx;
}amni_gcc_obj_t;
typedef struct{
    uint32_t in_use;
    char name[AMNI_GCC_NAME_MAX];
    uint32_t obj_count;
}amni_gcc_exe_t;
typedef struct{
    amni_gcc_tu_t tus[AMNI_GCC_TU_MAX];
    amni_gcc_obj_t objs[AMNI_GCC_OBJ_MAX];
    amni_gcc_exe_t exes[AMNI_GCC_EXE_MAX];
    uint32_t next_id;
    uint64_t tu_adds;
    uint64_t compiles;
    uint64_t links;
    uint64_t rejected_dup_tu;
    uint64_t rejected_no_tu;
    uint64_t rejected_no_obj;
    uint64_t rejected_dup_exe;
    uint64_t rejected_full;
}amni_gcc_ctx_t;
void amni_gcc_init(amni_gcc_ctx_t* ctx);
int amni_gcc_add_tu(amni_gcc_ctx_t* ctx, const char* name);
uint32_t amni_gcc_compile(amni_gcc_ctx_t* ctx, const char* tu);
int amni_gcc_link(amni_gcc_ctx_t* ctx, const char* exe, const uint32_t* obj_ids, uint32_t n);
#endif
